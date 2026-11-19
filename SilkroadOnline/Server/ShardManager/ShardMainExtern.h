#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "BSLib/thread/Task.h"
#include "BSNet/Msg.h"

// What the main process, the client manager and the application object of SR_ShardManager call
// in subsystems that are ported by other groups. Only the calls made here are declared; the
// owners replace these declarations with their headers when the groups are merged. The globals
// are the singleton pointers of the original (each accessor asserts like the inlined
// "GetSingleton_*" of the binary).

class CUser;
class CCharacter;
struct sCharCreateData;

// ---------------------------------------------------------------------------------------------
// Provided by SM_admin1 (ShardMaintainer.h): the timer list of the main process uses the same
// template as CShardMaintainer (vtable + vector of 0x18-byte entries). Identical copy; delete at
// merge and include ShardMaintainer.h.
#ifndef SHARD_SCHEDULED_CALLBACKER_DEFINED
#define SHARD_SCHEDULED_CALLBACKER_DEFINED
template <class T>
class CScheduledCallbackerK
{
public:
    typedef void (T::*PFN_CALLBACK)();

    struct ENTRY
    {
        DWORD           dwElapsed;      // +00
        DWORD           dwPeriod;       // +04  ms
        T*              pObject;        // +08
        DWORD           dwReserved;     // +0C
        PFN_CALLBACK    pfnCallback;    // +10
        int             nThisAdjust;    // +14
    };

    virtual ~CScheduledCallbackerK() {}

    void Add(DWORD dwPeriod, T* pObject, PFN_CALLBACK pfnCallback)
    {
        ENTRY e;
        e.dwElapsed = 0;
        e.dwPeriod = dwPeriod;
        e.pObject = pObject;
        e.dwReserved = 0;
        e.pfnCallback = pfnCallback;
        e.nThisAdjust = 0;
        m_vecEntry.push_back(e);
    }

    void Update(DWORD dwElapsed)
    {
        if (!dwElapsed)
            return;
        for (size_t i = 0; i < m_vecEntry.size(); ++i)
        {
            ENTRY& e = m_vecEntry.at(i);
            e.dwElapsed += dwElapsed;
            if (e.dwElapsed >= e.dwPeriod)
            {
                e.dwElapsed -= e.dwPeriod;
                T* pThis = (T*)((BYTE*)e.pObject + e.nThisAdjust);
                (pThis->*e.pfnCallback)();
            }
        }
    }

public:
    std::vector<ENTRY>  m_vecEntry;     // +04
};
#endif

// ---------------------------------------------------------------------------------------------
// Configuration and packet helpers (SM_main2, ShardData.cpp; sCharCreateData in ShardData.h).

// ServerConfig_GetValue (0x41ba10): the value of a key of the shard section of Server.cfg,
// NULL when missing.
const char* ServerConfig_GetValue(const char* pszKey);
// Util_StrCmpNoCase (0x41c0b0): 0 when equal (CompareStringA ignoring case).
int Util_StrCmpNoCase(const char* psz1, const char* psz2);
// MeterRateConfig_GetStatic (0x41b9b0): {BYTE first hour, BYTE second hour}.
BYTE* MeterRateConfig_GetStatic();
// sUserLoginInfo_Write (0x41c520).
struct sUserLoginInfo;
void sUserLoginInfo_Write(const sUserLoginInfo* pInfo, CMsg* pMsg);
// sCharCreateData (0x34 bytes): ctor 0x41b4e0, Read 0x41a470; the name is the std::string at +4,
// the DWORD at +0x30 must be non-zero.
sCharCreateData* sCharCreateData_New();
void sCharCreateData_Delete(sCharCreateData* pData);
void sCharCreateData_Read(sCharCreateData* pData, CMsg* pMsg);
const std::string& sCharCreateData_GetName(const sCharCreateData* pData);
DWORD sCharCreateData_GetField30(const sCharCreateData* pData);

