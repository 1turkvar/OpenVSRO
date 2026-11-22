#include "GameServer/GameMsg3833.h"

#include <new>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"     // g_pBSNet
#include "GameServer/AsyncJob.h"            // AJ_TELEPORT_POINT
#include "GameServer/GameServerExtern.h"    // GObjChar_4E0B50, MainProcess_SendToShardManager
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPCState.h"         // PC_STATE_PK
#include "GameServer/LogBuilder.h"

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
