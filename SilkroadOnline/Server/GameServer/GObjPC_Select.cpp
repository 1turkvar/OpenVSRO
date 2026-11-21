// GObjPC_Select.cpp: the select requests of a player that answer 0xB045 (the target of another
// player, the select through the world controller, the select of the siege world controller)
// and the resurrection request.

#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"     // g_pBSNet
#include "GameServer/GameExtern.h"
#include "GameServer/GameInstance.h"            // GameWorld_MakeKey
#include "GameServer/EventArg.h"
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GItemExpendable.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjCombat.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Calls.h"            // QuestMgr_GetAchievementCountByName
#include "GameServer/GObjPC_Requests.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GObjSiegeStruct.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/MainProcess.h"
#include "GameServer/ObjRelation.h"
#include "GameServer/Observer.h"

// Provided by GS76 / GS77: slot 13 (+0x34) of the world context controller (GameWorldContextEX
// +0x64): the select of an object in the world.
int WorldContextController_Slot13(void* pController, CGObjChar* pChar, CGObjChar* pTarget);

namespace
{

const WORD MSG_SELECT_ACK           = 0xB045;
const WORD SELECT_ERR_TARGET        = 3;

// The abnormal state whose caster may not be selected (status 9, mask 0x200).
const int  SELECT_BLOCKING_STATUS   = 9;

const int  EVENT_KIND_PC            = 0;
const int  EVENT_RESURRECT          = 29;

// The maximum level that may resurrect at the place of death (option 2).
const BYTE RESURRECT_MAX_LEVEL      = 10;

void SendSelectError(CGObjPC* pPC, CMsg* pMsg)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, MSG_SELECT_ACK, SELECT_ERR_TARGET);
}

// The common tail of both resurrections: back to town with 40% of the maximum HP / MP (the
// float products are truncated).
void ResurrectWithRecovery(CGObjPC* pPC)
{
    GObjChar_ReturnToTown(pPC, 1);
    int nHP = (int)(pPC->GetParam(3) * 0.4000000059604645);
    int nMP = (int)(pPC->GetParam(4) * 0.4000000059604645);
    pPC->Recover(nHP, nMP, 8);
}

} // namespace

// The ID of a player is read; the first target of that player is selected for this one. A
// player in a state other than 0 (state 1 with a trade excepted) and the caster of the abnormal
// state 9 are refused. A target that is neither a character nor a structure gets {1, ID, 2, 1}.
void GObjPC_OnSelectTargetOfReq(CGObjPC* pPC, CMsg* pMsg)
{
    BYTE byState = pPC->m_pLifeState[6];
    if (byState && (byState != 1 || !pPC->m_dwTradeID))
    {
        SendSelectError(pPC, pMsg);
        return;
    }
    DWORD dwID;
    *pMsg >> dwID;
    if (pPC->m_AbnormalStatus.m_dwMask & (1 << SELECT_BLOCKING_STATUS))
    {
        Skill::sAbnormalStatus status(pPC->m_AbnormalStatus.m_aStatus[SELECT_BLOCKING_STATUS]);
        CGObjChar* pCaster = Game_FindObjectByID(status.dwCasterID);
        if (pCaster == Game_FindObjectByID(dwID))
        {
            SendSelectError(pPC, pMsg);
            return;
        }
    }
    CGObjChar* pOther = Game_FindObjectByID(dwID);
    if (!pOther || !pOther->IsPC() || !GObjChar_GetFirstTarget((CGObjPC*)pOther))
    {
        SendSelectError(pPC, pMsg);
        return;
    }
    DWORD dwTargetID = GObjChar_GetFirstTarget((CGObjPC*)pOther)->m_dwGameID;
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_SELECT_ACK);
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, 0);
    BYTE byResult;
    if (wResult == 1)
    {
        byResult = 1;
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&dwTargetID, 4);
        if (pTarget->IsChar() == 1 || pTarget->IsStruct())
        {
            pPC->m_RelationMgr.DetachFirst(0);
            if (pTarget != pPC)
            {
                pTarget->WriteAvailableInteractions((DWORD)pPC, pAck);
                if (pTarget->IsChar() && !pTarget->IsPet())
                {
                    // The index 0 is what the IsPet test leaves in eax.
                    pPC->m_RelationMgr.GetRelation(0)->Observe(pTarget, 2, 0x140);
                }
            }
            pPC->SendMsgToPeer(pAck);
            return;
        }
    }
    byResult = 2;
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&wResult, 2);
    pPC->SendMsgToPeer(pAck);
}

