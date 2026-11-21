// GObjPC_Select.cpp: the select requests of a player that answer 0xB045 (the target of another
// player, the select through the world controller) and the resurrection request.

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/EventArg.h"
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GItemExpendable.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Requests.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/LogBuilder.h"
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
