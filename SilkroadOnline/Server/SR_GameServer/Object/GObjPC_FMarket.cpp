// GObjPC_FMarket.cpp: the stall (flea market) of a player: its state on the player and the open,
// change, visit and leave requests (part 42). The stall itself is CFleaMarket (FleaMarket.cpp).

#include "SR_GameServer/FleaMarket.h"

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCProvidedA.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/GObjRelationMgr.h"     // GObjChar_GetPlacePos

namespace
{

const WORD MSG_FMARKET_OPEN_ACK     = 0xB0B1;
const WORD MSG_FMARKET_ENTER_ACK    = 0xB0B3;
const WORD MSG_FMARKET_LEAVE_ACK    = 0xB0B5;
const WORD MSG_FMARKET_CHANGE_ACK   = 0xB0BA;

// The trade / stall state of the player (state block +6).
const BYTE FMARKET_STATE_NONE       = 0;
const BYTE FMARKET_STATE_VISITOR    = 2;
const BYTE FMARKET_STATE_OWNER      = 4;

const WORD FMARKET_ERROR_NOT_IN     = 0x3C0F;
const WORD FMARKET_ERROR_NOT_HERE   = 0x3C16;
const WORD FMARKET_ERROR_CLOSED     = 0x3C2A;
const WORD FMARKET_ERROR_BLOCKED    = 0x3C32;
const WORD FMARKET_ERROR_BLOCKED2   = 0x3C33;
const WORD FMARKET_ERROR_RIDING     = 0x3C34;
const WORD FMARKET_ERROR_STATE_C    = 0x3C39;
const WORD FMARKET_ERROR_JOB        = 0x3C3B;

// The reasons of a close with their own log kind.
const WORD FMARKET_CLOSE_LEAVE_WORLD = 0x3C15;
const WORD FMARKET_CLOSE_BY_OWNER   = 0x3C17;
const WORD FMARKET_CLOSE_SOLD_OUT   = 0x3C2F;

// The log operations of the stall.
const BYTE LOG_OP_FMARKET_OPEN      = 0x46;
const BYTE LOG_OP_FMARKET_CLOSE     = 0x47;

// The job block of the stall requests, the target filter, the visit distance.
const DWORD QB_BLOCK_FMARKET        = 0x200;
const DWORD TARGET_FILTER_FMARKET   = 38;
const double FMARKET_MAX_DISTANCE   = 100.0;

// The job state without a job (slot 71), the motion state of a sitting player (slot 63).
const BYTE JOB_STATE_NONE           = 4;
const BYTE MOTION_STATE_SIT         = 4;

inline CFleaMarket* PC_GetStall(CGObjPC* pPC)
{
    return (CFleaMarket*)pPC->m_pStall;
}

// The answer {1} of a request.
void SendOk(CGObjPC* pPC, WORD wOpcode)
{
    CMsg* pAck = pPC->AllocMsgForPeer(wOpcode);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

// The failure answer of a request whose rest is skipped first.
void SendRefused(CGObjPC* pPC, CMsg* pMsg, WORD wOpcode, WORD wError)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, wOpcode, wError);
}

} // namespace

BOOL GObjPC_IsFMarketAllowed(CGObjPC* pPC)
{
    void* pController = pPC->m_WorldContext.m_pController;
    if (!pController)
    {
        BSAssertFail();
        return FALSE;
    }
    return WorldContextController_Slot7(pController, pPC);
}

BOOL GObjPC_IsFMarketOwner(CGObjPC* pPC)
{
    CFleaMarket* pMarket = PC_GetStall(pPC);
    return pMarket && GObjPC_StateBlock(pPC)[6] == FMARKET_STATE_OWNER &&
           pMarket->m_pOwner == pPC;
}

WORD GObjPC_CanEnterFMarket(CGObjPC* pOwner, CGObjPC* pVisitor)
{
    CFleaMarket* pMarket = PC_GetStall(pOwner);
    if (pMarket && GObjPC_IsFMarketOwner(pOwner))
        return pMarket->CanEnter(pVisitor);
    return 3;
}

