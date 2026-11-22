#include "SR_GameServer/AsyncJobMgr.h"

#include <stdlib.h>

#include "SR_GameServer/GameServerExtern.h"

CChunkAllocatorST<AJStateChanger> g_AJStateChangerPool;

// ---------------------------------------------------------------------------------------------
// CAsyncJobMgr

CAsyncJobMgr::CAsyncJobMgr()
{
    m_dwLastTick = GetTickCount();
}

CAsyncJobMgr::~CAsyncJobMgr()
{
    Clear();
}

void CAsyncJobMgr::Clear()
{
    for (std::list<CAsyncJob*>::iterator it = m_listJob.begin(); it != m_listJob.end(); ++it)
        (*it)->ReturnToPool();
    m_listJob.clear();
    m_dwLastTick = 0;
}

void CAsyncJobMgr::Update()
{
    if (m_listJob.empty())
        return;
    DWORD dwNow = GetTickCount();
    DWORD dwElapsed = dwNow - m_dwLastTick;
    m_dwLastTick = dwNow;
    float fElapsed = (float)((double)dwElapsed / 1000.0);
    std::list<CAsyncJob*>::iterator it = m_listJob.begin();
    while (it != m_listJob.end())
    {
        CAsyncJob* pJob = *it;
        if (pJob->Update(fElapsed))
        {
            ++it;
        }
        else
        {
            pJob->ReturnToPool();
            it = m_listJob.erase(it);
        }
    }
}

void CAsyncJobMgr::AddJob(CAsyncJob* pJob)
{
    if (m_listJob.empty())
        m_dwLastTick = GetTickCount();
    m_listJob.push_back(pJob);
}

bool CAsyncJobMgr::RemoveJob(BYTE byType, int nValue, int nParam)
{
    for (std::list<CAsyncJob*>::iterator it = m_listJob.begin(); it != m_listJob.end(); ++it)
    {
        CAsyncJob* pJob = *it;
        if (!pJob->m_dwLocked && pJob->GetType() == byType && pJob->IsMatch(nValue, nParam) == 1)
        {
            pJob->ReturnToPool();
            m_listJob.erase(it);
            return true;
        }
    }
    return false;
}

