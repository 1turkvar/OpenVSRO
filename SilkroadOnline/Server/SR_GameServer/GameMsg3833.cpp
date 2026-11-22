#include "SR_GameServer/GameMsg3833.h"

#include <new>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "SR_GameServer/AsyncJobMgr.h"            // AJ_TELEPORT_POINT
#include "SR_GameServer/GameExtern.h"          // GameMsg_5BA170
#include "SR_GameServer/GameServerExtern.h"    // GObjChar_4E0B50, MainProcess_SendToShardManager
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorldExtern.h"     // GObjPC_SendError
#include "SR_GameServer/GameWorldMgr.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCState.h"         // PC_STATE_PK
#include "SR_GameServer/LogBuilder.h"

namespace
{

const WORD MSG_SM_TELEPORT_REPORT   = 0x7CE6;
const BYTE TELEPORT_REPORT_KIND     = 6;

// The inlined constructor of the point (both WORDs of +0 are 1; the world region overwrites
// them).
AJ_TELEPORT_POINT* NewTeleportPoint()
{
    AJ_TELEPORT_POINT* pPoint = (AJ_TELEPORT_POINT*)::operator new(sizeof(AJ_TELEPORT_POINT));
    if (pPoint)
    {
        ((WORD*)pPoint)[0] = 1;
        ((WORD*)pPoint)[1] = 1;
    }
    return pPoint;
}

void SetTeleportPoint(AJ_TELEPORT_POINT* pPoint, const DWORD* pdwWorldRegion, WORD wRegionID,
                      const float* pPos)
{
    pPoint->dwWorldRegion = *pdwWorldRegion;
    pPoint->wRegionID = wRegionID;
    pPoint->afPos[0] = pPos[0];
    pPoint->afPos[1] = pPos[1];
    pPoint->afPos[2] = pPos[2];
}

// The common tail: the last teleport position, the stop facing the move angle and the
// teleport job (state 1, kind 3, the point owned by the job).
void StartTeleport(CGObjPC* pPC, AJ_TELEPORT_POINT* pPoint, float fTimer)
{
    pPC->SaveCurPosAsLastTelPosition();
    pPC->StopMove(pPC->GetMoveAngle(), 1);
    GObjChar_4E0B50((CGObjChar*)pPC, (DWORD)pPoint, 1, 3, fTimer, AJ_TARGET_POINT);
}

} // namespace

// sub_5BA520
BOOL GameMsg3833_TeleportAndReport(CGObjPC* pPC, const float* pPos,
                                   const DWORD* pdwWorldRegion, WORD wRegionID)
{
    AJ_TELEPORT_POINT* pPoint = NewTeleportPoint();
    if (!pPoint)
    {
        BSAssertFail();
        return FALSE;
    }
    SetTeleportPoint(pPoint, pdwWorldRegion, wRegionID, pPos);
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0xF4, 1, 0);
    StartTeleport(pPC, pPoint, 5.0f);

    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_SM_TELEPORT_REPORT);
    BYTE byKind = TELEPORT_REPORT_KIND;
    pMsg->WriteBytes(&byKind, 1);
    DWORD dwJID = pPC->GetJID();
    pMsg->WriteBytes(pdwWorldRegion, 4);
    pMsg->WriteBytes(&dwJID, 4);
    MainProcess_SendToShardManager(pMsg);
    return TRUE;
}

// sub_5BA690
BOOL GameMsg3833_Teleport(CGObjPC* pPC, const float* pPos, const DWORD* pdwWorldRegion,
                          WORD wRegionID)
{
    if (pPC->QB_IsBlocked(0x20000) || pPC->GetTeleportState() ||
        pPC->m_pLifeState[PC_STATE_PK] == 2 || pPC->IHaveCart())
    {
        return FALSE;
    }
    AJ_TELEPORT_POINT* pPoint = NewTeleportPoint();
    if (!pPoint)
    {
        BSAssertFail();
        return FALSE;
    }
    SetTeleportPoint(pPoint, pdwWorldRegion, wRegionID, pPos);
    GetSingleton_CLogBuilder()->LogChar(NULL, pPC, 0x51, 1, 0);
    StartTeleport(pPC, pPoint, 0.0f);
    return TRUE;
}

