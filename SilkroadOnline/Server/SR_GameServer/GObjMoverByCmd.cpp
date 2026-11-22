#include "SR_GameServer/GObjMoverByCmd.h"

#include <math.h>
#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"

// ---------------------------------------------------------------------------------------------
// CGObjMobile: construction, reset

// Record 0xADEBA4: name 0xAE8278, size 0x178, no factory, base CGObj (0xADEBB8).
BS_IMPLEMENT_RUNTIME_CLASS(CGObjMobile, NULL, NULL, &CGObj::classCGObj)

CGObjMobile::CGObjMobile()
{
    m_Move.z = 0;
    m_Move.y = 0;
    m_Move.x = 0;
    m_apMover[0] = NULL;
    m_apMover[1] = NULL;
    for (int i = 0; i < 2; ++i)
    {
        switch (i)
        {
        case 0:
            m_apMover[0] = new CGObjMoverByCmd;
            break;
        case 1:
            m_apMover[1] = new CGObjMoverByDest;
            break;
        default:
            BSAssertFail();
            break;
        }
        m_apMover[i]->SetOwner(this);
    }
}

CGObjMobile::~CGObjMobile()
{
    for (int i = 0; i < 2; ++i)
    {
        if (m_apMover[i])
        {
            delete m_apMover[i];
            m_apMover[i] = NULL;
        }
    }
}

void CGObjMobile::Reset()
{
    CGObj::Reset();
    m_Move.fAngle = 0.0f;
    m_fWalkSpeed = 0.0f;
    m_Move.byType = GOBJ_MOVE_BY_CMD;
    m_fRunSpeed = 0.0f;
    m_Move.bySpeedMode = 1;
    m_fSpeed = 0.0f;
    m_Move.byFlags = 0;
}

// ---------------------------------------------------------------------------------------------
// CGObjMobile: the CGObj slots

// The original returns what slot 300 leaves in eax for state 2 (see the build notes); the
// rewrite returns the state of CGObj::SetLifeState in both cases.
BYTE CGObjMobile::SetLifeState(BYTE byState, BYTE byArg2, float fTime)
{
    BYTE byResult = CGObj::SetLifeState(byState, byArg2, fTime);
    if (byState == 2)
        StopMove(GetMoveAngle(), 0);
    return byResult;
}

void CGObjMobile::Update(float fElapsed)
{
    CGObj::Update(fElapsed);
    if (m_Move.byType != GOBJ_MOVE_NONE)
    {
        float vStep[3];
        if (m_apMover[m_Move.byType]->GetStep(fElapsed, vStep) == 1)
            MoveBy(vStep);
    }
}

BOOL CGObjMobile::Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                             DWORD dwArg4, DWORD dwArg5)
{
    return CGObj::Initialize(dwWorldLayer, dwGameID, pRecord, dwArg4, dwArg5) != 0;
}

void CGObjMobile::Release()
{
    CGObj::Release();
}

void CGObjMobile::PostInitialize()
{
    const RefObjCommon* pRef = m_pRecord->m_pRefObj;
    m_fWalkSpeed = (float)(pRef ? pRef->Speed1 : 0);
    pRef = m_pRecord->m_pRefObj;
    m_fRunSpeed = (float)(pRef ? pRef->Speed2 : 0);
    float fRandom = (float)((double)rand() / 32767.0);
    SetDirection((float)(fRandom * 6.283185482025146 + 0.0));
    SetSpeedMode(1);
}

void CGObjMobile::SetDirection(float fAngle)
{
    float fCos = (float)cos(fAngle);
    float fSin = (float)sin(fAngle);
    m_vDir[0] = fCos;
    m_vDir[1] = 0.0f;
    m_vDir[2] = fSin;
    if (m_Move.byType == GOBJ_MOVE_BY_CMD)
        m_Move.fAngle = fAngle;
}

int CGObjMobile::MoveToPlace(GOBJ_PLACE place, BYTE byReason)
{
    int nResult = CGObj::MoveToPlace(place, byReason);
    if (nResult != 2 && IsMoving() == 1)
        StopMove(GetMoveAngle(), 1);
    return nResult;
}

