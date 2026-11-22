#include "SR_GameServer/TimedJob.h"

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
#include "SR_GameServer/GameWorldExtern.h"     // GObjPC_Disconnect
#include "SR_GameServer/GCharSkillBlock.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GSkillObject.h"        // Buff_End, SkillParamBlock_New
#include "SR_GameServer/skill/SkillAction.h"         // SkillAction_Params / _Targets
#include "SR_GameServer/SkillData.h"
#include "SR_GameServer/SkillEngage.h"
#include "SR_GameServer/skill/SkillGlobal.h"         // EngageSkill, SKILLPTR_*

namespace
{

// The answer 0x3206 of sub_653560: {category, 2, result WORD, job ID}.
const WORD MSG_SERVICE_ENTRY_ACK = 0x3206;

void SendServiceEntryAck(CTimedJobManager* pPeer, CMsg* pMsg, BYTE byCategory, WORD wResult,
                         int nJobID)
{
    BYTE byTwo = 2;
    pMsg->WriteBytes(&byCategory, 1);
    pMsg->WriteBytes(&byTwo, 1);
    pMsg->WriteBytes(&wResult, 2);
    pMsg->WriteBytes(&nJobID, 4);
    pPeer->SendMsg(pMsg);
}

} // namespace

// sub_650930: the float first, then the vftable and the other fields.
CTimedJob::CTimedJob()
{
    m_f0C = 0.0f;
    m_pOwner = NULL;
    m_pRecord = NULL;
    m_pPeer = NULL;
}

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

// sub_653560: the record's slots 27 (job ID) then 26 (category) are read before the writes.
int CTJ_PremiumKeeper::OnServiceEntryReq(BYTE byValue)
{
    ITimedJobCommonData* pRecord = (ITimedJobCommonData*)m_pRecord;
    BYTE byCurrent = (BYTE)pRecord->GetData4();
    if (pRecord->GetData2() == 0)
    {
        m_f1C = 0.0f;
        m_dw20 = 0;
        CMsg* pMsg = m_pPeer->AllocMsg(MSG_SERVICE_ENTRY_ACK);
        if (!pMsg)
            return 0;
        int nJobID = pRecord->GetJobID();
        BYTE byCategory = pRecord->GetCategory();
        SendServiceEntryAck(m_pPeer, pMsg, byCategory, 0, nJobID);
        return 0;
    }

    if (byValue > 1 || byValue == byCurrent)
    {
        GObjPC_Disconnect((CGObjPC*)m_pOwner, 4);
        return 0;
    }

    WORD wResult;
    if (((CGObjPC*)m_pOwner)->GetTeleportState() == 1)
        wResult = 0x18FC;
    else if (byValue == 0 && Slot15())
        wResult = 0x18FB;
    else
    {
        m_dw20 = 1;
        return 1;
    }

    m_dw20 = 0;
    CMsg* pMsg = m_pPeer->AllocMsg(MSG_SERVICE_ENTRY_ACK);
    if (!pMsg)
        return 0;
    int nJobID = pRecord->GetJobID();
    BYTE byCategory = pRecord->GetCategory();
    SendServiceEntryAck(m_pPeer, pMsg, byCategory, wResult, nJobID);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// CTJ_SkillKeeper (chunk 8)

namespace
{

inline ITimedJobCommonData* RecordOf(CTimedJob* pJob)
{
    return (ITimedJobCommonData*)pJob->m_pRecord;
}

// sub_404CA0 (asserts) + sub_46C1F0 on the skill map +0x888 of the reference data: NULL for an
// unknown ID.
const CSkillData* FindRefSkill(DWORD dwSkillID)
{
    const CReferenceData::RefSkillMap& skills =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
    CReferenceData::RefSkillMap::const_iterator it = skills.find(dwSkillID);
    return it == skills.end() ? NULL : reinterpret_cast<const CSkillData*>(it->second);
}

// A new parameter block of the job's action (sub_5A9AE0 and the stores of vf12).
BYTE* NewSkillParams(const CSkillData* pSkill)
{
    BYTE* pParams = SkillParamBlock_New();
    *(DWORD*)(pParams + 0x10) = 0;
    *(DWORD*)(pParams + 0x14) = 0;
    pParams[0x18] = 0;
    *(const CSkillData**)(pParams + 8) = pSkill;
    pParams[0x4C] = 0;
    return pParams;
}

// The statement of the record every 300 seconds of the job (AQ_BrutalQuery::Post of slot 1).
void SaveEvery300(CTJ_SkillKeeper* pJob)
{
    if (pJob->m_f0C < 300.0)
        return;
    pJob->m_f0C = (float)(pJob->m_f0C - 300.0);
    std::string strQuery;
    pJob->BuildSaveQuery(&strQuery);
    AQ_BrutalQuery::Post(strQuery.c_str());
}

} // namespace

// 0x6500C0
#pragma warning(push)
#pragma warning(disable: 4355)  // the member trigger keeps a pointer to its job
CTJ_SkillKeeper::CTJ_SkillKeeper()
    : m_Trigger(this)
{
    m_Trigger.m_pfnTrigger = &CTJ_SkillKeeper::OnTrigger;
    m_fTick = 0.0f;
    m_bActive = 1;
    m_bStopRequested = 0;
}
#pragma warning(pop)

// CTJ_SkillKeeper::vf01 (0x6514A0)
INT_PTR CTJ_SkillKeeper::BuildSaveQuery(std::string* pstrQuery)
{
    INT_PTR nResult = TimedJob_GetRecordID(this);
    if (!nResult)
        return nResult;
    if (m_bActive)
        return CTimedJob::BuildSaveQuery(pstrQuery);
    char szQuery[0xC00];
    szQuery[0] = 0;
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOB WHERE ID = %d",
                         TimedJob_GetRecordID(this)))
    {
        BSAssertFail();
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return (INT_PTR)pstrQuery;
}

