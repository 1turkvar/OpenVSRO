#include "SR_GameServer/GCharAutoNavigator.h"

#include <math.h>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GObjChar.h"            // Provided by GS25 (branch wt/gs25)
#include "SR_GameServer/GObjMoverByCmd.h"          // Provided by GS20b (branch wt/gs20b)
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"

namespace
{

// +0xC44 of a character (the skill block +0x214): set while a cast keeps the character in place.
inline DWORD CastLock(CGObjChar* pChar)
{
    return *(const DWORD*)((const BYTE*)pChar + 0xC44);
}
// +0x1D18 of a player: the vehicle it rides (+8 its game ID).
inline BYTE* RiddenCOS(CGObjChar* pPC)
{
    return *(BYTE**)((BYTE*)pPC + 0x1D18);
}

// Queues the move to the destination: 0x70C5 (the vehicle and 1) for a player on a vehicle
// (slot 336), 0x7021 otherwise. bAssertCOS: the vehicle is asserted (the step back only).
CMsg* AllocMoveCmd(CGObjChar* pOwner, BOOL bAssertCOS)
{
    CMsg* pMsg;
    if (pOwner->IsPC() && pOwner->IsRiding())
    {
        pMsg = pOwner->m_pCmdSource->AllocCmdMsg(0x70C5);
        if (bAssertCOS && !RiddenCOS(pOwner))
            BSAssertFail();
        DWORD dwCOSID = *(DWORD*)(RiddenCOS(pOwner) + 8);
        pMsg->WriteBytes(&dwCOSID, 4);
        BYTE byOne = 1;
        pMsg->WriteBytes(&byOne, 1);
    }
    else
    {
        pMsg = pOwner->m_pCmdSource->AllocCmdMsg(0x7021);
    }
    return pMsg;
}

// The command of a move by destination (type 1; the speed mode and the angle are not written).
void FillMove(GOBJ_MOVE_INFO* pMove, WORD wRegionID, const float* pPos)
{
    memset(pMove, 0, sizeof(*pMove));
    pMove->byType = GOBJ_MOVE_BY_DEST;
    pMove->wRegionID = wRegionID;
    pMove->x = (int)pPos[0];
    pMove->y = (int)pPos[1];
    pMove->z = (int)pPos[2];
}

} // namespace

CGCharAutoNavigator::CGCharAutoNavigator()
{
    m_pOwner = NULL;
    m_dwTargetID = 0;
    m_dwChaserID = 0;
}

CGCharAutoNavigator::~CGCharAutoNavigator()
{
    Release();
}

BOOL CGCharAutoNavigator::SetOwner(CGObjChar* pOwner)
{
    m_pOwner = pOwner;
    return TRUE;
}

void CGCharAutoNavigator::Release()
{
    m_pOwner = NULL;
    m_dwTargetID = 0;
    m_wMinRange = 0;
    m_wMaxRange = 0;
    m_by10 = 0;
    m_dwLastUpdate = 0;
    m_dwChaserID = 0;
}

void CGCharAutoNavigator::SetRange(WORD wMinRange, WORD wMaxRange)
{
    m_wMinRange = wMinRange;
    m_wMaxRange = wMaxRange;
}

BOOL CGCharAutoNavigator::HasTarget()
{
    return Game_FindObjectByID(m_dwTargetID) != NULL;
}

void CGCharAutoNavigator::ClearTarget()
{
    if (!m_dwTargetID)
        return;
    CGObjChar* pTarget = Game_FindObjectByID(m_dwTargetID);
    if (pTarget && pTarget->IsChar())
        pTarget->m_AutoNavigator.m_dwChaserID = 0;
    m_dwTargetID = 0;
}

BOOL CGCharAutoNavigator::SetTarget(DWORD dwTargetID, WORD wMinRange, WORD wMaxRange)
{
    if (CastLock(m_pOwner))
        return FALSE;
    CGObjChar* pTarget = Game_FindObjectByID(dwTargetID);
    if (!pTarget)
        return FALSE;
    ClearTarget();
    pTarget->IsPC();
    if (pTarget->IsPC())
        pTarget->m_AutoNavigator.m_dwChaserID = m_pOwner->m_dwGameID;
    m_dwTargetID = dwTargetID;
    m_wMinRange = wMinRange;
    m_wMaxRange = wMaxRange;
    if (wMaxRange == wMinRange && wMinRange < 10)
        m_wMaxRange = wMaxRange + 2;
    m_dwLastUpdate = 0;
    return TRUE;
}

void CGCharAutoNavigator::Stop(BOOL bStopMove)
{
    if (m_pOwner->IsMoving())
        m_pOwner->StopMove(m_pOwner->GetMoveAngle(), bStopMove);
    if (m_pOwner)
        m_pOwner->GetLifeState();
    ClearTarget();
}

