// GObjPC_Trade.cpp: the trade requests of a player (part 42): the request to the other player
// and the confirm, exchange and cancel steps of CTradeMgr (TradeMgr.cpp).

#include "SR_GameServer/Object/GObjPC_Trade.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/FleaMarket.h"          // GObjPC_4F0A00, GObjPC_Slot426
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameServerExtern.h"    // Game_FindObjectByID
#include "SR_GameServer/GameWorldExtern.h"     // GObjPC_SendError
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjRelationMgr.h"         // GObjChar_GetPlacePos
#include "SR_GameServer/TradeMgr.h"

namespace
{

const WORD MSG_TRADE_REQUEST_ACK    = 0xB081;
const WORD MSG_TRADE_CONFIRM_ACK    = 0xB082;
const WORD MSG_TRADE_EXCHANGE_ACK   = 0xB083;
const WORD MSG_TRADE_CANCEL_ACK     = 0xB084;

const WORD TRADE_ERROR_CANNOT       = 0x181D;
const WORD TRADE_ERROR_CANCELLED    = 0x182C;
const WORD TRADE_ERROR_STALL        = 0x1833;
const WORD TRADE_ERROR_BLOCKED      = 0x185F;

// The job block of the trade, the trade distance.
const DWORD QB_BLOCK_TRADE          = 0x100;
const float TRADE_MAX_DISTANCE      = 320.0f;

void SendOk(CGObjPC* pPC, WORD wOpcode)
{
    CMsg* pAck = pPC->AllocMsgForPeer(wOpcode);
    BYTE byOk = 1;
    pAck->WriteBytes(&byOk, 1);
    pPC->SendMsgToPeer(pAck);
}

void SendRefused(CGObjPC* pPC, CMsg* pMsg, WORD wOpcode, WORD wError)
{
    pMsg->SkipRemaining();
    GObjPC_SendError(pPC, wOpcode, wError);
}

// The answer of a trade step; a result that ends the trade closes it.
void PC_FinishTradeStep(CGObjPC* pPC, CMsg* pMsg, WORD wAck, WORD wResult)
{
    if (wResult == 1)
        SendOk(pPC, wAck);
    else
        SendRefused(pPC, pMsg, wAck, wResult);
    if (GObjPC_IsTradeCloseError(wResult) == 1)
        GetSingleton_CTradeMgr()->CloseTradeSession(pPC->m_dwGameID, pPC->m_dwTradeID, wResult);
}

} // namespace

BOOL GObjPC_IsTradeCloseError(WORD wError)
{
    return wError == 2 || wError == 3 || wError == 5 || wError == 0x181B || wError == 0x1825 ||
           wError == 0x181F || wError == 0x1820 || wError == 0x1823 || wError == 0x1841 ||
           wError == 0x1811 || wError == 0x181C;
}

void GObjPC_OnTradeReq(CGObjPC* pPC, CMsg* pMsg)
{
    if (GObjPC_4F0A00(pPC, 1) == 1)
    {
        pMsg->SkipRemaining();
        return;
    }
    if (pPC->QB_IsBlocked(QB_BLOCK_TRADE))
    {
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, TRADE_ERROR_BLOCKED);
        return;
    }
    GObjPC_Slot426(pPC);
    DWORD dwTargetID;
    *pMsg >> dwTargetID;
    if (dwTargetID == pPC->m_dwGameID)
    {
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, 3);
        return;
    }
    CGObjChar* pTarget = Game_FindObjectByID(dwTargetID);
    if (!pTarget || !pTarget->IsPC())
    {
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, 3);
        return;
    }
    if (!GObjPC_CanStartTrade(pPC))
    {
        BYTE* pState = pPC->m_pLifeState;
        if (pPC->GetLifeState() != 1 || pState[7] == 1)
        {
            SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, TRADE_ERROR_CANNOT);
            return;
        }
        BYTE byState = pState[6];
        if (byState == 2 || byState == 7)
        {
            SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, TRADE_ERROR_STALL);
            return;
        }
        if (byState != 1)
        {
            SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, TRADE_ERROR_CANNOT);
            return;
        }
        // A trade is running already: with the same player nothing happens, another trade is
        // cancelled first (its answer read from a message of its own).
        if (!pPC->m_dwTradeID)
            BSAssertFail();
        DWORD dwTradeID = pPC->m_dwTradeID;
        if (GetSingleton_CTradeMgr()->IsParticipant(dwTradeID, dwTargetID) == 1)
            return;
        CMsg msgCancel;
        GObjPC_OnTradeCancelReq(pPC, &msgCancel);
    }

    float vTo[3];
    vTo[0] = GObjChar_GetPlacePos(pPC)[0];
    vTo[1] = GObjChar_GetPlacePos(pPC)[1];
    vTo[2] = GObjChar_GetPlacePos(pPC)[2];
    float vFrom[3];
    vFrom[0] = GObjChar_GetPlacePos(pTarget)[0];
    vFrom[1] = GObjChar_GetPlacePos(pTarget)[1];
    vFrom[2] = GObjChar_GetPlacePos(pTarget)[2];
    WORD wRegion;
    WORD wTargetRegion;
    const WORD* pRegion = pPC->GetRegionID(&wRegion);
    const WORD* pTargetRegion = pTarget->GetRegionID(&wTargetRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, vTo, vFrom, pTargetRegion, pRegion);
    if (!(Vec3_Length(vOffset) < TRADE_MAX_DISTANCE))
    {
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, 4);
        return;
    }
    DWORD dwTradeID = 0;
    WORD wResult = GetSingleton_CTradeMgr()->OpenTradeSession(pPC, dwTargetID, &dwTradeID);
    if (wResult != 1)
        SendRefused(pPC, pMsg, MSG_TRADE_REQUEST_ACK, wResult);
}

void GObjPC_OnTradeConfirmReq(CGObjPC* pPC, CMsg* pMsg)
{
    GObjPC_Slot426(pPC);
    WORD wResult = GetSingleton_CTradeMgr()->ConfirmTrade(pPC);
    PC_FinishTradeStep(pPC, pMsg, MSG_TRADE_CONFIRM_ACK, wResult);
}

void GObjPC_OnTradeExchangeReq(CGObjPC* pPC, CMsg* pMsg)
{
    GObjPC_Slot426(pPC);
    WORD wResult = GetSingleton_CTradeMgr()->Exchange(pPC);
    PC_FinishTradeStep(pPC, pMsg, MSG_TRADE_EXCHANGE_ACK, wResult);
}

void GObjPC_OnTradeCancelReq(CGObjPC* pPC, CMsg* pMsg)
{
    DWORD dwTradeID = pPC->m_dwTradeID;
    WORD wResult = GetSingleton_CTradeMgr()->CloseTradeSession(pPC->m_dwGameID, dwTradeID,
                                                               TRADE_ERROR_CANCELLED);
    if (wResult == 1)
        SendOk(pPC, MSG_TRADE_CANCEL_ACK);
    else
        SendRefused(pPC, pMsg, MSG_TRADE_CANCEL_ACK, wResult);
}