// CTJ_SkillKeeper::vf08 (0x6511D0): the whole seconds of the tick (64-bit truncation) leave it;
// the stop of an ended job (m_bActive 0 without a stop request) ends the buff of the job's
// skill and reports event 111 to the peer.
int CTJ_SkillKeeper::Update(float fElapsed)
{
    ITimedJobCommonData* pRecord = RecordOf(this);
    m_f0C = fElapsed + m_f0C;
    m_fTick = fElapsed + m_fTick;
    if (m_fTick > 1.0)
    {
        DWORD dwSeconds = (DWORD)(__int64)m_fTick;
        if (pRecord->GetData2() == 1)
        {
            DWORD dwNow = (DWORD)time(NULL);
            if ((DWORD)pRecord->GetTimeToKeep() <= dwNow)
            {
                m_bActive = 0;
                m_f0C = 0.0f;
                m_fTick = 0.0f;
            }
            else
            {
                m_fTick = (float)(m_fTick - (double)dwSeconds);
                SaveEvery300(this);
            }
        }
        else if (pRecord->GetData2())
        {
            BSAssertFail();
        }
        else if ((DWORD)pRecord->GetTimeToKeep() <= dwSeconds)
        {
            pRecord->SetTimeToKeep(0);
            m_f0C = 0.0f;
            m_bActive = 0;
            m_fTick = 0.0f;
        }
        else
        {
            pRecord->SetTimeToKeep(pRecord->GetTimeToKeep() - dwSeconds);
            m_fTick = (float)(m_fTick - (double)dwSeconds);
            SaveEvery300(this);
        }
    }
    if (!m_bActive && !m_bStopRequested)
    {
        CGObjChar* pOwner = (CGObjChar*)m_pOwner;
        void* pBuff =
            pOwner->m_SkillBlock.FindBuff((DWORD)pRecord->GetJobID(), 0);
        if (pBuff)
            Buff_End(pBuff, 1);
        m_pPeer->OnJobEvent(111, 0, 0, 0, RecordOf(this)->GetJobID());
    }
    return m_bActive;
}