namespace
{

const WORD MSG_TELEPORT_3833_ACK    = 0xB51C;

const BYTE MSG3833_TELEPORT         = 1;
const BYTE MSG3833_TELEPORT_ANSWER  = 4;

const WORD TELEPORT_ERROR_STATE     = 0x1C0B;

// The 12-byte position block of the 0x3833 message.
struct MSG3833_POS
{
    float   afPos[3];
};

} // namespace

// sub_5BA490
WORD GameMsg3833_CheckEnterWorld(CGObjPC* pPC, const WORD* pwWorldLayer)
{
    CGameWorld* pWorld = GetSingleton_CGameWorldMgr()->FindWorld(pwWorldLayer[0]);
    if (!pWorld)
        return 2;
    if (pPC->m_pLifeState[6])
        return TELEPORT_ERROR_STATE;
    DWORD dwResult = pWorld->CheckEnter(pPC, pwWorldLayer[1]);
    if (dwResult == 1)
        return 1;
    WORD wError;
    GetSingleton_CGameWorldMgr()->ToErrorCode(&wError, &dwResult);
    return wError;
}

// sub_5BA170 (__stdcall packet): kind 1 teleports the player of the JID; kind 4 is the shard
// manager's answer to a teleport request of the player: 0xB51C {1} (the packet released after
// the send) or the error. The dispatcher ignores eax.
void __stdcall GameMsg_5BA170(CMsg* pMsg)
{
    BYTE byKind = pMsg->ReadForwardOnly<BYTE>();
    if (byKind == MSG3833_TELEPORT)
    {
        DWORD dwWorldRegion = 0x10001;
        DWORD dwJID;
        WORD wRegionID;
        MSG3833_POS pos;
        DWORD dwValue;
        *pMsg >> dwJID;
        *pMsg >> dwWorldRegion;
        *pMsg >> wRegionID;
        *pMsg >> pos;
        *pMsg >> dwValue;
        CGObjPC* pPC = Game_FindPCByJID(dwJID);
        if (pPC)
            GameMsg3833_Teleport(pPC, pos.afPos, &dwWorldRegion, wRegionID);
        return;
    }
    if (byKind != MSG3833_TELEPORT_ANSWER)
    {
        BSAssertFail();
        return;
    }

    // The answer byte is read into the low byte of the DWORD that held the packet pointer.
    DWORD dwAnswer = (DWORD)(UINT_PTR)pMsg;
    DWORD dwWorldRegion = 0x10001;
    WORD wError = 2;
    DWORD dwJID;
    WORD wRegionID;
    MSG3833_POS pos;
    DWORD dwValue;
    BYTE byAnswer;
    *pMsg >> byAnswer;
    dwAnswer = (dwAnswer & ~0xFFu) | byAnswer;
    *pMsg >> dwJID;
    *pMsg >> dwWorldRegion;
    *pMsg >> wRegionID;
    *pMsg >> pos;
    *pMsg >> dwValue;
    CGObjPC* pPC = Game_FindPCByJID(dwJID);
    if (!pPC)
    {
        BSAssertFail();
        pMsg->SkipRemaining();
        return;
    }
    if (byAnswer != 1)
    {
        pMsg->SkipRemaining();
        // BUG(GS-1753): the entry result is the DWORD whose upper bytes are those of the packet
        // pointer, so the error code depends on the packet's address (mostly 2).
        GetSingleton_CGameWorldMgr()->ToErrorCode(&wError, &dwAnswer);
        GObjPC_SendError(pPC, MSG_TELEPORT_3833_ACK, wError);
        return;
    }
    WORD wResult = GameMsg3833_CheckEnterWorld(pPC, (const WORD*)&dwWorldRegion);
    if (wResult != 1)
    {
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_TELEPORT_3833_ACK, wResult);
        return;
    }
    if (!GameMsg3833_TeleportAndReport(pPC, pos.afPos, &dwWorldRegion, wRegionID))
    {
        BSAssertFail();
        pMsg->SkipRemaining();
        GObjPC_SendError(pPC, MSG_TELEPORT_3833_ACK, 2);
        return;
    }
    CMsg* pAck = pPC->AllocMsgForPeer(MSG_TELEPORT_3833_ACK);
    BYTE byResult = 1;
    pAck->WriteBytes(&byResult, 1);
    pPC->SendMsgToPeer(pAck);
    g_pBSNet->ReleaseMsg(pAck);
}

