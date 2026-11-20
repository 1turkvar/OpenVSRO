#include "GameServer/AQGameJobs.h"

#include "GameServer/AQCharData.h"

#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/MainProcess.h"

#include <strsafe.h>

AQ_JOB_POOL(AQ_COSManipulator);
AQ_JOB_POOL(AQ_TrainingCampQuery);
AQ_JOB_POOL(AQ_GuildQuery);
AQ_JOB_POOL(AQ_GameWorld);
AQ_JOB_POOL(AQ_BrutalQuery);

AQ_COSManipulator::AQ_COSManipulator()
{
    m_nType = AQ_TYPE_COS_MANIPULATOR;
    m_dw2C = 0;
    m_n28 = -1;
}

AQ_TrainingCampQuery::AQ_TrainingCampQuery()
{
    m_nType = AQ_TYPE_TRAINING_CAMP_QUERY;
    m_n28 = 3;
}

AQ_GuildQuery::AQ_GuildQuery()
{
    m_nType = AQ_TYPE_GUILD_QUERY;
    m_n28 = 1;
    m_dw2C = 0;
    m_dw30 = 0;
    m_nResult = 0;
    m_dw3C = 0;
}

AQ_GameWorld::AQ_GameWorld()
{
    m_nType = AQ_TYPE_GAME_WORLD;
    m_n28 = 2;
    m_dwJID = 0;
    m_nResult = 0;
    m_dw34 = 0;
}

AQ_BrutalQuery::AQ_BrutalQuery()
{
    m_nType = AQ_TYPE_BRUTAL_QUERY;
}

// ---------------------------------------------------------------------------------------------
// AQ_TrainingCampQuery

void AQ_TrainingCampQuery::ReleaseId()
{
    COverlapJob::ReleaseId();
    switch (m_n28)
    {
    case 0:
        {
            if (!g_pShardDB)
                BSAssertFail();
            CDBTable* pTable = g_pShardDB->GetTable(0x18);
            if (!pTable)
            {
                BSAssertFail();
                return;
            }
            CDBObjectList_DetachAndClear(&m_listHonorRank, pTable);
            return;
        }
    case 1:
    case 2:
        return;
    default:
        BSAssertFail();
        return;
    }
}

bool AQ_TrainingCampQuery::Execute()
{
    if (m_n28 == 0)
    {
        InterlockedIncrement(&g_lQueryCount);
        if (!g_pShardDB)
            BSAssertFail();
        CDBTable* pTable = g_pShardDB->GetTable(0x18);
        if (!pTable)
        {
            BSAssertFail();
            return false;
        }
        if (pTable->SelectWhere("WHERE CampID IS NOT NULL", 6, &m_listHonorRank, 0))
            return true;
        CDBObjectList_DetachAndClear(&m_listHonorRank, pTable);
        return false;
    }
    if ((unsigned int)(m_n28 - 1) > 1)
    {
        BSAssertFail();
        return false;
    }
    InterlockedIncrement(&g_lQueryCount);
    if (!m_strQuery.size())
        return true;
    int nResult = CDatabase::ExecDirectWithReturnValue(GetSingleton_CShardDB()->GetSession(), 7,
                                                       m_strQuery.c_str(), 0, NULL);
    return (nResult & ~1) == 0;
}

bool AQ_TrainingCampQuery::OnComplete()
{
    if (!g_pTrainingCampManager)
        BSAssertFail();
    TrainingCampManager_OnQueryDone(this, g_pTrainingCampManager, TRUE);
    return true;
}

bool AQ_TrainingCampQuery::OnFail()
{
    if (!g_pTrainingCampManager)
        BSAssertFail();
    TrainingCampManager_OnQueryDone(this, g_pTrainingCampManager, FALSE);
    return true;
}

// ---------------------------------------------------------------------------------------------
// AQ_GuildQuery

BOOL AQ_GuildQuery::InitElectionCheck(CGuildMemberGS* pMember, DWORD dwArg)
{
    char szSql[0xC00];

    InitOwner();
    m_n28 = 0;
    m_dwGuildID = GuildMember_GetGuildID(pMember);
    m_dw30 = dwArg;
    // The DWORD +0x1C of the object +0x08 of the member.
    DWORD dwValue = *(DWORD*)(*(BYTE**)((BYTE*)pMember + 8) + 0x1C);
    if (StringCchPrintfA(szSql, 0xC00, "{?=CALL _Guild_Master_Election_Available (%d,%d)}",
                         dwValue, 45))
    {
        BSAssertFail();
        return FALSE;
    }
    m_strQuery.assign(szSql, strlen(szSql));
    return TRUE;
}

void AQ_GuildQuery::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dwGuildID = 0;
    m_dw30 = 0;
    m_nResult = 0;
    m_dw3C = 0;
    m_strQuery.clear();
}

bool AQ_GuildQuery::Execute()
{
    if (!m_strQuery.size())
        return false;
    if (m_n28 != 0)
    {
        BSAssertFail();
        return false;
    }
    InterlockedIncrement(&g_lQueryCount);
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 1,
                                                       m_strQuery.c_str(), 3, &m_nResult);
    if ((nResult & ~1) == 0)
        return true;
    LogPrintf(0x2000000, "AQ_GuildQuery::DB Query Error(%d): %s", nResult, m_strQuery.c_str());
    return false;
}