CAsyncJob* CAsyncJobMgr::FindJob(BYTE byType)
{
    for (std::list<CAsyncJob*>::iterator it = m_listJob.begin(); it != m_listJob.end(); ++it)
    {
        if ((*it)->GetType() == byType)
            return *it;
    }
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// AJStateChanger

void AJPointRecord_Get2C(const AJ_POINT_RECORD* pRec, float* pPos, WORD* pwRegion, WORD* pwOut)
{
    *pwRegion = pRec->pwRegionID ? *pRec->pwRegionID : 0;
    pPos[0] = (float)pRec->anPos[0];
    pPos[1] = (float)pRec->anPos[1];
    pPos[2] = (float)pRec->anPos[2];
    *pwOut = pRec->w2C;
}

void AJPointRecord_Get48(const AJ_POINT_RECORD* pRec, float* pPos, WORD* pwRegion, WORD* pwOut)
{
    *pwRegion = pRec->pwRegionID ? *pRec->pwRegionID : 0;
    pPos[0] = (float)pRec->anPos[0];
    pPos[1] = (float)pRec->anPos[1];
    pPos[2] = (float)pRec->anPos[2];
    *pwOut = pRec->w48;
}

AJStateChanger* AJStateChanger_New(CGObjChar* pOwner)
{
    AJStateChanger* pJob = g_AJStateChangerPool.Alloc();
    pJob->Init(pOwner);
    return pJob;
}

void AJStateChanger::Init(CGObjChar* pOwner)
{
    m_pOwner = pOwner;
    m_fTimer = 0.0f;
    m_byType = 0xFF;
    m_nTarget = 0;
    m_pTarget = NULL;
}

void AJStateChanger::Clear()
{
    if (m_nTarget == AJ_TARGET_POINT && m_pTarget)
    {
        free(m_pTarget);
        m_pTarget = NULL;
    }
}

void AJStateChanger::ReturnToPool()
{
    Clear();
    g_AJStateChangerPool.Free(this);
}

BOOL AJStateChanger::IsMatch(int nType, int nValue)
{
    return m_byType == nType && (!nValue || m_byValue == nValue);
}

int AJStateChanger::Update(float fElapsed)
{
    m_fTimer -= fElapsed;
    if (m_fTimer > 0.0f)
        return 1;
    // The owner's game world and region (kept for AJ_STATE_TELEPORT).
    DWORD dwWorldRegion;
    GObjChar_GetPosition(m_pOwner, (GOBJ_POSITION*)&dwWorldRegion);
    switch (m_byType)
    {
    case AJ_STATE_SLOT124:
        GObjChar_SetLifeState(m_pOwner, m_byValue, 0xFF, 0.0f);
        return 0;
    case AJ_STATE_SLOT343:
        GObjChar_SetMotionState(m_pOwner, m_byValue, 0xFF, 0.0f);
        return 0;
    case AJ_STATE_PC_BYTE6:
        if (GObjChar_IsPC(m_pOwner) != 1)
            BSAssertFail();
        GObjChar_GetStateBlock(m_pOwner)[6] = m_byValue;
        return 0;
    case AJ_STATE_PC_BYTE7:
        if (GObjChar_IsPC(m_pOwner) != 1)
            BSAssertFail();
        GObjChar_GetStateBlock(m_pOwner)[7] = m_byValue;
        return 0;
    case AJ_STATE_SLOT198:
        if (GObjChar_GetBodyMode(m_pOwner) == 4)
            return 0;
        GObjChar_SetBodyMode(m_pOwner, m_byValue, 0xFF, 0.0f, 0);
        return 0;
    case AJ_STATE_SLOT342:
        GObjChar_SetAsyncQueryPending(m_pOwner, m_byValue);
        return 0;
    case AJ_STATE_PC_CLEAR_FLAGS:
        if (GObjChar_IsPC(m_pOwner) == 1)
        {
            // The byte is cleared and stored as a DWORD (the three bytes after it become 0).
            BYTE* pState = GObjChar_GetStateBlock(m_pOwner);
            *(DWORD*)(pState + 8) = (DWORD)pState[8] & ~(DWORD)m_byValue;
            return 0;
        }
        break;
    case AJ_STATE_PC_4E0B20:
        if (m_pOwner && GObjChar_IsPC(m_pOwner) == 1)
        {
            GObjChar_4E0B20(m_pOwner, m_byValue);
            return 0;
        }
        break;
    case AJ_STATE_TELEPORT:
    {
        if (!GObjChar_IsPC(m_pOwner))
            break;
        CGObjChar* pOwner = m_pOwner;
        if (GObjChar_GetStateBlock(pOwner)[4] == 1)
        {
            // A dead player waits.
            m_fTimer = 1.0f;
            return 1;
        }
        WORD wRegion = 0;
        WORD wWorld = 0;
        float afPos[3];
        switch (m_nTarget)
        {
        case AJ_TARGET_TOWN:
            GObjChar_ReturnToTown(pOwner, 0);
            // BUG(GS-005): 1 keeps the job; the town return runs again on every later pass.
            return 1;
        case AJ_TARGET_RECORD_48:
            if (!m_pTarget)
                return 0;
            AJPointRecord_Get48((const AJ_POINT_RECORD*)m_pTarget, afPos, &wRegion, &wWorld);
            dwWorldRegion = MAKELONG(wWorld, 1);
            break;
        case AJ_TARGET_RETURN_A:
            if (!GObjChar_GetReturnPointA(pOwner, &wRegion, afPos, &wWorld))
                return 0;
            dwWorldRegion = MAKELONG(wWorld, 1);
            break;
        case AJ_TARGET_RETURN_B:
            if (!GObjChar_GetReturnPointB(pOwner, &wRegion, afPos, &wWorld))
                return 0;
            dwWorldRegion = MAKELONG(wWorld, 1);
            break;
        case AJ_TARGET_HOME:
        {
            wRegion = GObjChar_GetHomeRegion(pOwner);
            const float* pHome = GObjChar_GetHomePos(pOwner);
            afPos[0] = pHome[0];
            afPos[1] = pHome[1];
            afPos[2] = pHome[2];
            break;
        }
        case AJ_TARGET_POINT:
        {
            const AJ_TELEPORT_POINT* pPoint = (const AJ_TELEPORT_POINT*)m_pTarget;
            wRegion = pPoint->wRegionID;
            afPos[0] = pPoint->afPos[0];
            afPos[1] = pPoint->afPos[1];
            afPos[2] = pPoint->afPos[2];
            dwWorldRegion = pPoint->dwWorldRegion;
            break;
        }
        case AJ_TARGET_SLOT183:
            break;
        case AJ_TARGET_RECORD_2C:
            if (!m_pTarget)
                return 0;
            AJPointRecord_Get2C((const AJ_POINT_RECORD*)m_pTarget, afPos, &wRegion, &wWorld);
            dwWorldRegion = MAKELONG(wWorld, 1);
            break;
        default:
            BSAssertFail();
            break;
        }
        if (m_nTarget == AJ_TARGET_SLOT183)
            GObjChar_LeaveWorldReq(pOwner);
        else if (wRegion)
            GObjChar_MoveTo(pOwner, &dwWorldRegion, wRegion, afPos[0], afPos[1], afPos[2], 2);
        GObjChar_4E0B50(pOwner, 0, 0, 0xFF, 0.0f, 0);
        return 0;
    }
    case AJ_STATE_PC_4E0C10:
        if (!m_pOwner || GObjChar_IsPC(m_pOwner) != 1)
            return 0;
        GObjChar_4E0C10(m_pOwner, m_byValue);
        return 0;
    case AJ_STATE_4E0C60:
    {
        CGObjChar* pOwner = m_pOwner;
        GObjChar_4F0C90(pOwner);
        if (m_byValue)
            BSAssertFail();
        GObjChar_4E0C60(pOwner, m_byValue);
        return 0;
    }
    default:
        break;
    }
    // Kinds 7, 8, 9, 13 and the failed checks above.
    BSAssertFail();
    return 0;
}