// ---------------------------------------------------------------------------------------------
// Provided by the shard DB owner (CShardDB, 0x8A8948).
class CShardDB;
extern CShardDB* g_pShardDB;
CShardDB* GetSingleton_CShardDB();                                      // 0x401c10
// CShardDB::Connect with the two connection strings of the shard record (+0x24, +0x124).
BOOL ShardDB_Connect(CShardDB* pDB, const char* pszShardDB, const char* pszLogDB);
BOOL ShardDB_RegisterRefTables(CShardDB* pDB);
BOOL ShardDB_RegisterInstanceTables(CShardDB* pDB);
void ShardDB_Disconnect(CShardDB* pDB);
CDBSessionMgr* ShardDB_GetSession(CShardDB* pDB);                      // +8
CDBTable* ShardDB_GetTable(CShardDB* pDB, DWORD nIndex);               // CDBConnPool_GetConnAt
int ShardDB_CheckSqlInjection(CShardDB* pDB, const std::string& str, std::string& strFound);
// DB_IsExistingCharName (character DB helpers): non-zero when the name is taken.
BOOL DB_IsExistingCharName(const char* pszName);
// DB_AddLogChar (0x412310).
void DB_AddLogChar(int nCharID, int nJID, int nParam, BYTE byEventID, int nData);
// The _DeletedChar row (table 0x10) the delete request posts to the shard maintainer:
// CDBTable::CreateBoundHelper, the CharID setter (+0x18, guarded), DBRecord_SetField1C_Dirty4
// (JID), GM_GetLocalTimestamp (+8).
void* ShardDB_NewDeletedCharRow(DWORD dwCharID, DWORD dwJID);

// ---------------------------------------------------------------------------------------------
// Provided by SM_world (CGameWorldMgr, g_pGameWorldMgr 0x8A8950; CClimateManager).
class CGameWorldMgr;
extern CGameWorldMgr* g_pGameWorldMgr;
BOOL DB_GameWorldInitialize(CGameWorldMgr* pMgr);                       // 0x65bd60
// CGameWorldMgr::EnterWorld (IDA OnCharLeaveWorld 0x65c4b0): 1 when the user entered.
BYTE GameWorldMgr_EnterWorld(CGameWorldMgr* pMgr, CUser* pUser, DWORD dwWorldID);
void GameWorldMgr_CancelReservation(CGameWorldMgr* pMgr, CUser* pUser);
void GameWorldMgr_OnUserLogout(CGameWorldMgr* pMgr, CUser* pUser);
void GameWorldMgr_OnMsg_7C10(CGameWorldMgr* pMgr, CMsg* pMsg);          // 0x65c7c0
void GameWorldMgr_OnMsg_7C14(CGameWorldMgr* pMgr, CMsg* pMsg);
void GameWorldMgr_OnMsg_7C16(CGameWorldMgr* pMgr, CMsg* pMsg);
// CClimateManager (16 bytes) is a member of the main process; Climate.h of SM_world2.
class CClimateManager;
// The climate rows of the reference data (map at +0x20 of the object at 0x8A8944).
struct RefClimateData;
typedef std::map<DWORD, RefClimateData*> RefClimateMap;
RefClimateMap& RefData_GetClimateMap();
void ClimateManager_AddClimate(CClimateManager* pMgr, RefClimateData* pRef);

// ---------------------------------------------------------------------------------------------
// Provided by the guild / training camp / social / vote groups.
class CGuildManager;
class CTrainingCampManager;
class CMessengerMgr;
class CPartyManager;
class CVoteManager;
class CCallUserMgr;
extern CGuildManager* g_pGuildManager;                  // 0x8A8924
extern CMessengerMgr* g_pMessengerMgr;                  // 0x8A8928
extern CPartyManager* g_pPartyManager;                  // 0x8A892C
extern CTrainingCampManager* g_pTrainingCampManager;    // 0x8A8930
extern CVoteManager* g_pVoteManager;                    // 0x8A8934
extern CCallUserMgr* g_pCallUserMgr;                    // 0x8A8920

void GuildManager_Load(CGuildManager* pMgr);                            // vf01 (+4)
void GuildManager_Release(CGuildManager* pMgr);                         // vf02 (+8)
WORD GuildManager_OnGuildWarHostileRequest(CGuildManager* pMgr, DWORD dwJID, WORD wOpcode,
                                           CMsg* pMsg);