bool AQ_GuildQuery::OnComplete()
{
    if (!g_pGuildManager)
        BSAssertFail();
    GuildManager_OnQueryDone(this, TRUE);
    return true;
}

bool AQ_GuildQuery::OnFail()
{
    if (!g_pGuildManager)
        BSAssertFail();
    GuildManager_OnQueryDone(this, FALSE);
    return true;
}

// ---------------------------------------------------------------------------------------------
// AQ_GameWorld

void AQ_GameWorld::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dwJID = 0;
    m_nResult = 0;
    m_dw34 = 0;
    m_strQuery.clear();
    DBRecord_SetColumn(&m_Record, CCharInstanceGameWorldData::s_TableInfo, m_Record.WorldID, 0,
                       0);
    DBRecord_SetColumn(&m_Record, CCharInstanceGameWorldData::s_TableInfo, m_Record.LayerID, 0,
                       2);
}

bool AQ_GameWorld::Execute()
{
    if (!m_strQuery.size())
        return false;
    if ((unsigned int)m_n28 > 1)
    {
        BSAssertFail();
        return false;
    }
    InterlockedIncrement(&g_lQueryCount);
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0,
                                                       m_strQuery.c_str(), 3, &m_nResult);
    if ((nResult & ~1) == 0)
        return true;
    LogPrintf(0x2000000, "AQ_GameWorld::DB Query Error(%d): %s", nResult, m_strQuery.c_str());
    return false;
}

bool AQ_GameWorld::OnComplete()
{
    if (!g_pGameWorldMgr)
        BSAssertFail();
    GameWorldMgr_OnQueryDone(this, g_pGameWorldMgr, TRUE);
    return true;
}

bool AQ_GameWorld::OnFail()
{
    if (!g_pGameWorldMgr)
        BSAssertFail();
    GameWorldMgr_OnQueryDone(this, g_pGameWorldMgr, FALSE);
    return true;
}

// ---------------------------------------------------------------------------------------------
// AQ_BrutalQuery

void AQ_BrutalQuery::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_strQuery.clear();
}

bool AQ_BrutalQuery::Execute()
{
    if (!m_strQuery.size())
        return false;
    InterlockedIncrement(&g_lQueryCount);
    if (!g_pShardDB)
        BSAssertFail();
    int nResult = CDatabase::ExecDirectWithReturnValue(g_pShardDB->GetSession(), 0,
                                                       m_strQuery.c_str(), 0, NULL);
    if ((nResult & ~1) == 0)
        return true;
    LogPrintf(0x2000000, "AQ_BrutalQuery::DB Query Error(%d): %s", nResult, m_strQuery.c_str());
    return false;
}

// ---------------------------------------------------------------------------------------------
// AQ_COSManipulator

void AQ_COSManipulator::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dw2C = 0;
    m_n28 = -1;
    m_adw30[2] = 0;
    m_adw30[3] = 0;
    m_adw30[0] = 0;
    m_adw30[1] = 0;
    m_adw84[1] = 0;
    m_adw84[2] = 0;
    m_list78.clear();
    m_str5C.clear();
    m_vec180.erase(m_vec180.begin(), m_vec180.end());
    m_Data.Release();
}

bool AQ_COSManipulator::OnComplete()
{
    if (!m_dw2C)
    {
        BSAssertFail();
        return true;
    }
    CGObjChar* pChar = Game_FindObjectByID(m_dw2C);
    if (pChar)
        GObjPC_OnCharDataLoaded((CGObjPC*)pChar, this, TRUE);
    return true;
}

bool AQ_COSManipulator::OnFail()
{
    if (!m_dw2C)
    {
        BSAssertFail();
        return true;
    }
    CGObjChar* pChar = Game_FindObjectByID(m_dw2C);
    if (pChar)
        GObjPC_OnCharDataLoaded((CGObjPC*)pChar, this, FALSE);
    return true;
}

void AQ_COSManipulator::OnPost()
{
    if (!m_dw2C)
        BSAssertFail();
    CGObjChar* pChar = Game_FindObjectByID(m_dw2C);
    if (pChar)
        GObjChar_Slot342(pChar, 1);
}

void AQ_COSManipulator::OnUnpost()
{
    CGObjChar* pChar = Game_FindObjectByID(m_dw2C);
    if (pChar && GObjChar_IsPC(pChar) && *(DWORD*)((BYTE*)pChar + 8) == m_dw2C)
        GObjChar_Slot342(pChar, 0);
}

BOOL AQ_BrutalQuery::Init(const char* pszQuery)
{
    InitOwner();
    m_strQuery.assign(pszQuery, strlen(pszQuery));
    return TRUE;
}

bool AQ_BrutalQuery::Post(const char* pszQuery)
{
    if (lstrlenA(pszQuery) <= 0)
        return false;
    AQ_BrutalQuery* pJob = AQ_BrutalQuery::Alloc();
    if (pJob->Init(pszQuery))
    {
        CMainProcess* pMain = GetSingleton_CMainProcess();
        if (pMain->PostJobToTask(pJob, pMain->m_apOverlapTask[1]))
            return true;
    }
    pJob->ReturnToPool();
    return false;
}

bool AQ_BrutalQuery::Post(const std::string& strQuery)
{
    if (!strQuery.size())
        return false;
    return Post(strQuery.c_str());
}