// The ID of an object is read; the world controller of the player selects it (an unknown ID
// answers 0xB045 error 3, a missing controller asserts).
void GObjPC_OnWorldSelectReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwID;
    *pMsg >> dwID;
    CGObjChar* pObj = Game_FindObjectByID(dwID);
    if (!pObj)
    {
        SendSelectError(pPC, pMsg);
        return;
    }
    void* pController = pPC->m_WorldContext.m_pController;
    if (!pController)
    {
        BSAssertFail();
        return;
    }
    WorldContextController_Slot13(pController, pPC, pObj);
}

// The resurrection option of a dead player (1: to town, 2: at the place of death up to level 10).
// An empty request disconnects; a handler of event 29 may take the request. During a siege a
// player in a siege world with the DWORD +0x1CD4 above 165 is ignored; the byte +0x1CB4 == 2
// resurrects at once.
void GObjPC_OnResurrectReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (pMsg->GetUnreadSize() == 0)
    {
        GObjPC_Disconnect(pPC, 4);
        return;
    }
    BYTE byOption = 0;
    *pMsg >> byOption;
    if (!pPC->m_EventHandlers.IsEventBlocked(EVENT_KIND_PC, EVENT_RESURRECT))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)pPC);
        if (pPC->m_EventHandlers.Fire(EVENT_KIND_PC, EVENT_RESURRECT, &arg) == 3)
        {
            pMsg->SkipRemaining();
            return;
        }
    }
    if (pPC->GetLifeState() != 2)
        return;
    if (SiegeFortressMgr_IsSiegeRunning(GetSingleton_CSiegeFortressMgr()))
    {
        CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
        GOBJ_POSITION pos;
        WORD wWorldID = pPC->GetWorldID(&pos)->wGameWorldID;
        if (GameWorldMgr_IsSiegeWorld(pMgr, wWorldID) && (int)pPC->m_dw1CD4 > 165)
            return;
    }
    if (*(BYTE*)&pPC->m_dw1CB4 == 2)
    {
        ResurrectWithRecovery(pPC);
        return;
    }
    if (byOption == 2)
    {
        if (pPC->GetMaxLevel() <= RESURRECT_MAX_LEVEL)
            ResurrectWithRecovery(pPC);
    }
    else if (byOption == 1)
    {
        GObjChar_ReturnToTown(pPC, 0);
        GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 21, 2, 0);
    }
}

// sub_5165F0 (player in eax; part 42): the character of the publisher the first own relation of
// the player observes (the selected target), NULL when it observes none. A player without
// relations asserts twice and crashes on the NULL relation.
CGObj* GObjChar_GetFirstTarget(CGObjPC* pPC)
{
    if (pPC->m_RelationMgr.m_vecRelation.empty())
        BSAssertFail();
    CGObjRelation* pRelation = pPC->m_RelationMgr.GetRelation(0);
    CPublisher* pPublisher = pRelation->m_pPublisher;
    if (pPublisher)
        return pPublisher->m_pOwner;
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// The select of an object through the world controller (GS45)

namespace
{

// 0x426F30 (first string in edi, second in esi): CompareStringA(0x400, 0) - 2, 0 when equal.
int Util_StrCompareLocale(const char* psz1, const char* psz2)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, 0, psz1, n1, psz2, n2) - 2;
}