void CGCharAutoNavigator::Update()
{
    if (!m_dwTargetID)
        return;
    if (!HasTarget())
    {
        Stop(TRUE);
        return;
    }
    if (GetTickCount() - m_dwLastUpdate < 100)
        return;
    if (m_pOwner->GetLifeState() == 2)
    {
        Stop(TRUE);
        return;
    }
    m_dwLastUpdate = GetTickCount();

    CGObjChar* pTarget = Game_FindObjectByID(m_dwTargetID);
    if (!pTarget)
        BSAssertFail();

    // A structure is approached at the place +0x2284 of the player.
    GOBJ_PLACE dest;
    if (pTarget->IsSiegeStruct() && m_pOwner->IsPC())
    {
        GOBJ_PLACE place;
        dest = *GObjPC_CopyPlace2284(&place, m_pOwner);
    }
    else
    {
        dest = GObj_Place(pTarget);
    }
    float afFrom[3];
    afFrom[0] = GObj_Place(m_pOwner).x;
    afFrom[1] = GObj_Place(m_pOwner).y;
    afFrom[2] = GObj_Place(m_pOwner).z;
    WORD wOwnerRegion;
    float afOffset[3];
    Region_GetOffset(afOffset, &dest.x, afFrom, m_pOwner->GetRegionID(&wOwnerRegion),
                     &dest.wRegionID);
    float fDist = Vec3_Length(afOffset);
    if (fDist > 1000.0)
    {
        Stop(TRUE);
        return;
    }

    int nRadius = m_pOwner->GetBCRadius();
    if (pTarget->IsChar())
        nRadius += pTarget->GetBCRadius();

    GOBJ_POSITION pos;
    GOBJ_MOVE_INFO move;
    if ((float)(nRadius - 4) > fDist && nRadius < m_wMinRange)
    {
        // Too close: one radius back, away from the target (Y left as it is).
        Vec3_Normalize(afOffset);
        float fStep = (float)nRadius;
        float afPos[3];
        afPos[0] = GObj_Place(m_pOwner).x - afOffset[0] * fStep;
        afPos[1] = (float)(GObj_Place(m_pOwner).y - 0.0 * fStep);
        afPos[2] = GObj_Place(m_pOwner).z - fStep * afOffset[2];
        WORD wRegionID = *m_pOwner->GetRegionID(&wOwnerRegion);
        Region_Normalize(afPos, &wRegionID);
        FillMove(&move, wRegionID, afPos);
        GetSingleton_CMap();
        if (!Map_FindRegion((DWORD*)m_pOwner->GetWorldID(&pos), wRegionID))
        {
            Stop(TRUE);
            return;
        }
        CMsg* pMsg = AllocMoveCmd(m_pOwner, TRUE);
        if (!pMsg)
            BSAssertFail();
        MoveInfo_Write(&move, pMsg, FALSE);
        if (!m_pOwner->m_pCmdSource->PushCmd(pMsg))
        {
            pMsg->SkipRemaining();
            m_pOwner->m_pCmdSource->ReleaseCmdMsg(pMsg);
        }
        return;
    }

    if (!((float)m_wMaxRange < fDist))
        return;

    // Too far: towards the target until the minimum range.
    Vec3_Normalize(afOffset);
    if (m_pOwner->IsMoving())
    {
        // Already heading there (15 degrees at most).
        float fDot = (float)(afOffset[0] * m_pOwner->m_vDir[0] + m_pOwner->m_vDir[1] * 0.0
                             + m_pOwner->m_vDir[2] * afOffset[2]);
        if (acos(fDot) < 0.2617994f)
            return;
    }
    float fStep = fDist > (float)m_wMinRange ? fDist - (float)m_wMinRange : fDist;
    float afPos[3];
    afPos[0] = GObj_Place(m_pOwner).x + afOffset[0] * fStep;
    afPos[1] = (float)(GObj_Place(m_pOwner).y + 0.0 * fStep);
    afPos[2] = GObj_Place(m_pOwner).z + fStep * afOffset[2];
    WORD wRegionID = *m_pOwner->GetRegionID(&wOwnerRegion);
    Region_Normalize(afPos, &wRegionID);
    GetSingleton_CMap();
    if (!Map_FindRegion((DWORD*)m_pOwner->GetWorldID(&pos), wRegionID))
    {
        Stop(TRUE);
        return;
    }
    FillMove(&move, wRegionID, afPos);
    CMsg* pMsg = AllocMoveCmd(m_pOwner, FALSE);
    if (!pMsg)
        BSAssertFail();
    MoveInfo_Write(&move, pMsg, FALSE);
    if (!m_pOwner->m_pCmdSource->PushCmd(pMsg))
    {
        pMsg->SkipRemaining();
        m_pOwner->m_pCmdSource->ReleaseCmdMsg(pMsg);
        return;
    }
    if (m_pOwner->GetMotionState() == 3)
        return;
    // Running (motion 3).
    pMsg = m_pOwner->m_pCmdSource->AllocCmdMsg(0x704F);
    BYTE byMotion = 3;
    pMsg->WriteBytes(&byMotion, 1);
    if (!m_pOwner->m_pCmdSource->PushCmd(pMsg))
    {
        pMsg->SkipRemaining();
        m_pOwner->m_pCmdSource->ReleaseCmdMsg(pMsg);
    }
}
