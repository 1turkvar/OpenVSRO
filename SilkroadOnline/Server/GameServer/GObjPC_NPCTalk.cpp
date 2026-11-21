// GObjPC_NPCTalk.cpp: the talk with an NPC (the interaction request 0xB046, the close request
// and the menu end 0xB04B) and the menu end of the observers of a character.

#include <stdio.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GItemExpendable.h"
#include "GameServer/GObjCOS.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjNPCNPC.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_COSManager.h"
#include "GameServer/GObjPC_Calls.h"
#include "GameServer/GObjPC_Requests.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/MainProcess.h"
#include "GameServer/ObjRelation.h"
#include "GameServer/Observer.h"

// Provided by GS43: sub_51B580 (player in eax): interaction 35 of an NPC; 1 or the error.
WORD GObjPC_CheckInteraction35(CGObjPC* pPC);
// Provided by GS63: sub_59EFF0 (buff in ecx, 0 pushed): the buff ends.
void SkillBuff_End(void* pBuff, int nZero);
// Provided by GS80: sub_60E800 (trijob block in eax, NPC in edi): the trijob part of the end of
// a talk with the NPC.
void TrijobBlock_OnTalkEnd(void* pBlock, CGObj* pNPC);
// Provided by GS82: sub_619C10 (__thiscall mall; RefObjID pushed): the shop of the NPC, NULL
// without one; sub_6199A0 (shop in eax, player pushed): the shop data to the player (0xB121), 0
// on failure.
void* Silkmall_FindShopByNPC(CSilkmall* pMall, DWORD dwRefObjID);
int SilkmallShop_SendTo(void* pShop, CGObjPC* pPC);
// Provided by GS92: sub_656170 (__stdcall; the block +0x1DFC of the player): before the timed
// job of kind 7 is registered again.
void GObjPC_ResetTimedJob7(void* pBlock);

namespace
{

const WORD MSG_NPC_TALK_ACK         = 0xB046;
const WORD MSG_NPC_MENU_END         = 0xB04B;

const WORD NPC_TALK_ERR_BUSY        = 0x1C0B;
const WORD NPC_TALK_ERR_TARGET      = 3;
const WORD NPC_TALK_ERR_NO_INTERACT = 5;
const WORD NPC_TALK_ERR_TRIJOB      = 0x1C26;
const WORD NPC_MENU_ERR_NOT_TALKING = 0x1C0D;

// The target filter of the NPC requests (GObjChar_FindTarget; the original pushes a DWORD whose
// low WORD only is set).
const DWORD TARGET_FILTER_NPC       = 326;

// The talk states of a player (state block byte 6).
const BYTE PC_STATE_TALK            = 5;
const BYTE PC_STATE_MENU            = 6;

// The kind of the timed job registered again when a talk opens a stall or a trade.
const int  TIMED_JOB_KIND_TRADE     = 7;

// Util_StrCompareLocale (0x426F30, pszA in edi, pszB in esi): 0 when the strings are equal.
inline int Util_StrCompareLocale(const char* pszA, const char* pszB)
{
    int nLenB = lstrlenA(pszB);
    int nLenA = lstrlenA(pszA);
    return CompareStringA(0x400, 0, pszA, nLenA, pszB, nLenB) - 2;
}

// The buff of the skill block +0x1EC (+0xC1C of the player).
void* GObjPC_GetBuffC1C(CGObjPC* pPC)
{
    return *(void**)((BYTE*)&pPC->m_SkillBlock + 0x1EC);
}

// The block of the trijob of a player (+0x1FB4); the original tests its address for NULL.
void* GObjPC_GetTrijobBlock(CGObjPC* pPC)
{
    return (BYTE*)pPC + 0x1FB4;
}

// The timed job of kind 7 of a player is registered again when it has one.
void RenewTradeTimedJob(CGObjPC* pPC)
{
    if (GObjChar_HasEntry(pPC, TIMED_JOB_KIND_TRADE, 0))
    {
        GObjPC_ResetTimedJob7((BYTE*)pPC + 0x1DFC);
        if (!GObjPC_RegisterTimedJob(pPC, TIMED_JOB_KIND_TRADE, 1, 0, 0, 0, 0, 0, 0, 0, 0))
            BSAssertFail();
    }
}

void SendMenuEnd(CGObjChar* pChar)
{
    CMsg* pMsg = pChar->AllocMsgForPeer(MSG_NPC_MENU_END);
    BYTE byOk = 1;
    pMsg->WriteBytes(&byOk, 1);
    pChar->SendMsgToPeer(pMsg);
}

} // namespace

BOOL __stdcall GObjChar_HasInteraction(CGObjChar* pChar, BYTE byKind)
{
    if (!byKind)
        BSAssertFail();
    return pChar->m_setInteractionPerGObj.find(byKind) != pChar->m_setInteractionPerGObj.end();
}

