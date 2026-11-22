#include "SR_GameServer/GObjMover.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObjMoverByCmd.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameWorldExtern.h"

namespace
{

// 0xB45C20 / 0xB45C18: pi and 2 pi as floats, used as doubles.
const double GOBJ_PI_F = 3.1415927410125732;
const double GOBJ_2PI_F = 6.283185482025146;

} // namespace

void Vec3_ToInt(int* pOut, const float* pPos)
{
    pOut[0] = (int)pPos[0];
    pOut[1] = (int)pPos[1];
    pOut[2] = (int)pPos[2];
}

// ---------------------------------------------------------------------------------------------
// CGObjMover

BOOL CGObjMover::SetOwner(CGObjMobile* pOwner)
{
    m_pOwner = pOwner;
    m_pMove = &pOwner->m_Move;
    return TRUE;
}

void CGObjMover::Refresh()
{
    SetSpeedMode(m_pMove->bySpeedMode);
}

void CGObjMover::CalcStep(float* pStep, float fElapsed)
{
    float fLength = m_pOwner->m_fSpeed * fElapsed;
    fLength = (float)fabs(fLength);
    if (fLength > 160.0f)
        fLength = 160.0f;
    pStep[0] = m_pOwner->m_vDir[0] * fLength;
    pStep[1] = 0.0f;
    pStep[2] = fLength * m_pOwner->m_vDir[2];
    if ((float)fabs(pStep[0]) < 0.01f)
        pStep[0] = 0.0f;
    if ((float)fabs(pStep[2]) < 0.01f)
        pStep[2] = 0.0f;
    if (m_bMoving != 1)
        BSAssertFail();
}

// ---------------------------------------------------------------------------------------------
// CGObjMoverByCmd

void CGObjMoverByCmd::Refresh()
{
    SetSpeedMode(m_pMove->bySpeedMode);
    m_pOwner->SetDirection(m_pMove->fAngle);
}

BOOL CGObjMoverByCmd::GetStep(float fElapsed, float* pStep)
{
    if (m_bMoving != 1)
        return FALSE;
    CalcStep(pStep, fElapsed);
    return TRUE;
}

BOOL CGObjMoverByCmd::Start(const GOBJ_MOVE_INFO* pInfo)
{
    GOBJ_MOVE_INFO* pMove = m_pMove;
    pMove->byType = pInfo->byType;
    if (pInfo->byType == GOBJ_MOVE_BY_CMD)
    {
        pMove->fAngle = pInfo->fAngle;
        pMove->byFlags = pInfo->byFlags;
    }
    else
    {
        pMove->wRegionID = pInfo->wRegionID;
        pMove->x = pInfo->x;
        pMove->y = pInfo->y;
        pMove->z = pInfo->z;
    }
    m_pOwner->SetDirection(m_pMove->fAngle);
    if (m_pMove->byFlags & 1)
        m_bMoving = 1;
    return TRUE;
}

void CGObjMoverByCmd::StopTurn(float fAngle)
{
    m_pOwner->SetDirection(fAngle);
    m_pMove->byFlags &= 0x0F;
}

void CGObjMoverByCmd::Stop(float fAngle)
{
    m_pMove->byFlags &= 0xF0;
    m_pOwner->SetDirection(fAngle);
    m_bMoving = 0;
}

float CGObjMoverByCmd::GetAngle()
{
    return m_pMove->fAngle;
}

BOOL CGObjMoverByCmd::IsTurning()
{
    return (m_pMove->byFlags & 0xF0) != 0;
}

void CGObjMoverByCmd::Turn(float fElapsed)
{
    if (!IsTurning())
        return;
    BYTE byFlags = m_pMove->byFlags;
    if (byFlags & 0x10)
    {
        m_pMove->fAngle = (float)(fElapsed * GOBJ_PI_F + m_pMove->fAngle);
        while (m_pMove->fAngle >= GOBJ_2PI_F)
            m_pMove->fAngle = (float)(m_pMove->fAngle - GOBJ_2PI_F);
    }
    else if (byFlags & 0x20)
    {
        m_pMove->fAngle = (float)(m_pMove->fAngle - fElapsed * GOBJ_PI_F);
        while (m_pMove->fAngle < 0.0f)
            m_pMove->fAngle = (float)(m_pMove->fAngle + GOBJ_2PI_F);
    }
    else
    {
        return;
    }
    m_pOwner->SetDirection(m_pMove->fAngle);
}

// ---------------------------------------------------------------------------------------------
// CGObjMoverByDest

void CGObjMoverByDest::Refresh()
{
    SetSpeedMode(m_pMove->bySpeedMode);
    Turn(0.0f);
}

BOOL CGObjMoverByDest::IsRegionNear(WORD wRegionID)
{
    WORD wOwnerRegionID;
    m_pOwner->GetRegionID(&wOwnerRegionID);
    return abs((int)(wRegionID & 0xFF) - (int)(wOwnerRegionID & 0xFF)) < 2
        && abs((int)(wRegionID >> 8) - (int)(wOwnerRegionID >> 8)) < 2;
}