// CTJ_SkillKeeper::vf09 (0x650D20)
int CTJ_SkillKeeper::Slot09()
{
    int nResult = CTimedJob::Slot09();
    m_fTick = 0.0f;
    m_bStopRequested = 0;
    return nResult;
}

// CTJ_SkillKeeper::vf10 (0x650CE0). The binary's eax is a pool leftover.
void __stdcall CTJ_SkillKeeper::ReturnToPool()
{
    Slot09();
    g_TJSkillKeeperPool.Free(this);
}

// CTJ_SkillKeeper::vf12 (0x650E70): the target block's +0x18 is the duration in ms and +0x1C the
// job's trigger; the action (state 0x3000, kind 2) joins the owner's buffs, the cast is announced
// (0xB070 kind 1, 0xB071 kind 1) and gets a second parameter block (the first goes back to its
// pool) whose action ID (+0x0C, as the pool left it) goes out with 0x3206 {8 and the COS game ID
// / 0, action ID, duration}; then the overlaps are set and the skill is engaged.
void CTJ_SkillKeeper::Start()
{
    ITimedJobCommonData* pRecord = RecordOf(this);
    m_fTick = 0.0f;
    BOOL bValid = pRecord->GetTimeToKeep() != 0;
    if (pRecord->GetData2() == 1)
        bValid = (DWORD)time(NULL) < (DWORD)pRecord->GetTimeToKeep();
    if (!bValid)
    {
        m_bActive = 0;
        return;
    }
    BYTE* pTargets = SkillTargetBlock_New();
    BYTE* pParams = SkillParamBlock_New();
    CSkillAction* pAction = SkillAction_New();
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)pTargets;
    pBlock->dw14 = 0;
    pBlock->dwTargetID = 0;
    pBlock->byFlag = 12;
    DWORD* pdwDuration = (DWORD*)(pTargets + 0x18);
    LONG nSeconds;
    if (pRecord->GetData2() == 1)
    {
        CDateTime dtNow((__time32_t)time(NULL));
        CDateTime dtEnd((__time32_t)pRecord->GetTimeToKeep());
        CTimeSpan span(dtEnd - dtNow);
        nSeconds = span.GetTotalSeconds();
    }
    else
    {
        nSeconds = pRecord->GetTimeToKeep();
    }
    *pdwDuration = 1000 * nSeconds;
    pBlock->dwSkillID = (DWORD)pRecord->GetJobID();
    *(void**)(pTargets + 0x1C) = &m_Trigger;
    // BUG(GS-1351): an unknown skill ID of the record is read through NULL.
    const CSkillData* pSkill = FindRefSkill((DWORD)RecordOf(this)->GetJobID());
    if (*pdwDuration > *SkillData_Ptr(pSkill, SKILLPTR_dura))
    {
        const char* pszCode = reinterpret_cast<const RefSkill*>(pSkill)->Basic_Code.c_str();
        if (CompareStringA(LOCALE_USER_DEFAULT, 0, pszCode, lstrlenA(pszCode),
                           "SKILL_MALL_PRE_APRU_4W_01",
                           lstrlenA("SKILL_MALL_PRE_APRU_4W_01")) != CSTR_EQUAL)
        {
            *pdwDuration = *SkillData_Ptr(pSkill, SKILLPTR_dura);
        }
    }
    *(BYTE**)((BYTE*)pAction + 0x14) = pTargets;
    *(BYTE**)((BYTE*)pAction + 0x18) = pParams;
    *(DWORD*)(pParams + 0x10) = 0;
    *(DWORD*)(pParams + 0x14) = 0;
    pParams[0x18] = 0;
    *(const CSkillData**)(pParams + 8) = pSkill;
    pParams[0x4C] = 0;
    *(WORD*)((BYTE*)pAction + 6) = 0x3000;
    *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
    *(DWORD*)((BYTE*)pAction + 0x0C) = 2;
    CGObjChar* pOwner = (CGObjChar*)m_pOwner;
    CGCharSkillBlock& block = pOwner->m_SkillBlock;
    block.AddAction(pAction);
    block.SendCastStart(SkillAction_Params(pAction), *(WORD*)((BYTE*)pAction + 6),
                        SkillAction_Targets(pAction));
    block.SendResult(1, 0, *(DWORD*)(SkillAction_Params(pAction) + 0x0C), 0);
    BYTE* pNewParams = NewSkillParams(pSkill);
    SkillParamBlock_Delete((BYTE**)((BYTE*)pAction + 0x18));
    *(BYTE**)((BYTE*)pAction + 0x18) = pNewParams;
    block.SendBuffData(pNewParams, pSkill);
    CMsg* pMsg = m_pPeer->AllocMsg(0x3206);
    if (pMsg)
    {
        BYTE byKind;
        if (GObj_Cast(pOwner)->IsPet())
        {
            DWORD dwGameID = GObj_Cast(pOwner)->GetGameID();
            byKind = 8;
            pMsg->WriteBytes(&byKind, 1);
            pMsg->WriteBytes(&dwGameID, 4);
        }
        else
        {
            byKind = 0;
            pMsg->WriteBytes(&byKind, 1);
        }
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0x0C, 4);
        pMsg->WriteBytes(pdwDuration, 4);
        m_pPeer->SendMsg(pMsg);
    }
    *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
    const RefSkill* pRow = reinterpret_cast<const RefSkill*>(pSkill);
    if (pRow->Action_Overlap)
        block.SetOverlapBits((DWORD)pRow->Action_Overlap, 0);
    const DWORD* pOvl2 = SkillData_Ptr(pSkill, SKILLPTR_ovl2);
    if (pOvl2)
        block.SetOverlapBits(*pOvl2, 0);
    EngageSkill(pOwner, pAction);
    m_bActive = 1;
}

