#include "SR_GameServer/TimedJob.h"


#include "SR_GameServer/GObjPC.h"

#include <strsafe.h>
#include "BSLib/Util/TimeSpan.h"            // CDateTime, CTimeSpan
#include "ServerCommon/ShardDB.h"               // g_pShardDB
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf

// sub_650930: the float first, then the vftable and the other fields.
CTimedJob::CTimedJob()
{
    m_f0C = 0.0f;
    m_pOwner = NULL;
    m_pRecord = NULL;
    m_pPeer = NULL;
}

// 0x650970: the vftable store, then a jump into slot 9's body.
CTimedJob::~CTimedJob()
{
    CTimedJob::Slot09();
}

// CTimedJob::vf01 (0x650C90)
INT_PTR CTimedJob::BuildSaveQuery(std::string* pstrQuery)
{
    pstrQuery->clear();
    INT_PTR nResult = 0;
    if (m_pRecord)
    {
        nResult = GetRecord()->GetID();
        if (nResult)
            return GetRecord()->BuildUpdate(*pstrQuery, -1);
    }
    return nResult;
}

// CTimedJob::vf02 (0x650C20): the second assert only fires for a record that has an ID.
void CTimedJob::SetRecordID(int nID)
{
    if (!m_pRecord)
    {
        BSAssertFail();
        return;
    }
    if (GetRecord()->GetID())
        BSAssertFail();
    GetRecord()->SetID(nID);
}

// CTimedJob::vf03 (0x650C50)
int CTimedJob::Initialize(CTimedJobManager* pMgr, CGObjChar* pOwner, ITimedJobCommonData* pRecord,
                          int /*nArg4*/)
{
    if (m_pRecord)
        BSAssertFail();
    m_pPeer = pMgr;
    m_pOwner = pOwner;
    m_pRecord = pRecord;
    Slot13();
    return 1;
}

// CTimedJob::vf04 (0x6500A0)
int CTimedJob::GetTimeToKeep()
{
    return GetRecord()->GetTimeToKeep();
}

// CTimedJob::vf05 (0x6500B0)
int CTimedJob::GetData1()
{
    return GetRecord()->GetData1();
}