void GuildManager_OnMsg_78F7(CGuildManager* pMgr, CMsg* pMsg);          // 0x438260
void GuildManager_OnMsg_78FE(CGuildManager* pMgr, CMsg* pMsg);          // 0x438660
// CGuildMgrCommon::FindGuild + CGuild::RefreshMemberStatus.
void GuildManager_RefreshMemberStatus(DWORD dwGuildID, DWORD dwCharID, BYTE byStatus,
                                      BYTE byReserved, CUser* pUser);
BOOL GuildManager_GuildExists(DWORD dwGuildID);
// GuildMgr_FindMemberSession_4386A0: 1 when the character may not be deleted (guild).
int GuildManager_CheckMemberForDelete(DWORD dwGuildID, DWORD dwCharID);
void TrainingCampManager_Load(CTrainingCampManager* pMgr);              // vf01 (+4)
void TrainingCampManager_Release(CTrainingCampManager* pMgr);           // vf02 (+8)
void TrainingCampManager_RefreshMemberStatus(DWORD dwCampID, DWORD dwCharID, BYTE byStatus,
                                             BYTE byReserved, CUser* pUser);
// CTrainingCampMgrCommon::FindCamp + CTrainingCampCommon::IsMemberFlagSet.
BOOL TrainingCampManager_IsMemberFlagSet(DWORD dwCampID, DWORD dwCharID);
int TrainingCamp_HandleReq7C80(CTrainingCampManager* pMgr, CMsg* pMsg);
int TrainingCamp_HandleReq7C81(CTrainingCampManager* pMgr, CMsg* pMsg);
WORD TrainingCamp_ApplyToRecruit(CTrainingCampManager* pMgr, DWORD dwJID, WORD wOpcode,
                                 CMsg* pMsg);
void MessengerMgr_OnMessengerRequest(CMessengerMgr* pMgr, CMsg* pMsg);
void MessengerMgr_OnCharLogin(CMessengerMgr* pMgr, CUser* pUser);
void MessengerMgr_SendFriendLoggedOut(CMessengerMgr* pMgr, CUser* pUser);
WORD MessengerMgr_OnFriendAddRequest(CMessengerMgr* pMgr, DWORD dwJID, WORD wOpcode, CMsg* pMsg);
void PartyManager_OnPartyRequest(CPartyManager* pMgr, CMsg* pMsg);
void PartyManager_OnPartyNotify(CPartyManager* pMgr, CMsg* pMsg);
void PartyManager_ExpireMatchEntries(CPartyManager* pMgr);
WORD PartyManager_OnPartyMatchJoinRequest(CPartyManager* pMgr, DWORD dwJID, WORD wOpcode,
                                          CMsg* pMsg);
void VoteManager_Update(CVoteManager* pMgr);
void VoteManager_OnMsg_7908(CVoteManager* pMgr, CMsg* pMsg);
WORD CallUserMgr_OnCallUserRequest(CCallUserMgr* pMgr, DWORD dwJID, WORD wOpcode, CMsg* pMsg);
// CMsg_ReadByte_4352F0 (CCallUserMgr::OnCallUserResult).
void CallUserMgr_OnCallUserResult(CCallUserMgr* pMgr, CMsg* pMsg);
// Guild war timers and the association reputation (MainTimer_* callbacks of the main process).
void GMLevelManager_Init();                                             // CGMLevelManager::Init
void CrestUploader_CheckSingleton();     // GetSingleton_CCrestUploader (asserted, result unused)
void AssociationReputationMgr_LoadAssociations();