// sub_651480
int CTJ_SkillKeeper::OnTrigger(DWORD dwKind, DWORD dwArg)
{
    if (dwKind == 1)
    {
        m_bActive = 0;
        m_bStopRequested = 1;
    }
    return 0;
}

// sub_650D40
BOOL CTJ_SkillKeeper::CanEngage(DWORD dwSkillID, CGObjChar* pChar)
{
    BYTE* pTargets = SkillTargetBlock_New();
    Skill::sSkillPreEngageData* pBlock = (Skill::sSkillPreEngageData*)pTargets;
    pBlock->byFlag = 0;
    pBlock->dw14 = 0;
    pBlock->dwTargetID = 0;
    pBlock->dwSkillID = dwSkillID;
    // BUG(GS-1351): an unknown skill ID is read through NULL here too.
    const CSkillData* pSkill = FindRefSkill(dwSkillID);
    const DWORD* pDura = SkillData_Ptr(pSkill, SKILLPTR_dura);
    WORD wError;
    if (pDura)
    {
        if (*(DWORD*)(pTargets + 0x18) > *pDura)
        {
            BSAssertFail();
            *(DWORD*)(pTargets + 0x18) = *SkillData_Ptr(pSkill, SKILLPTR_dura);
        }
        wError = CheckSkillPreEngageCondition_2(pChar, pTargets, 255, NULL);
    }
    else
    {
        BSAssertFail();
        wError = 0x3003;
    }
    SkillTargetBlock_Delete(&pTargets);
    if (wError)
    {
        if (GObj_Cast(pChar)->IsCOS())
        {
            CGObjChar* pOwner = ((CGObjCOS*)pChar)->m_pOwner;
            if (pOwner)
            {
                CMsg* pMsg = pOwner->AllocMsgForPeer(0xB070);
                BYTE byKind = 2;
                pMsg->WriteBytes(&byKind, 1);
                pMsg->WriteBytes(&wError, 2);
                pOwner->SendMsgToPeer(pMsg);
                return wError == 0;
            }
        }
        else
        {
            pChar->m_SkillBlock.SendError(wError);
        }
    }
    return wError == 0;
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

// sub_653510
BOOL CTJ_PremiumKeeper::IsBonusTime()
{
    return Slot15() && ((ITimedJobCommonData*)m_pRecord)->GetData2();
}