void GObjPC_CloseOwnFMarket(CGObjPC* pPC, WORD wError)
{
    if (!GObjPC_IsFMarketOwner(pPC))
        return;
    GetSingleton_CFMarketManager()->Close(pPC->m_dwGameID, wError);
    GObjPC_StateBlock(pPC)[6] = FMARKET_STATE_NONE;
    DWORD dwKind;
    __int64 nValue = 0;
    switch (wError)
    {
    case FMARKET_CLOSE_LEAVE_WORLD:
        dwKind = 2;
        break;
    case FMARKET_CLOSE_BY_OWNER:
        dwKind = 1;
        break;
    case FMARKET_CLOSE_SOLD_OUT:
        dwKind = 4;
        break;
    default:
        dwKind = 0;
        nValue = wError;
        break;
    }
    GetSingleton_CLogBuilder()->LogItem(pPC, NULL, LOG_OP_FMARKET_CLOSE, 0xFF, 0xFF, dwKind,
                                        nValue, NULL, NULL, 0);
}

void GObjPC_SetFMarket(CGObjPC* pPC, CFleaMarket* pMarket, BOOL bOwner)
{
    pPC->m_pStall = pMarket;
    if (pMarket)
    {
        if (bOwner == 1)
        {
            GObjPC_StateBlock(pPC)[6] = FMARKET_STATE_OWNER;
            GStorage_ProtectItemsFromPenaltyDrop(&pPC->m_Inventory, 1);
        }
        else
        {
            GObjPC_StateBlock(pPC)[6] = FMARKET_STATE_VISITOR;
        }
    }
    else
    {
        if (bOwner == 1)
            GStorage_ProtectItemsFromPenaltyDrop(&pPC->m_Inventory, 0);
        GObjPC_StateBlock(pPC)[6] = FMARKET_STATE_NONE;
    }
}

void GObjPC_LeaveFMarket(CGObjPC* pPC)
{
    CFleaMarket* pMarket = PC_GetStall(pPC);
    if (!pMarket)
        return;
    pMarket->RemoveParticipant(pPC);
    GObjPC_SetFMarket(pPC, NULL, GObjPC_StateBlock(pPC)[6] == FMARKET_STATE_OWNER);
}

void GObjPC_OnFMarketOpenReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 1) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    if (pPC->QB_IsBlocked(QB_BLOCK_FMARKET))
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_BLOCKED);
        return;
    }
    if (!GObjPC_IsFMarketAllowed(pPC))
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_NOT_HERE);
        return;
    }
    BYTE* pState = GObjPC_StateBlock(pPC);
    if (pState[0x0E])
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_RIDING);
        return;
    }
    if (pState[0x0C] == 2)
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_STATE_C);
        return;
    }
    if (pPC->GetJobState() != JOB_STATE_NONE)
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_JOB);
        return;
    }
    if (pPC->GetMotionState() == MOTION_STATE_SIT)
        pPC->ChangeMotion(MOTION_STATE_SIT);
    GObjPC_Slot426(pPC);
    CFleaMarket* pMarket = NULL;
    WORD wResult = GetSingleton_CFMarketManager()->Open(pPC, pMsg, &pMarket);
    if (wResult != 1)
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, wResult);
        return;
    }
    GObjPC_SetFMarket(pPC, pMarket, 1);
    SendOk(pPC, MSG_FMARKET_OPEN_ACK);
    GetSingleton_CLogBuilder()->LogItem(pPC, NULL, LOG_OP_FMARKET_OPEN, 0xFF, 0xFF, 0, 0, NULL,
                                        NULL, 0);
}

void GObjPC_OnFMarketChangeReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (!GObjPC_IsFMarketOwner(pPC))
    {
        SendRefused(pPC, pMsg, MSG_FMARKET_CHANGE_ACK, FMARKET_ERROR_CLOSED);
        return;
    }
    CMsg* pAns = GameMsg_Alloc(MSG_FMARKET_CHANGE_ACK);
    CFleaMarket* pMarket = PC_GetStall(pPC);
    WORD wResult = pMarket->OnChangeRequest(pMsg, pAns);
    if (wResult == 1)
    {
        pMarket->BroadcastToParticipants(pAns);
        return;
    }
    pMsg->SkipRemaining();
    g_pBSNet->ReleaseMsg(pAns);
    GObjPC_SendError(pPC, MSG_FMARKET_CHANGE_ACK, wResult);
}