BYTE CGObjMobile::ReadMoveState(CMsg* pMsg)
{
    BYTE byValue = pMsg->ReadForwardOnly<BYTE>();
    if (byValue == 3)
    {
        MoveInfo_Read(&m_Move, pMsg, TRUE);
        // BUG(GS-392): only 0xFF is asserted; a type from 2 to 254 indexes past the movers.
        if (m_Move.byType == GOBJ_MOVE_NONE)
            BSAssertFail();
        if (!m_apMover[m_Move.byType])
            BSAssertFail();
        m_apMover[m_Move.byType]->Refresh();
    }
    return byValue;
}

void CGObjMobile::WriteMoveState(CMsg* pMsg, BYTE byValue)
{
    if (byValue == 2 || byValue == 3)
        m_WorldContext.m_Context40.Write(pMsg);
    pMsg->Write<BYTE>(byValue);
    if (byValue == 3)
        MoveInfo_Write(&m_Move, pMsg, TRUE);
}

void CGObjMobile::WriteStateToStream(CByteStream* pStream, int nMode)
{
    CGObj::WriteStateToStream(pStream, nMode);
    MoveInfo_WriteToStream(pStream, &m_Move);
}

// ---------------------------------------------------------------------------------------------
// CGObjMobile: the move slots

void CGObjMobile::StopMove(float fAngle, int nArg2)
{
    if (m_Move.byType >= 2)
        BSAssertFail();
    m_apMover[GOBJ_MOVE_BY_DEST]->Stop(fAngle);
    m_apMover[GOBJ_MOVE_BY_CMD]->Stop(fAngle);
}

BOOL CGObjMobile::StartMove(const GOBJ_MOVE_INFO* pInfo)
{
    // BUG(GS-393): the type of the current move is asserted, the mover of pInfo's type is used.
    if (m_Move.byType >= 2)
        BSAssertFail();
    if (GetLifeState() != 1)
        return 0;
    return m_apMover[pInfo->byType]->Start(pInfo);
}

void CGObjMobile::StopTurn(float fAngle)
{
    if (m_Move.byType >= 2)
        BSAssertFail();
    if (!m_apMover[m_Move.byType])
        BSAssertFail();
    m_apMover[m_Move.byType]->StopTurn(fAngle);
}

void CGObjMobile::SetSpeedMode(BYTE byMode)
{
    if (m_Move.byType >= 2)
        BSAssertFail();
    if (!m_apMover[m_Move.byType])
        BSAssertFail();
    m_apMover[m_Move.byType]->SetSpeedMode(byMode);
    SetCurrentSpeed(byMode);
}

BOOL CGObjMobile::IsMoving()
{
    if (m_Move.byType >= 2)
        BSAssertFail();
    if (!m_apMover[m_Move.byType])
        BSAssertFail();
    return m_apMover[m_Move.byType]->m_bMoving;
}

// The place is built on the stack field by field; its WORD +0x0A is not set.
int CGObjMobile::MoveBy(const float* pStep)
{
    const GOBJ_PLACE& cur = GObj_Place(this);
    GOBJ_PLACE place;
    place.dw00 = cur.dw00;
    place.dw04 = cur.dw04;
    place.wRegionID = cur.wRegionID;
    place.x = pStep[0] + cur.x;
    place.y = cur.y + pStep[1];
    place.z = cur.z + pStep[2];
    return MoveToPlace(place, 0);
}

float CGObjMobile::GetMoveAngle()
{
    if (m_Move.byType >= 2)
        BSAssertFail();
    if (!m_apMover[m_Move.byType])
        BSAssertFail();
    return m_apMover[m_Move.byType]->GetAngle();
}

void CGObjMobile::SetCurrentSpeed(BYTE byMode)
{
    if (byMode == 0)
        m_fSpeed = m_fWalkSpeed;
    else if (byMode == 1)
        m_fSpeed = m_fRunSpeed;
    else
        BSAssertFail();
}

