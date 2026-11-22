#include "SR_GameServer/TJ_PenaltyKeeper.h"
#include "SR_GameServer/TJ_PremiumKeeper.h"
#include "SR_GameServer/TJ_CharParamKeeper.h"

#include <algorithm>

#include <string.h>
#include <time.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AsyncQuery.h"          // AQ_BrutalQuery
#include "SR_GameServer/AsyncQuery_TimedJob.h"          // TimedJob_GetRecordID
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"     // CGObjPC::Disconnect
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GSkillObject.h"        // Buff_End, SkillParamBlock_New
#include "SR_GameServer/SkillData.h"
#include "SR_GameServer/skill/SkillGlobal.h"         // EngageSkill, SKILLPTR_*

// sub_655970: the set, then the 17 vectors; the owner stays uninitialised.
CTimedJobManager::CTimedJobManager()
{
}

// sub_655A50: the vectors, then the set (members only).
CTimedJobManager::~CTimedJobManager()
{
}

// sub_655AC0: each job's slot 10 runs before the set iterator moves on.
void CTimedJobManager::Clear()
{
    m_pOwner = NULL;
    for (int i = 0; i < TIMED_JOB_KIND_COUNT; ++i)
        m_avecJobsByKind[i].clear();
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
        (*it)->ReturnToPool();
    m_setJobs.clear();
}

// sub_655F10: the record's slots 26 (category) then 27 (job ID) are read before slot 1.
BOOL CTimedJobManager::Init(CGObjChar* pOwner, CDBRecordList* pList)
{
    m_pOwner = pOwner;
    CDBRecordList::iterator it = pList->begin();
    while (it != pList->end())
    {
        ITimedJobCommonData* pRecord = static_cast<ITimedJobCommonData*>(*it);
        BYTE byCategory = pRecord->GetCategory();
        CTimedJob* pJob = CreateJob(byCategory, pRecord->GetJobID());
        if (!pJob)
        {
            // BUG(GS-1410): the record stays the current one: the loop asserts and logs it
            // again forever (the server thread hangs on a record of an unknown category).
            BSAssertFail();
            LogPrintf(0x2000001,
                      "\xbf\xc0\xc0\xd7 \xbe\xcb \xbc\xf6 \xbe\xf8\xb4\xc2 TimedJob \xc0\xcc "
                      "\xc0\xd6\xb4\xd9!!! [Job Category: %d]",
                      byCategory);
            continue;
        }
        if (!pJob->Initialize(this, pOwner, pRecord, 0))
        {
            BSAssertFail();
            pJob->ReturnToPool();
            return FALSE;
        }
        m_setJobs.insert(pJob);
        it = pList->erase(it);
    }
    return TRUE;
}

// sub_656060: the set iterator is incremented after the slot call (a job that leaves the set in
// slot 12 invalidates it, as in the binary).
std::set<CTimedJob*>* CTimedJobManager::Start()
{
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
        (*it)->Start();
    return &m_setJobs;
}

// sub_6560C0: the iterator moves on before slot 8 runs; an ended job is removed from the set
// at its old position.
std::set<CTimedJob*>* CTimedJobManager::Update(float fElapsed)
{
    std::set<CTimedJob*>::iterator it = m_setJobs.begin();
    while (it != m_setJobs.end())
    {
        std::set<CTimedJob*>::iterator itCur = it++;
        CTimedJob* pJob = *itCur;
        if (!pJob->Update(fElapsed))
        {
            DeleteJobRecord(pJob);
            m_setJobs.erase(itCur);
            pJob->ReturnToPool();
        }
    }
    return &m_setJobs;
}

// sub_656170: only the first such job.
void CTimedJobManager::RemoveTradeJob()
{
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
    {
        CTimedJob* pJob = *it;
        ITimedJobCommonData* pRecord = (ITimedJobCommonData*)pJob->m_pRecord;
        if (pRecord->GetCategory() == 7 && !pRecord->GetJobID())
        {
            DeleteJobRecord(pJob);
            m_setJobs.erase(it);
            pJob->ReturnToPool();
            return;
        }
    }
}

// sub_656220: one local string serves every job.
void CTimedJobManager::CollectUpdateQueries(TimedJobQueryList* pQueries)
{
    std::string strQuery;
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
    {
        (*it)->BuildSaveQuery(&strQuery);
        if (strQuery.length())
            pQueries->push_back(strQuery);
    }
}

// sub_656500: the vector of kind 7 (+0x84), bound-checked by index like the binary.
void CTimedJobManagerForPC::OnPKStateChanged(int nState)
{
    std::vector<CTimedJob*>& vecJobs = m_avecJobsByKind[7];
    for (size_t i = 0; i < vecJobs.size(); ++i)
        vecJobs[i]->OnOwnerStateChanged(7, nState);
}