// The ID of an NPC and the interaction kind are read. Kind 1 opens the item mall shop of the
// NPC (and checks the trijob for the two job changers), kind 35 is checked by sub_51B580. The
// answer is {1, kind} (kind 10 is sent as 2; kind 12 adds a byte of the main process); then
// the talk state: 5 for kinds 2 and 10, 6 for the others (12 only with quotations; 35 none).
void GObjPC_OnNPCTalkReq(CGObjPC* pPC, CMsg* pMsg)
{
    void* pBuff = GObjPC_GetBuffC1C(pPC);
    if (pBuff)
        SkillBuff_End(pBuff, 0);
    if (pPC->IsMoving() == 1)
        pPC->StopMove(pPC->GetMoveAngle(), 1);
    if (pPC->m_pLifeState[6] || pPC->IsCasting())
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_NPC_TALK_ACK, NPC_TALK_ERR_BUSY);
        return;
    }

    CGObjChar* pNPC = NULL;
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    BYTE byKind;
    *pMsg >> byKind;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pNPC, TARGET_FILTER_NPC);
    if (wResult == 1)
    {
        if (!pNPC->IsNPCNPC())
            wResult = NPC_TALK_ERR_TARGET;
        else if (!GObjChar_HasInteraction(pNPC, byKind))
            wResult = NPC_TALK_ERR_NO_INTERACT;
        else if (byKind == 1)
        {
            void* pShop = Silkmall_FindShopByNPC(GetSingleton_CSilkmall(), pNPC->GetRefObjID());
            if (pShop)
                SilkmallShop_SendTo(pShop, pPC);
            else
                wResult = NPC_TALK_ERR_TARGET;
            // The merchant changer refuses no job (0) and job 2, the thief agent changer every
            // job but 2.
            BOOL bChanger = FALSE;
            BOOL bRefused = FALSE;
            if (Util_StrCompareLocale(pNPC->GetCodeName(), "NPC_SD_MERCHANT_CHANGER") == 0)
            {
                bChanger = TRUE;
                if (GObjPC_GetTrijobBlock(pPC))
                {
                    BYTE byType = TrijobBlock_GetType(GObjPC_GetTrijobBlock(pPC));
                    bRefused = byType == 0 || byType == 2;
                }
            }
            else if (Util_StrCompareLocale(pNPC->GetCodeName(), "NPC_SD_THIEF_AGENT_CHANGER")
                     == 0)
            {
                bChanger = TRUE;
                if (GObjPC_GetTrijobBlock(pPC))
                {
                    BYTE byType = TrijobBlock_GetType(GObjPC_GetTrijobBlock(pPC));
                    bRefused = byType <= 1 || byType == 3;
                }
            }
            if (bChanger && !GObjPC_GetTrijobBlock(pPC))
            {
                BSAssertFail();
                wResult = NPC_TALK_ERR_TARGET;
            }
            else if (bRefused)
            {
                wResult = NPC_TALK_ERR_TRIJOB;
            }
        }
        else if (byKind == 35)
        {
            wResult = GObjPC_CheckInteraction35(pPC);
        }
    }
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_NPC_TALK_ACK, wResult);
        return;
    }

    BYTE byAnswerKind = byKind;
    if (byKind == 10)
        byAnswerKind = 2;
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_NPC_TALK_ACK);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pAck->WriteBytes(&byAnswerKind, 1);
    if (byKind == 12)
        pAck->WriteBytes((BYTE*)GetSingleton_CMainProcess() + 0x42405, 1);
    pPC->SendMsgToPeer(pAck);
    if (byKind == 12)
        RenewTradeTimedJob(pPC);

    switch (byKind)
    {
    case 2:
        pPC->m_pLifeState[6] = PC_STATE_TALK;
        if (pNPC->IsFirstTalkMenuEnable())
            pPC->ShowFirstTalkMenu();
        else
            pNPC->RaiseEvent2(1, 0, pPC);
        break;
    case 10:
        pPC->m_pLifeState[6] = PC_STATE_TALK;
        pNPC->RaiseEvent2(18, 0, pPC);
        break;
    case 12:
        if (!static_cast<CGObjNPCNPC*>(pNPC)->m_mapQuotation.empty())
        {
            static_cast<CGObjNPCNPC*>(pNPC)->SendQuotation(pPC, NULL);
            pPC->m_pLifeState[6] = PC_STATE_MENU;
        }
        break;
    case 35:
        break;
    default:
        pPC->m_pLifeState[6] = PC_STATE_MENU;
        break;
    }
}

// The close request: the NPC of a talk (state 5) gets event 1 (slot 81, or slot 83 with the
// DWORD +0x2028 when it is set); the menu ends in every case.
void GObjPC_OnCloseNPCReq(CGObjPC* pPC, CMsg* pMsg)
{
    pMsg->SkipRemaining();
    CGObj* pNPC = GObjChar_GetFirstTarget(pPC);
    if (pNPC && pPC->m_pLifeState[6] == PC_STATE_TALK)
    {
        DWORD dwEvent = pPC->m_adw2018[4];
        if (dwEvent)
            pNPC->RaiseEventSingle(dwEvent, 1, (DWORD)pPC);
        else
            pNPC->RaiseEvent2(1, 1, pPC);
    }
    GObjPC_TerminateMenu(pPC);
}

