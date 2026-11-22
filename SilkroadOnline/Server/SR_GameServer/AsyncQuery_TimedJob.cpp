#include "SR_GameServer/AsyncQuery_TimedJob.h"

#include "BSLib/DB/Database.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/AsyncQuery_CharDataLoader.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"

AQ_JOB_POOL(AQ_TimedJob);
AQ_JOB_POOL_EX(AQ_TimedJobForPet, AQ_TimedJob);

// ---------------------------------------------------------------------------------------------
// AQ_TimedJob

AQ_TimedJob::AQ_TimedJob()
{
    m_nType = AQ_TYPE_TIMED_JOB;
    m_dwJID = 0;
    m_nResult = 0;
    m_pTimedJob = NULL;
}

void AQ_TimedJob::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dwJID = 0;
    m_nResult = 0;
    m_pTimedJob = NULL;
    m_strQuery.clear();
}

BOOL AQ_TimedJob::Init(CGObj* pObj, CTimedJob* pTimedJob)
{
    if (!GObj_IsPC(pObj))
    {
        BSAssertFail();
        return FALSE;
    }
    if (!GObjPC_GetCharID64((CGObjPC*)pObj) || !pTimedJob || !TimedJob_GetRecord(pTimedJob) ||
        TimedJob_GetRecordID(pTimedJob))
    {
        BSAssertFail();
        return FALSE;
    }
    InitOwner();
    if (!TimedJob_BuildQuery(pTimedJob, &m_strQuery))
        return FALSE;
    m_dwJID = GObjPC_GetJID((CGObjPC*)pObj);
    m_pTimedJob = pTimedJob;
    m_dwReleaseIfNoPC = 0;
    return TRUE;
}

bool AQ_TimedJob::Execute()
{
    if (!m_dwJID || !m_strQuery.size())
        return false;
    InterlockedIncrement(&g_lQueryCount);
    m_nResult = 0;
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0,
                                                       m_strQuery.c_str(), 3, &m_nResult);
    if ((nResult & ~1) == 0)
        return *(int*)&m_nResult > 0;
    LogPrintf(0x2000000, "DB Query Error(%d): %s", nResult, m_strQuery.c_str());
    return false;
}

bool AQ_TimedJob::OnComplete()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, TRUE);
    else if (m_dwReleaseIfNoPC == 1)
        TimedJob_ReturnToPool(m_pTimedJob);
    return true;
}

bool AQ_TimedJob::OnFail()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, FALSE);
    else if (m_dwReleaseIfNoPC == 1)
        TimedJob_ReturnToPool(m_pTimedJob);
    return true;
}

void AQ_TimedJob::OnPost()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 1);
}

void AQ_TimedJob::OnUnpost()
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_SetAsyncQueryPending((CGObjChar*)pPC, 0);
}

// ---------------------------------------------------------------------------------------------
// AQ_TimedJobForPet

AQ_TimedJobForPet::AQ_TimedJobForPet()
{
    m_dwCOSID = 0;
}

void AQ_TimedJobForPet::ReleaseId()
{
    AQ_TimedJob::ReleaseId();
    m_dwCOSID = 0;
    m_by64 = 0;
}

BOOL AQ_TimedJobForPet::Init(CGObj* pObj, CTimedJob* pTimedJob)
{
    if (!GObj_IsCOS(pObj))
    {
        BSAssertFail();
        return FALSE;
    }
    // m_dwReleaseIfNoPC is left as it is: only AQ_TimedJob's answer reads it.
    if (GObjPC_GetCharID64((CGObjPC*)pObj) && pTimedJob && TimedJob_GetRecord(pTimedJob) &&
        !TimedJob_GetRecordID(pTimedJob))
    {
        m_dwCOSID = GObjCOS_GetRecord(pObj)->ID;
        InitOwner();
        if (TimedJob_BuildQuery(pTimedJob, &m_strQuery) && m_strQuery.size())
        {
            m_dwJID = GObjPC_GetJID((CGObjPC*)pObj);
            m_pTimedJob = pTimedJob;
            return TRUE;
        }
    }
    BSAssertFail();
    return FALSE;
}

bool AQ_TimedJobForPet::Answer(BOOL bSucceeded)
{
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
    {
        CGObjPC* pCOS = GObjPC_FindCOS(pPC, m_dwCOSID);
        if (!pCOS)
            return false;
        GObjPC_OnCharDataLoaded(pCOS, this, bSucceeded);
    }
    return true;
}

bool AQ_TimedJobForPet::OnComplete()
{
    return Answer(TRUE);
}

bool AQ_TimedJobForPet::OnFail()
{
    return Answer(FALSE);
}