// sub_655DA0
BOOL CTimedJobManager::AddGuildLeaveJob(DWORD dwCharID)
{
    CTimedJob* pJob = CreateJob(2, 1);
    if (!pJob)
        return FALSE;
    ITimedJobCommonData* pRecord = static_cast<ITimedJobCommonData*>(CreateRecord());
    if (!pRecord)
        return FALSE;
    pRecord->SetCharID(dwCharID);
    pRecord->SetCategory(2);
    pRecord->SetJobID(1);
    pRecord->SetTimeToKeep(259200);
    pRecord->SetData1(1);
    pRecord->SetData2(0);
    pRecord->SetData3(0);
    pRecord->SetData4(0);
    pRecord->SetData5(0);
    pRecord->SetData6(0);
    pRecord->SetData7(0);
    pRecord->SetData8(0);
    pRecord->SetSerial64(0);
    pRecord->ClearAllDirty();
    if (!pJob->Initialize(this, m_pOwner, pRecord, 1))
    {
        if (!pJob->m_pRecord)
        {
            pRecord->GetOwner()->FreeRecord(pRecord);
            pJob->ReturnToPool();
            return FALSE;
        }
        pJob->ReturnToPool();
        return FALSE;
    }
    AQ_TimedJob* pInsert = CreateInsertJob();
    if (!pInsert->Init((CGObj*)m_pOwner, pJob))
    {
        pInsert->ReturnToPool();
        pJob->ReturnToPool();
        return FALSE;
    }
    pInsert->m_dwReleaseIfNoPC = 1;
    if (!PostInsertJob(pInsert, 1))
    {
        pInsert->ReturnToPool();
        pJob->ReturnToPool();
        return FALSE;
    }
    pInsert->OnUnpost();
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// Chunk 43

// sub_656750
CTimedJobManagerForPC::~CTimedJobManagerForPC()
{
}

// sub_6563F0
void CTimedJobManager::RegisterPKStateJob(CTimedJob* pJob)
{
    std::vector<CTimedJob*>& vecJobs = m_avecJobsByKind[7];
    std::vector<CTimedJob*>::iterator it = std::find(vecJobs.begin(), vecJobs.end(), pJob);
    if (it != vecJobs.end())
    {
        LogPrintf(0x1000000, "already registered timed job state handler !!!");
        return;
    }
    vecJobs.push_back(pJob);
}

// sub_656570
int CTimedJobManager::HasJobOfCategory(BYTE byCategory)
{
    for (std::set<CTimedJob*>::iterator it = m_setJobs.begin(); it != m_setJobs.end(); ++it)
    {
        ITimedJobCommonData* pRecord = (ITimedJobCommonData*)(*it)->m_pRecord;
        if (pRecord && pRecord->GetCategory() == byCategory)
            return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Chunk 45

// sub_655BE0. Slot 12 (Start) is tested in the binary; every job class of the rewrite returns
// 1 from it (void here), so the failure branch after it is left out.
int CTimedJobManager::AddJob(int nCategory, int nJobID, int nTimeToKeep, int nData1, int nData2,
                             int nData3, int nData4, int nData5, __int64 nSerial64, int nJID)
{
    CTimedJob* pJob = CreateJob((BYTE)nCategory, nJobID);
    if (!pJob)
        return 0;
    ITimedJobCommonData* pRecord = static_cast<ITimedJobCommonData*>(CreateRecord());
    if (!pRecord)
        return 0;
    pRecord->SetCharID((int)GObj_Cast(m_pOwner)->GetID64());
    pRecord->SetCategory((BYTE)nCategory);
    pRecord->SetJobID(nJobID);
    pRecord->SetTimeToKeep(nTimeToKeep);
    pRecord->SetData1(nData1);
    pRecord->SetData2(nData2);
    pRecord->SetData3(nData3);
    pRecord->SetData4(nData4);
    pRecord->SetData5(nData5);
    pRecord->SetData6(0);
    pRecord->SetData7(0);
    pRecord->SetData8(0);
    pRecord->SetSerial64(nSerial64);
    pRecord->SetJID(nJID);
    pRecord->ClearAllDirty();
    if (!pJob->Initialize(this, m_pOwner, pRecord, 1))
    {
        if (!pJob->m_pRecord)
        {
            pRecord->GetOwner()->FreeRecord(pRecord);
            pJob->ReturnToPool();
            return 0;
        }
        pJob->ReturnToPool();
        return 0;
    }
    pJob->Start();
    AQ_TimedJob* pInsert = CreateInsertJob();
    if (!pInsert->Init((CGObj*)m_pOwner, pJob) || !PostInsertJob(pInsert, 1))
    {
        pInsert->ReturnToPool();
        pJob->ReturnToPool();
        return 0;
    }
    m_setJobs.insert(pJob);     // sub_656BF0
    return 1;
}