// Every player observing the character that is alive (life state other than 3) gets the menu
// end 0xB04B {1}; then every observer leaves the publisher (argument 2).
void GObjChar_EndObserverMenus(CGObjChar* pChar)
{
    CPublisher& publisher = pChar->m_RelationMgr.m_Publisher;
    for (CPublisher::ObserverSet::iterator it = publisher.m_setObservers.begin();
         it != publisher.m_setObservers.end(); ++it)
    {
        CGObjChar* pObserver = (*it)->m_pOwner;
        if (pObserver && pObserver->IsPC() && pObserver->GetLifeState() != 3)
            SendMenuEnd(pObserver);
    }
    publisher.DetachAll(2);
}

// The menu of a player ends: a talk or menu (states 5 / 6) ends with the NPC (a trader cart
// registers the trader and renews the timed job of kind 7; another NPC gets event 10), the state
// goes to 0 and the first relation leaves; a pending talk flag (+0x1CA0) in state 0 only clears.
// Both answer {1}; any other state answers error 0x1C0D. The talk menu is cleared at the end.
void GObjPC_TerminateMenu(CGObjPC* pPC)
{
    BYTE byState = pPC->m_pLifeState[6];
    if (byState == PC_STATE_MENU || byState == PC_STATE_TALK)
    {
        CGObj* pNPC = GObjChar_GetFirstTarget(pPC);
        if (pNPC)
        {
            TrijobBlock_OnTalkEnd(GObjPC_GetTrijobBlock(pPC), pNPC);
            if (pNPC->IsNPCNPC() && !((CGObjNPCNPC*)pNPC)->m_mapQuotation.empty()
                && pPC->IHaveTradeItem())
            {
                GetSingleton_CGame();
                Game_OnTraderCart(pPC->m_dwGameID);
                char szDesc[0x100];
                sprintf_s(szDesc, 0x100, "Trader Registered, TradeRisk: %d",
                          GObjPC_GetTrijobValue(pPC));
                GetSingleton_CLogBuilder()->LogChar(szDesc, pPC, 98, 0, 0);
                RenewTradeTimedJob(pPC);
            }
            else if (pNPC->IsNPCNPC())
            {
                pNPC->RaiseEvent2(10, 0, pPC);
            }
        }
        BYTE* pState = pPC->m_pLifeState;
        if (pState[6] == PC_STATE_TALK)
            pPC->m_bTalking = 0;
        pState[6] = 0;
        pPC->m_RelationMgr.DetachFirst(0);
        SendMenuEnd(pPC);
    }
    else if (byState == 0 && pPC->m_bTalking)
    {
        pPC->m_bTalking = 0;
        SendMenuEnd(pPC);
    }
    else
    {
        GObjPC_SendError(pPC, MSG_NPC_MENU_END, NPC_MENU_ERR_NOT_TALKING);
    }
    GObjPC_ClearTalkMenu(pPC);
}

// sub_516670 (__thiscall player; part 42): the menu entry the player chose in the talk with his
// target NPC. The BYTE goes to the unaligned DWORD +0x201D of the player. With a running menu
// event (+0x2028) the target hears (event, 2, player); otherwise entry 5 and later select the
// entries of the list +0x2194 (the target hears (entry DWORD +4, 0, player)). Without an NPC
// target or for an entry out of range the menu ends.
void GObjPC_OnTalkMenuSelectReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwChoice = pMsg->ReadForwardOnly<BYTE>();
    *(DWORD*)((BYTE*)pPC + 0x201D) = dwChoice;
    CGObj* pTarget = GObjChar_GetFirstTarget(pPC);
    if (!pTarget || !pTarget->IsNPCNPC())
    {
        GObjPC_TerminateMenu(pPC);
        return;
    }
    DWORD dwMenuEvent = pPC->m_adw2018[4];
    if (dwMenuEvent)
    {
        pTarget->RaiseEventSingle(dwMenuEvent, 2, (DWORD)pPC);
        return;
    }
    size_t nCount = pPC->m_lst2194.size();
    if (!nCount || dwChoice - 5 > nCount - 1)
    {
        GObjPC_TerminateMenu(pPC);
        return;
    }
    int nIndex = (int)dwChoice - 5;
    int i = 0;
    for (std::list<PC_LIST2194_ENTRY>::iterator it = pPC->m_lst2194.begin();
         it != pPC->m_lst2194.end(); ++it, ++i)
    {
        if (i > nIndex)
            return;
        if (i == nIndex)
        {
            pTarget->RaiseEventSingle(it->adw[1], 0, (DWORD)pPC);
            return;
        }
    }
}