void GObjPC_OnSkippedReq(CGObjPC* /*pPC*/, CMsg* pMsg)
{
    pMsg->SkipRemaining();
}

void GObjPC_OnFMarketEnterReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 1) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    if (pPC->QB_IsBlocked(QB_BLOCK_FMARKET))
    {
        // BUG(GS-832): the refusal goes out with the opcode of the open answer.
        SendRefused(pPC, pMsg, MSG_FMARKET_OPEN_ACK, FMARKET_ERROR_BLOCKED2);
        return;
    }
    DWORD dwTargetID = 0;
    CGObjChar* pTarget = NULL;
    WORD wResult;
    if (!GObjPC_IsFMarketAllowed(pPC))
    {
        wResult = FMARKET_ERROR_NOT_HERE;
    }
    else
    {
        *pMsg >> dwTargetID;
        wResult = GObjChar_FindTarget(dwTargetID, pPC, &pTarget, TARGET_FILTER_FMARKET);
        if (wResult == 1)
        {
            float vTo[3];
            vTo[0] = GObjChar_GetPlacePos(pTarget)[0];
            vTo[1] = GObjChar_GetPlacePos(pTarget)[1];
            vTo[2] = GObjChar_GetPlacePos(pTarget)[2];
            float vFrom[3];
            vFrom[0] = GObjChar_GetPlacePos(pPC)[0];
            vFrom[1] = GObjChar_GetPlacePos(pPC)[1];
            vFrom[2] = GObjChar_GetPlacePos(pPC)[2];
            WORD wTargetRegion;
            WORD wRegion;
            const WORD* pTargetRegion = pTarget->GetRegionID(&wTargetRegion);
            const WORD* pRegion = pPC->GetRegionID(&wRegion);
            float vOffset[3];
            Region_GetOffset(vOffset, vTo, vFrom, pRegion, pTargetRegion);
            CGObjPC* pOwner = (CGObjPC*)pTarget;
            if (Vec3_Length(vOffset) > FMARKET_MAX_DISTANCE)
            {
                wResult = 4;
            }
            else if (!pTarget->IsPC())
            {
                wResult = 3;
            }
            else if (!GObjPC_IsFMarketOwner(pOwner) ||
                     GObjPC_CanEnterFMarket(pOwner, pPC) != 1)
            {
                wResult = FMARKET_ERROR_CLOSED;
            }
            else
            {
                GObjPC_Slot426(pPC);
                if (GObjPC_StateBlock(pPC)[6] || pPC->m_pStall)
                    BSAssertFail();
                CFleaMarket* pMarket = PC_GetStall(pOwner);
                if (!pMarket)
                    BSAssertFail();
                wResult = pMarket->AddParticipant(pPC);
                if (wResult == 1)
                {
                    GObjPC_SetFMarket(pPC, pMarket, 0);
                    CMsg* pAck = pPC->AllocMsgForPeer(MSG_FMARKET_ENTER_ACK);
                    BYTE byOk = 1;
                    pAck->WriteBytes(&byOk, 1);
                    pMarket->WriteInfo(pAck, pPC);
                    pPC->SendMsgToPeer(pAck);
                    return;
                }
            }
        }
    }
    SendRefused(pPC, pMsg, MSG_FMARKET_ENTER_ACK, wResult);
}

void GObjPC_OnFMarketLeaveReq(CGObjPC* pPC, CMsg* /*pMsg*/)
{
    if (GObjPC_StateBlock(pPC)[6] != FMARKET_STATE_VISITOR)
    {
        GObjPC_SendError(pPC, MSG_FMARKET_LEAVE_ACK, FMARKET_ERROR_NOT_IN);
        GObjPC_Disconnect(pPC, 4);
        return;
    }
    if (!pPC->m_pStall)
    {
        GObjPC_SendError(pPC, MSG_FMARKET_LEAVE_ACK, FMARKET_ERROR_NOT_IN);
        return;
    }
    GObjPC_LeaveFMarket(pPC);
    SendOk(pPC, MSG_FMARKET_LEAVE_ACK);
}