BOOL CGObjMoverByDest::Start(const GOBJ_MOVE_INFO* pInfo)
{
    if (!IsRegionNear(pInfo->wRegionID))
        return FALSE;

    // The distance on X / Z from the current destination (the move of the owner) to the new.
    float fCurX = (float)m_pMove->x;
    float fCurZ = (float)m_pMove->z;
    float fNewX = (float)pInfo->x;
    float fNewZ = (float)pInfo->z;
    float fDX = fNewX - fCurX;
    float fDZ = fNewZ - fCurZ;
    float fSquare = fDZ * fDZ + fDX * fDX;
    float fDistance = (float)sqrt(fSquare);
    if (fDistance <= 5.0f && m_pOwner->IsMoving())
        return FALSE;

    GOBJ_MOVE_INFO* pMove = m_pMove;
    pMove->byType = pInfo->byType;
    if (pInfo->byType == GOBJ_MOVE_BY_CMD)
    {
        pMove->fAngle = pInfo->fAngle;
        pMove->byFlags = pInfo->byFlags;
    }
    else
    {
        pMove->wRegionID = pInfo->wRegionID;
        pMove->x = pInfo->x;
        pMove->y = pInfo->y;
        pMove->z = pInfo->z;
    }
    WORD wRegionID;
    m_wStartRegionID = *m_pOwner->GetRegionID(&wRegionID);
    const GOBJ_PLACE& place = GObj_Place(m_pOwner);
    m_vStart[0] = place.x;
    m_vStart[1] = place.y;
    m_vStart[2] = place.z;
    Turn(0.0f);
    m_bMoving = 1;
    return TRUE;
}

void CGObjMoverByDest::Stop(float fAngle)
{
    const GOBJ_PLACE& place = GObj_Place(m_pOwner);
    float vPos[3] = { place.x, place.y, place.z };
    m_pMove->x = (int)vPos[0];
    m_pMove->y = (int)vPos[1];
    m_pMove->z = (int)vPos[2];
    m_pOwner->SetDirection(fAngle);
    m_bMoving = 0;
}

BOOL CGObjMoverByDest::GetStep(float fElapsed, float* pStep)
{
    if (m_bMoving != 1)
        return FALSE;
    if (HasArrived() == 1)
    {
        m_pOwner->StopMove(m_pOwner->GetMoveAngle(), 0);
        return FALSE;
    }

    // BUG(GS-391): the bits of the step pointer are passed as the elapsed time of Turn.
    Turn(*(float*)&pStep);
    CalcStep(pStep, fElapsed);

    // The offset from the owner to the destination; a longer step is cut to it.
    WORD wDestRegionID = m_pMove->wRegionID;
    const GOBJ_PLACE& place = GObj_Place(m_pOwner);
    float vDest[3] = { (float)m_pMove->x, (float)m_pMove->y, (float)m_pMove->z };
    float vPos[3] = { place.x, place.y, place.z };
    WORD wRegionID;
    float vOffset[3];
    Region_GetOffsetXZ(vOffset, vPos, vDest, m_pOwner->GetRegionID(&wRegionID), &wDestRegionID);
    float fSquare = pStep[1] * pStep[1] + pStep[0] * pStep[0] + pStep[2] * pStep[2];
    float fStep = (float)sqrt(fSquare);
    fSquare = vOffset[0] * vOffset[0] + vOffset[1] * vOffset[1] + vOffset[2] * vOffset[2];
    float fDest = (float)sqrt(fSquare);
    if (fStep > fDest)
    {
        pStep[0] = vOffset[0];
        pStep[1] = vOffset[1];
        pStep[2] = vOffset[2];
    }
    return TRUE;
}

void CGObjMoverByDest::Turn(float fElapsed)
{
    float vDest[3];
    vDest[0] = (float)m_pMove->x;
    vDest[1] = 0.0f;
    vDest[2] = (float)m_pMove->z;
    float fAngle = m_pOwner->GetAngleTo(vDest, m_pMove->wRegionID);
    m_pOwner->SetDirection(fAngle);
}

BOOL CGObjMoverByDest::IsTurning()
{
    if (!m_bMoving)
        return FALSE;
    float fAngle = GetAngle();
    float vDest[3];
    vDest[0] = (float)m_pMove->x;
    vDest[1] = 0.0f;
    vDest[2] = (float)m_pMove->z;
    // BUG(GS-394): the difference is not wrapped; facings across +-pi count as off.
    float fDegree = (float)((fAngle - m_pOwner->GetAngleTo(vDest, m_pMove->wRegionID))
                            * 57.295780181884766);
    return (float)fabs(fDegree) > 5.0f;
}

// The direction is (cos, 0, sin) of the angle (CGObjMobile slot 230).
float CGObjMoverByDest::GetAngle()
{
    return (float)atan2((double)m_pOwner->m_vDir[2], (double)m_pOwner->m_vDir[0]);
}

BOOL CGObjMoverByDest::HasArrived()
{
    WORD wDestRegionID = m_pMove->wRegionID;
    const GOBJ_PLACE& place = GObj_Place(m_pOwner);
    WORD wRegionID;

    float vDest[3] = { (float)m_pMove->x, (float)m_pMove->y, (float)m_pMove->z };
    float vPos[3] = { place.x, place.y, place.z };
    float vOffset[3];
    Region_GetOffsetXZ(vOffset, vPos, vDest, m_pOwner->GetRegionID(&wRegionID), &wDestRegionID);
    float fSquare = vOffset[1] * vOffset[1] + vOffset[0] * vOffset[0] + vOffset[2] * vOffset[2];
    if ((float)sqrt(fSquare) <= 0.5f)
        return TRUE;

    // Past the destination: the ways to the destination and back to the start point apart.
    float vDestXZ[3] = { (float)m_pMove->x, 0.0f, (float)m_pMove->z };
    float vToDest[3];
    Region_GetOffsetXZ(vToDest, vPos, vDestXZ, m_pOwner->GetRegionID(&wRegionID),
                       &wDestRegionID);
    float vPos2[3] = { place.x, place.y, place.z };
    float vToStart[3];
    Region_GetOffsetXZ(vToStart, vPos2, m_vStart, m_pOwner->GetRegionID(&wRegionID),
                       &m_wStartRegionID);
    float fDot = vToStart[2] * vToDest[2] + vToStart[0] * vToDest[0];
    return fDot > 0.0f;
}