// The error answer of the select; the original returns what sub_4E7250 leaves.
int RefuseSelect(CGObjPC* pPC, WORD wError)
{
    GObjPC_SendError(pPC, MSG_SELECT_ACK, wError);
    return 0;
}

} // namespace

// sub_52B040 (__fastcall object, player; CSiegeWorldContextController::vf13 through sub_52DA40,
// NoOp_10): the player selects the object (0xB045). A player in a state other than 0 (state 1
// with a trade excepted), with a forced target other than the object, under status 9 of the
// object, or whose event 28 is taken, gets error 3. A siege structure of type 4 / 5 of level 0
// or of type 3 in a state gets 0x6008. Answer {1, ID}; the teleport gates add their data: the
// tomb gate a BYTE (1 level 100, 2 / 3 the quests QNO_SD_MA_021 / QNO_SD_HW_008), the desert
// gates the WORDs of the guild war manager (+0x34 + +0x40, +0x4C; the thief gate refused on a
// teenage server), the Seth temple teleport two BYTEs of the INS_TEMPLE_SETH world. A character
// or structure is observed (range 320, a monster 910) with its interactions, the tax rate of a
// fortress object and the trijob data; anything else gets {2, result}.
int GObjPC_SelectObject(CGObjChar* pObj, CGObjPC* pPC)
{
    BYTE byState = pPC->m_pLifeState[6];
    if (byState && (byState != 1 || !pPC->m_dwTradeID))
        return RefuseSelect(pPC, SELECT_ERR_TARGET);
    void* pForced = GObjChar_GetForcedTarget(pPC);
    if (pForced && ForcedTarget_GetTargetID(pForced) != pObj->GetGameID())
        return RefuseSelect(pPC, SELECT_ERR_TARGET);
    if (pPC->m_AbnormalStatus.m_dwMask & (1 << SELECT_BLOCKING_STATUS))
    {
        Skill::sAbnormalStatus status(pPC->m_AbnormalStatus.m_aStatus[SELECT_BLOCKING_STATUS]);
        if (Game_FindObjectByID(status.dwCasterID) == pObj)
            return RefuseSelect(pPC, SELECT_ERR_TARGET);
    }
    if (!pPC->m_EventHandlers.IsEventBlocked(EVENT_KIND_PC, 28))
    {
        CGameEventArg arg;
        arg.WriteDWORD((DWORD)pPC);
        arg.WriteDWORD((DWORD)pObj);
        if (pPC->m_EventHandlers.Fire(EVENT_KIND_PC, 28, &arg) == 3)
            return RefuseSelect(pPC, SELECT_ERR_TARGET);
    }

    CMsg* pAck = pPC->AllocMsgForPeer(MSG_SELECT_ACK);
    CGObjChar* pTarget = NULL;
    WORD wResult = GObjChar_FindTarget(pObj->GetGameID(), pPC, &pTarget, 0);
    BYTE byResult;
    if (wResult != 1)
    {
        byResult = 2;
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&wResult, 2);
        return pPC->SendMsgToPeer(pAck);
    }
    if (pTarget->IsSiegeStructType4() || pTarget->IsSiegeStructType5())
    {
        if (!pTarget->GetLevel())
        {
            g_pBSNet->ReleaseMsg(pAck);
            return RefuseSelect(pPC, 0x6008);
        }
    }
    else if (pTarget->IsSiegeStructType3() && ((CGObjSiegeStruct*)pTarget)->GetState())
    {
        g_pBSNet->ReleaseMsg(pAck);
        return RefuseSelect(pPC, 0x6008);
    }
    DWORD dwTargetID = pTarget->GetGameID();
    byResult = 1;
    pAck->WriteBytes(&byResult, 1);
    pAck->WriteBytes(&dwTargetID, 4);
    if (pTarget->IsTeleportGate() == 1)
    {
        if (!Util_StrCompareLocale(pTarget->GetCodeName(), "STORE_TOMB_GATE_IN"))
        {
            BYTE byGate = 0;
            if (pPC->GetLevel() >= 100)
                byGate = 1;
            if (QuestMgr_GetAchievementCountByName((DWORD)"QNO_SD_MA_021", &pPC->m_QuestManager))
                byGate = 2;
            if (QuestMgr_GetAchievementCountByName((DWORD)"QNO_SD_HW_008", &pPC->m_QuestManager))
                byGate = 3;
            pAck->WriteBytes(&byGate, 1);
        }
        else if (!Util_StrCompareLocale(pTarget->GetCodeName(),
                                        "STORE_DESERT_MERCHANT_HUNTER_GATE") ||
                 !Util_StrCompareLocale(pTarget->GetCodeName(), "STORE_DESERT_THIEF_GATE"))
        {
            if (GetSingleton_CMainProcess()->m_ShardInfo.bTeenage == 1 &&
                !Util_StrCompareLocale(pTarget->GetCodeName(), "STORE_DESERT_THIEF_GATE"))
            {
                g_pBSNet->ReleaseMsg(pAck);
                return RefuseSelect(pPC, SELECT_ERR_TARGET);
            }
            BYTE* pWarMgr = (BYTE*)GetSingleton_CGuildWarManager();
            DWORD dwCount = (WORD)(*(WORD*)(pWarMgr + 0x34) + *(WORD*)(pWarMgr + 0x40));
            DWORD dwValue = *(WORD*)(pWarMgr + 0x4C);
            pAck->WriteBytes(&dwCount, 2);
            pAck->WriteBytes(&dwValue, 2);
        }
        else if (!Util_StrCompareLocale(pTarget->GetCodeName(), "INS_TEMPLE_SETH_TELEPORT"))
        {
            std::string strWorld("INS_TEMPLE_SETH");
            CGameWorld* pWorld = GameWorldMgr_FindByCodeName(strWorld,
                                                             GetSingleton_CGameWorldMgr());
            BYTE byOpen;
            BYTE byValue;
            const BYTE* pRef = pWorld ? *(const BYTE**)((BYTE*)pWorld + 4) : NULL;
            if (pRef)
            {
                DWORD dwKey = GameWorld_MakeKey(*(const WORD*)pRef, 1);
                byOpen = GameWorldMgr_Sub5F87E0(GetSingleton_CGameWorldMgr(), dwKey);
                byValue = pRef[0x24];
            }
            else
            {
                byOpen = 0;
                byValue = 0;
                BSAssertFail();
            }
            pAck->WriteBytes(&byOpen, 1);
            pAck->WriteBytes(&byValue, 1);
        }
    }
    if (pTarget->IsChar() == 1 || pTarget->IsStruct())
    {
        pPC->m_RelationMgr.DetachFirst(0);
        if (pTarget != pPC)
        {
            pTarget->WriteAvailableInteractions((DWORD)pPC, pAck);
            if (pTarget->IsChar() && !pTarget->IsPet())
            {
                int nRange = 0x140;
                if (pTarget->IsMonster())
                    nRange = 0x38E;
                pPC->m_RelationMgr.GetRelation(0)->Observe(pTarget, 2, nRange);   // sub_4F9A90
            }
        }
        if (pTarget->HasFortressID())
        {
            DWORD dwTaxRate = pTarget->GetFortressTaxRate(0);                   // sub_4862A0
            pAck->WriteBytes(&dwTaxRate, 2);
        }
        TrijobBlock_Sub60E690(pTarget, &pPC->m_Trijob, pAck);
    }
    else
    {
        byResult = 2;
        pAck->WriteBytes(&byResult, 1);
        pAck->WriteBytes(&wResult, 2);
    }
    return pPC->SendMsgToPeer(pAck);
}