// sub_48B840 called for a player before the world entry (GameWorldExtern.h).
float GObjPC_PrepareWorldEntry(CGObjPC* pPC)
{
    return ((CGObjMobile*)GObj_Cast(pPC))->GetMoveAngle();
}

// ---------------------------------------------------------------------------------------------
// The move in messages and streams

namespace
{

// The radians become degrees as a float, then 0 .. 360 degrees 0 .. 65535 (truncated).
WORD MoveInfo_PackAngle(float fAngle)
{
    float fDegree = (float)(fAngle * 57.295780181884766);
    return (WORD)(int)(fDegree / 360.0 * 65535.0);
}

} // namespace

void MoveInfo_Write(const GOBJ_MOVE_INFO* pInfo, CMsg* pMsg, BOOL bSpeedMode)
{
    pMsg->Write<BYTE>(pInfo->byType);
    if (bSpeedMode)
        pMsg->Write<BYTE>(pInfo->bySpeedMode);
    if (pInfo->byType == GOBJ_MOVE_NONE)
        BSAssertFail();
    if (pInfo->byType == GOBJ_MOVE_BY_CMD)
    {
        WORD wAngle = MoveInfo_PackAngle(pInfo->fAngle);
        pMsg->Write<BYTE>(pInfo->byFlags);
        pMsg->Write<WORD>(wAngle);
        return;
    }
    pMsg->Write<WORD>(pInfo->wRegionID);
    if (pInfo->wRegionID & 0x8000)
    {
        pMsg->Write<int>(pInfo->x);
        pMsg->Write<int>(pInfo->y);
        pMsg->Write<int>(pInfo->z);
    }
    else
    {
        pMsg->Write<WORD>((WORD)pInfo->x);
        pMsg->Write<WORD>((WORD)pInfo->y);
        pMsg->Write<WORD>((WORD)pInfo->z);
    }
}

void MoveInfo_Read(GOBJ_MOVE_INFO* pInfo, CMsg* pMsg, BOOL bSpeedMode)
{
    *pMsg >> pInfo->byType;
    if (bSpeedMode)
        *pMsg >> pInfo->bySpeedMode;
    if (pInfo->byType == GOBJ_MOVE_NONE)
        BSAssertFail();
    if (pInfo->byType == GOBJ_MOVE_BY_CMD)
    {
        *pMsg >> pInfo->byFlags;
        WORD wAngle;
        *pMsg >> wAngle;
        pInfo->fAngle = (float)((double)wAngle / 65535.0 * 360.0 * 0.01745329238474369);
        return;
    }
    *pMsg >> pInfo->wRegionID;
    if (pInfo->wRegionID & 0x8000)
    {
        *pMsg >> pInfo->x;
        *pMsg >> pInfo->y;
        *pMsg >> pInfo->z;
    }
    else
    {
        pInfo->z = 0;
        pInfo->y = 0;
        pInfo->x = 0;
        WORD wX, wY, wZ;
        *pMsg >> wX;
        *pMsg >> wY;
        *pMsg >> wZ;
        pInfo->x = (short)wX;
        pInfo->y = (short)wY;
        pInfo->z = (short)wZ;
    }
}

void MoveInfo_WriteToStream(CByteStream* pStream, const GOBJ_MOVE_INFO* pInfo)
{
    pStream->Write<BYTE>(pInfo->byType);
    pStream->Write<BYTE>(pInfo->bySpeedMode);
    if (pInfo->byType == GOBJ_MOVE_NONE)
        BSAssertFail();
    if (pInfo->byType == GOBJ_MOVE_BY_CMD)
    {
        WORD wAngle = MoveInfo_PackAngle(pInfo->fAngle);
        pStream->Write<BYTE>(pInfo->byFlags).Write<WORD>(wAngle);
        return;
    }
    pStream->Write<WORD>(pInfo->wRegionID);
    if (pInfo->wRegionID & 0x8000)
        pStream->Write<DWORD>(pInfo->x).Write<DWORD>(pInfo->y).Write<DWORD>(pInfo->z);
    else
        pStream->Write<WORD>((WORD)pInfo->x).Write<WORD>((WORD)pInfo->y)
                .Write<WORD>((WORD)pInfo->z);
}