// CTimedJob slot 6 (0x650980): the getters run from JID back to CharID (the push order of the
// format).
BOOL CTimedJob::BuildInsertQuery(std::string* pstrQuery)
{
    if (!((CGObj*)m_pOwner)->IsPC())
    {
        BSAssertFail();
        return FALSE;
    }
    ITimedJobCommonData* pRecord = GetRecord();
    char szQuery[0xC00];
    memset(szQuery, 0, sizeof(szQuery));
    int nJID = pRecord->GetJID();
    __int64 nSerial64 = pRecord->GetSerial64();
    int nData8 = pRecord->GetData8();
    int nData7 = pRecord->GetData7();
    int nData6 = pRecord->GetData6();
    int nData5 = pRecord->GetData5();
    int nData4 = pRecord->GetData4();
    int nData3 = pRecord->GetData3();
    int nData2 = pRecord->GetData2();
    int nData1 = pRecord->GetData1();
    int nTimeToKeep = pRecord->GetTimeToKeep();
    int nJobID = pRecord->GetJobID();
    BYTE byCategory = pRecord->GetCategory();
    int nCharID = pRecord->GetCharID();
    if (StringCchPrintfA(szQuery, 0xC00,
                         "{?=CALL _ADDTIMEDJOB (%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%I64d,%d)}",
                         nCharID, byCategory, nJobID, nTimeToKeep, nData1, nData2, nData3,
                         nData4, nData5, nData6, nData7, nData8, nSerial64, nJID))
    {
        BSAssertFail();
        return FALSE;
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return TRUE;
}

// CTimedJob slot 7 (0x650AF0): a failed format is asserted, the string is still assigned.
BOOL CTimedJob::BuildDeleteQuery(std::string* pstrQuery)
{
    if (!((CGObj*)m_pOwner)->IsPC())
    {
        BSAssertFail();
        return FALSE;
    }
    if (!GetRecordID())
        return FALSE;
    char szQuery[0xC00];
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOB WHERE ID = %d", GetRecordID()))
        BSAssertFail();
    pstrQuery->assign(szQuery, strlen(szQuery));
    return TRUE;
}

// CTimedJob slot 9 (0x650BA0)
int CTimedJob::Slot09()
{
    ITimedJobCommonData* pRecord = GetRecord();
    if (pRecord)
    {
        if (g_pShardDB)
        {
            CDBTable* pTable = pRecord->GetOwner();
            if (pTable)
                pTable->FreeRecord(pRecord);                            // sub_972210
            else
                LogPrintf(0x2000000,
                    "TimedJob \xb0\xb4\xc3\xbc \xbb\xe8\xc1\xa6\xc7\xcf\xb7\xc1 \xc7\xcf\xb4\xc2\xb5\xa5 "
                    "m_pData\xb4\xc2 NULL \xc0\xcc \xbe\xc6\xb4\xcf\xc1\xf6\xb8\xb8 OwnerTable\xc0\xbb "
                    "\xc3\xa3\xc0\xbb \xbc\xf6 \xbe\xf8\xb4\xd9!");
        }
        m_pRecord = NULL;
    }
    int nResult = (int)(INT_PTR)m_pPeer;
    if (m_pPeer)
    {
        nResult = m_pPeer->RemoveFromKinds(this);
        m_pPeer = NULL;
    }
    m_pOwner = NULL;
    m_f0C = 0.0f;
    return nResult;
}

// ReturnConst_0_6 (0x559C70, shared by several vtables)
int CTimedJob::Slot11()
{
    return 0;
}

// nullsub_1 (0x66B100, shared): empty; eax is left as it was (0 here).
int CTimedJob::Slot13()
{
    return 0;
}

// nullsub_2 (0x9371F0, shared)
void CTimedJob::OnOwnerStateChanged(int /*nKind*/, int /*nValue*/)
{
}

// sub_650C00
int CTimedJob::GetRecordID()
{
    if (m_pRecord)
        return GetRecord()->GetID();
    return 0;
}

// sub_655640: the same body as CTJ_CharParamKeeper::GetSecondsLeft (sub_655490).
int CTimedJob::GetRemainSeconds(int nTimeToKeep, int nNow)
{
    CTimeSpan span((LONG)(nTimeToKeep - nNow));
    return CTimeSpan(span).GetTotalSeconds();
}

// DB_Delete_TIMEDJOBFORPET (0x65FDC0, TJ_SkillKeeperForPet.obj by the address) (chunk 95). The record test is the owner's slot 14 (IsPet).
BOOL CTimedJob::BuildPetDeleteQuery(CTimedJob* pJob, std::string* pstrQuery)
{
    if (!pJob || !((CGObj*)pJob->m_pOwner)->IsPet())
    {
        BSAssertFail();
        return FALSE;
    }
    if (!pJob->GetRecordID())
        return FALSE;
    char szQuery[0xC00];
    if (StringCchPrintfA(szQuery, 0xC00, "DELETE _TIMEDJOBFORPET WHERE ID = %d",
                         pJob->GetRecordID()))
    {
        BSAssertFail();
        return FALSE;
    }
    pstrQuery->assign(szQuery);
    return TRUE;
}

// sub_65FC60 (TJ_SkillKeeperForPet.obj by the address): the getters run from Serial64 back to CharID (the push order of the format).
BOOL CTimedJob::BuildPetInsertQuery(CTimedJob* pJob, std::string* pstrQuery)
{
    if (!pJob || !((CGObj*)pJob->m_pOwner)->IsPet())
    {
        BSAssertFail();
        return FALSE;
    }
    ITimedJobCommonData* pRecord = pJob->GetRecord();
    char szQuery[0xC00];
    memset(szQuery, 0, sizeof(szQuery));
    __int64 nSerial64 = pRecord->GetSerial64();
    int nData8 = pRecord->GetData8();
    int nData7 = pRecord->GetData7();
    int nData6 = pRecord->GetData6();
    int nData5 = pRecord->GetData5();
    int nData4 = pRecord->GetData4();
    int nData3 = pRecord->GetData3();
    int nData2 = pRecord->GetData2();
    int nData1 = pRecord->GetData1();
    int nTimeToKeep = pRecord->GetTimeToKeep();
    int nJobID = pRecord->GetJobID();
    BYTE byCategory = pRecord->GetCategory();
    int nCharID = pRecord->GetCharID();
    if (StringCchPrintfA(szQuery, 0xC00,
                         "{?=CALL _ADDTIMEDJOBFORPET (%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%I64d)}",
                         nCharID, byCategory, nJobID, nTimeToKeep, nData1, nData2, nData3,
                         nData4, nData5, nData6, nData7, nData8, nSerial64))
    {
        BSAssertFail();
        return FALSE;
    }
    pstrQuery->assign(szQuery, strlen(szQuery));
    return TRUE;
}