// ---------------------------------------------------------------------------------------------
// Provided by SM_main3 (COverlappedJobMgr, g_pOverlappedJobMgr 0x8A8910).
class COverlappedJobMgr;
extern COverlappedJobMgr* g_pOverlappedJobMgr;
COverlappedJobMgr* GetSingleton_COverlappedJobMgr();                    // 0x40baf0
void OverlappedJobMgr_Tick(COverlappedJobMgr* pMgr);                    // 0x421de0
void OverlappedJobMgr_OnAuthorizeAck_BC00(COverlappedJobMgr* pMgr, DWORD dwJobID, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by SM_admin1 (CShardMaintainer, g_pShardMaintainer 0x8A8914): its task (GetOwner,
// slot 5) receives 0x380E requests; LoadDeletedChars at start-up.
class CShardMaintainer;
extern CShardMaintainer* g_pShardMaintainer;
CTask* ShardMaintainer_GetTask(CShardMaintainer* pMaintainer);
void ShardMaintainer_LoadDeletedChars(CShardMaintainer* pMaintainer);

// The admin query jobs of the 0x40xx requests (UserCertifier_AllocJob_* of the analysis):
// ReadRequest (vf09, +0x24), SetError (vf10, +0x28), Release (vf03, +0x0C).
class AQ_Base;
AQ_Base* AQJob_Alloc(WORD wOpcode);
BOOL AQJob_ReadRequest(AQ_Base* pJob, CMsg* pMsg, DWORD dwRelayID);
void AQJob_SetError(AQ_Base* pJob, WORD wError);
void AQJob_Release(AQ_Base* pJob);

// ---------------------------------------------------------------------------------------------
// Provided by SM_world3/4 and the server event group.
class CSiegeFortressMgr;
extern CSiegeFortressMgr* g_pSiegeFortressMgr;                          // 0x8A8954
BOOL SiegeFortressMgr_Initialize(CSiegeFortressMgr* pMgr);              // vf01 (+4)
class CServerEventMgr;
extern CServerEventMgr* g_pServerEventMgr;                              // 0x8A8960
BOOL ServerEventMgr_Initialize(CServerEventMgr* pMgr);                  // 0x67d8f0
void ServerEventMgr_Run(CServerEventMgr* pMgr);                         // 0x67e270
// The schedule manager (g_ShardScheduleManager 0x8A7B24, loaded flag 0x8A7B44) and the
// executor (CScheduleExecutor::TickAllJobs / CreateJobList, RegisterDefaultJobs).
BOOL ShardScheduleManager_IsServerBodyReady();
BOOL ShardScheduleManager_IsLoaded();
void ShardScheduleManager_ProcessDueEvents();
void ShardScheduleManager_LoadFromDB();
void ShardScheduleManager_Init();
void ShardScheduleExecutor_TickAllJobs();
void ShardScheduleExecutor_CreateJobList();
void ShardScheduleExecutor_RegisterDefaultJobs();
extern int g_nScheduleLogMode;                                          // 0x8A7B5C
// The billing web object (0x8A8938): its URL string.
void BillingWeb_SetServerUrl(const char* pszUrl);

// ---------------------------------------------------------------------------------------------
// Provided by the framework / other app files.
// GlobalManager_PostToSlave: posts a message to the one-by-one processor (silk queries).
void GlobalManager_PostToSlave(CMsg* pMsg);
// SuspectedUser_LoadFromFile (suspected user list of the main process).
class CMainProcess;
void SuspectedUser_LoadFromFile(CMainProcess* pProcess, DWORD dwCommand);
// The SIGABRT handler (0x40b600) and the crest FTP check (CMainProcess_IsCrestFtpEnabled).
void __cdecl ShardManager_OnSignal(int nSignal);
BOOL MainProcess_IsCrestFtpEnabled();
// CRefCharGen::ValidateNewCharacter on GetSingleton_CRefInstanceGenerator() + 0x2C.
BOOL RefCharGen_ValidateNewCharacter(const sCharCreateData* pData);
// The runtime classes registered by the application object.
struct CRuntimeClass;
extern CRuntimeClass* g_pClassCCrestUploader;                           // 0x781b60
extern CRuntimeClass* g_pClassCShardMaintainer;                         // 0x781c40
extern CRuntimeClass* g_pClassCMultifarmBillingChecker;                 // 0x781b74
extern CRuntimeClass* g_pClassCOneByOneProcessor;                       // 0x781c18
