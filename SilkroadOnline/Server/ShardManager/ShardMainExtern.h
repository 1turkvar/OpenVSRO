#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "BSLib/thread/Task.h"
#include "BSLib/Util/TimeSpan.h"
#include "BSNet/Msg.h"

// What the main process, the client manager and the application object of SR_ShardManager call
// in subsystems that are ported by other groups. Only the calls made here are declared; the
// owners replace these declarations with their headers when the groups are merged. The globals
// are the singleton pointers of the original (each accessor asserts like the inlined
// "GetSingleton_*" of the binary).

class CUser;
class CCharacter;
class CCharInstanceGameWorldData;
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
CDBSessionMgr* ShardDB_GetLogSession(CShardDB* pDB);                   // +0xC (DB_AddLogChar)
CDBTable* ShardDB_GetTable(CShardDB* pDB, DWORD nIndex);               // CDBConnPool_GetConnAt
int ShardDB_CheckSqlInjection(CShardDB* pDB, const std::string& str, std::string& strFound);
// Defined by SM_main4 (ShardDBQueries.cpp): DB_IsExistingCharName (0x404d90, non-zero when the
// name is taken), DB_AddLogChar (0x412310), CDBObjectList_DetachAndClear (0x40a7e0).
BOOL DB_IsExistingCharName(const char* pszName);
void DB_AddLogChar(int nCharID, int nJID, const char* pszCharName, BYTE byEventID, int nData);
void CDBObjectList_DetachAndClear(CDBRecordList* pList, CDBTable* pTable);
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
// Guild war timers and the association reputation (MainTimer_* callbacks of the main process).
void GMLevelManager_Init();                                             // CGMLevelManager::Init
void CrestUploader_CheckSingleton();     // GetSingleton_CCrestUploader (asserted, result unused)
void AssociationReputationMgr_LoadAssociations();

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
// SM_world2 (Climate.h): g_ClimateTick (0x858864), set by InitGameWorld (GetTickCount_wrap).
extern DWORD g_dwClimateTick;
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
extern CRuntimeClass* g_pClassCShardMaintainer;                         // 0x781b60
extern CRuntimeClass* g_pClassCCrestUploader;                           // 0x781c40
extern CRuntimeClass* g_pClassCOneByOneProcessor;                       // 0x781b74
extern CRuntimeClass* g_pClassCMultifarmBillingChecker;                 // 0x781c18

// =============================================================================================
// What SM_main2 (the rest of the main process, the transactions, the one-by-one processor) calls
// in other subsystems. Declared only; the owners replace these declarations at merge.

class CGuild;
class CTrainingCampCommon;
class CGameWorld;
class GameWorldLayer;
class CDateTime;
class CFlagWorldMgr;
class CBattleArenaMgr;
class CAssociationReputationMgr;
struct TrainingCampApplyReq;
class trs_party_job;
class trs_mentor_job;

// Guild group (Guild.h of sm-guild); the callers assert g_pGuildManager (GetSingleton_
// CGuildManager 0x40bab0) where the original does.
WORD GuildManager_RemoveMember(DWORD dwGuildID, DWORD dwCharID, BYTE byReason);        // 0x43b2d0
void GuildManager_SendCrestError(DWORD dwRequestID, DWORD dwSessionID);                // 0x43ae80
void GuildManager_OnCrestRevUpdate(BYTE bGuild, DWORD dwRequestID, DWORD dwSessionID,
                                   DWORD dwID, int nCrestRev);                         // 0x43aef0
WORD GuildManager_IsValidGuildName(const char* pszName);                               // 0x43b810
// CGuildMgrCommon::FindGuild (0x40bf10) on g_pGuildManager (the caller asserts it).
CGuild* GuildManager_FindGuild(DWORD dwGuildID);
// CGuildCommon::GetMemberSession (0x440a70, misnamed): TRUE when the member is the master.
BOOL Guild_IsMaster(CGuild* pGuild, DWORD dwCharID);
// 0x4409a0: the guild name.
void Guild_GetName(CGuild* pGuild, std::string& strName);
WORD Guild_Rename(CGuild* pGuild, const std::string& strName);                         // 0x437210

// Training camp group (TrainingCamp.h of sm-party).
CTrainingCampCommon* TrainingCampMgr_FindCampByChar(DWORD dwCharID,
                                                    CTrainingCampManager* pMgr);       // 0x459980
DWORD TrainingCampCommon_GetID(CTrainingCampCommon* pCamp);                            // 0x45e4f0
// CTrainingCampManager::KickMember (0x458a60; the caller asserts the manager).
WORD TrainingCampManager_KickMember(BYTE byReason, DWORD dwCampID, DWORD dwCharID);
void TrainingCampManager_ProcessMentorJob(CTrainingCampManager* pMgr, trs_mentor_job* pJob,
                                          BYTE byAnswer);                              // 0x459b30
// The mentor application into the 0x7C00 request (sMentorJobData_Write 0x427ae0, SM_main3).
void TrainingCampApplyReq_Write(const TrainingCampApplyReq* pReq, CMsg* pMsg);

// Messenger / party (Messenger.h / PartyManager.h of sm-party).
void MessengerMgr_OnFriendAddAnswer(CMessengerMgr* pMgr, DWORD dwRequesterJID,
                                    DWORD dwTargetJID, BYTE byAnswer);                 // 0x447850
void PartyManager_OnPartyMatchJoinAnswer(CPartyManager* pMgr, trs_party_job* pJob,
                                         BYTE byAnswer);                               // 0x44fbe0

// SM_world: game worlds, temples, flag world, battle arena, siege fortress, association
// reputation and the server events.
CGameWorld* GameWorldMgr_FindWorld(CGameWorldMgr* pMgr, WORD wWorldID);               // 0x65c050
void GameWorldMgr_ReserveEnter(CGameWorldMgr* pMgr, const WORD* pwWorldLayer,
                               CUser* pUser);                                          // 0x65ca70
BYTE GameWorld_SetLayerCloseTime(CGameWorld* pWorld, WORD wLayerID, DWORD dwRemain);   // 0x659090
BYTE GameWorld_CheckLayerCapacity(CGameWorld* pWorld, WORD wLayerID, CUser* pUser);    // 0x6591a0
// CGameWorld::LayerAt: m_vecLayer.at(wLayerID) (out of range throws like the original).
GameWorldLayer* GameWorld_LayerAt(CGameWorld* pWorld, WORD wLayerID);
BYTE GameWorldLayer_GetByte14(const GameWorldLayer* pLayer);                           // +0x14
// TempleSeth_OpenGameWorld (0x416ea0): 1 when a world was opened (its world and layer ID).
int TempleSeth_OpenGameWorld(WORD* pwWorldID, WORD* pwLayerID);
// The next open and close time of the temple schedule jobs; FALSE without schedule.
BOOL TempleOfAnubisAndIsis_QueryNextOpenTime(CDateTime* pOpen, CDateTime* pClose);
BOOL TempleOfHaroerisAndSeth_QueryNextOpenTime(CDateTime* pOpen, CDateTime* pClose);
extern CAssociationReputationMgr* g_pAssociationReputationMgr;                         // 0x8A891C
BYTE AssocRep_GetField28(CAssociationReputationMgr* pMgr);                             // 0x434ba0
BYTE AssocRep_GetField2C(CAssociationReputationMgr* pMgr);                             // 0x434bb0
DWORD AssocRep_GetTempleCount1(CAssociationReputationMgr* pMgr, const std::string& strName);
DWORD AssocRep_GetTempleCount2(CAssociationReputationMgr* pMgr, const std::string& strName);
void AssocRep_AddTempleCount1(CAssociationReputationMgr* pMgr, DWORD dwCount,
                              const std::string& strName);                             // 0x434af0
void AssocRep_AddTempleCount2(CAssociationReputationMgr* pMgr, DWORD dwCount,
                              const std::string& strName);                             // 0x434b10
extern CFlagWorldMgr* g_pFlagWorldMgr;                                                 // 0x8A8958
void FlagWorldMgr_OnMsg_74B0(CFlagWorldMgr* pMgr, CMsg* pMsg);                         // 0x669780
void FlagWorldMgr_OnParticipantLevels(CFlagWorldMgr* pMgr, CMsg* pMsg);                // 0x66b090
extern CBattleArenaMgr* g_pBattleArenaMgr;                                             // 0x8A895C
void BattleArenaMgr_OnMsg_74D0(CBattleArenaMgr* pMgr, CMsg* pMsg);                     // 0x66e5e0
void BattleArenaMgr_OnCheckAndGoAck(CBattleArenaMgr* pMgr, CMsg* pMsg);                // 0x670ff0
void SiegeFortressMgr_OnMsg_385F(CMsg* pMsg);                                          // 0x668e80
void ServerEventMgr_OnDetectingNotify(CServerEventMgr* pMgr, CMsg* pMsg);
void ServerEventMgr_SyncData(CServerEventMgr* pMgr);                                   // 0x67dc20
void ServerEventMgr_SendRewardListOnce(CServerEventMgr* pMgr);                         // 0x67e130
void UniqueSpawn_BroadcastL3Uniques_34BB(BYTE byFlag);                                 // 0x414450

// SM_admin: the admin query jobs that read their request differently from AQJob_ReadRequest.
// AQ_Base::vf09_wrap (0x4019, 0x4022) and AQ_ScheduleDefine::ReadRequest (0x401A): the request
// and the session it came from.
BOOL AQJob_ReadRequestWithSession(AQ_Base* pJob, CMsg* pMsg, DWORD dwRelayID,
                                  DWORD dwSessionID);
// AQ_ScheduleChange::ReadRequest (0x401B): the original also passes a default schedule record
// by value (0x928 zero bytes and an empty string).
BOOL AQ_ScheduleChange_ReadRequest(AQ_Base* pJob, CMsg* pMsg, DWORD dwRelayID);
BOOL AQ_ScheduleLog_ReadRequest(AQ_Base* pJob, CMsg* pMsg, DWORD dwRelayID);           // 0x4020
// AQ_ScheduleChangeStandardShard::ReadRequest (0x4023): a massive request; the DWORD at +0x24
// of the massive message.
BOOL AQ_ScheduleChangeStandardShard_ReadRequest(AQ_Base* pJob, DWORD dwRelayID, DWORD dwParam);
void AQ_ServerEventLog_HandleReq4018(CMsg* pMsg, DWORD dwRelayID);
// AQ_CharDataEditor2 (UserCertifier_AllocJob_466920; Init 0x466ae0 returns non-zero when the
// statement was built, sm-admin declares it as void Setup).
AQ_Base* AQ_CharDataEditor2_Alloc();
BOOL AQ_CharDataEditor2_Init(AQ_Base* pJob, const std::string& strNewName, CMsg* pMsg,
                             DWORD dwJID, BYTE byType, DWORD dwID,
                             const std::string& strOldName);

// The suspected user list of the main process: applies the 0x4014 command (0 or 1 with a JID
// list) and returns its result.
DWORD SuspectedUser_SendCommand(std::vector<DWORD>* pvecJID, CMainProcess* pProcess,
                                DWORD dwCommand);

// The billing web object (CCgiCallForMuiltiFarmMgr 0x8A8938, sm-admin).
class CCgiCallForMuiltiFarmMgr;
extern CCgiCallForMuiltiFarmMgr* g_pCgiCallForMuiltiFarmMgr;
BOOL CgiCallForMuiltiFarmMgr_CheckBillingServerState(CCgiCallForMuiltiFarmMgr* pMgr);  // 0x48c830

// =============================================================================================
// What SM_main3 (CUser, CCharacter, the overlapped job manager, the call user manager) calls in
// other subsystems. Declared only; the owners replace these declarations at merge.

// Party / training camp / messenger (sm-party).
void PartyManager_RemoveMember(CPartyManager* pMgr, DWORD dwPartyID, DWORD dwJID,
                               BYTE byReason);                                         // 0x44f580
void PartyManager_OnCharLogout(CPartyManager* pMgr, CUser* pUser, DWORD dwMatchKey);   // 0x451590
void TrainingCamp_UnregisterOnLogout(CUser* pUser, CTrainingCampManager* pMgr);        // 0x459ad0
void MessengerMgr_OnCharLogout(CMessengerMgr* pMgr, DWORD dwJID);                      // 0x447210
// Guild (sm-guild Guild.h).
class transaction;
// CGuildManager::BroadcastToGuild (0x43de80): the guild of dwGuildID and the call user job.
void GuildManager_BroadcastToGuild(CGuildManager* pMgr, DWORD dwGuildID, transaction* pJob);
// CGuildManager::OnUnjoinHostileGuild (0x43ccf0): the timed out 0x7112 job (its two data
// values).
void GuildManager_OnUnjoinHostileGuild(CGuildManager* pMgr, DWORD dwData1, DWORD dwData2);
// CMessengerMgr::FindMessenger (0x4471b0): the messenger of a user, NULL without.
void* MessengerMgr_FindMessenger(CMessengerMgr* pMgr, DWORD dwJID);
// CTrainingCampCommon::IsMemberFlagSet (0x45e500)
BOOL TrainingCampCommon_IsMemberFlagSet(CTrainingCampCommon* pCamp, DWORD dwCharID);
// CGuild::MemberRename (0x4372c0)
void Guild_MemberRename(CGuild* pGuild, DWORD dwCharID, const std::string& strName);
// SM_admin1 (ShardMaintainer.h): the time left until the permanent deletion (0x430b00).
CTimeSpan ShardMaintainer_GetRemainUntilPermanentDelete(const CDateTime& dtNow,
                                                        const CDateTime& dtDeleted);
// SM_world (GameWorld.h): CGameWorldMgr::IsCharInLayer (0x65c170); SM_world1:
// sUserLoginInfo_BindServerBody (0x429490).
bool GameWorldMgr_IsCharInLayer(const CCharInstanceGameWorldData* pPos);
BOOL sUserLoginInfo_BindServerBody(sUserLoginInfo* pInfo, WORD wBodyID);
// Defined by SM_main4: CCharacter_GetTrainingCampID (0x42c270), CCharacter_DBAddNewChar
// (0x429c80, the new CharID of the user's create data, 0 or less on failure),
// CUser_DBBindRecord (0x404970, the CharID records of the user, their count) and DB_AddNewUser
// (0x4049f0, 0x6204 of a JID without records; the count, 0 on failure).
DWORD CCharacter_GetTrainingCampID(CCharacter* pChar);
int CCharacter_DBAddNewChar(CUser* pUser);
int CUser_DBBindRecord(CDBRecordList* pList, DWORD dwJID);
int DB_AddNewUser(DWORD dwJID, const char* pszAccountID, CDBRecordList* pList);
// Defined by SM_main4 (MainProcess.cpp): CMainProcess_GetServerBodyIDIfGameServer (0x40dea0,
// the peer body of a session when it runs) and CMainProcess_GetServerBodyField13 (0x40ded0,
// MainProcess_GetBodySession of SM_world1's ShardWorld1Extern.h). SM_world1 / party:
// CGMLevelManager_HasGMLevelForIP (0x61be20 on the asserted 0x8A894C); SM_world1
// (ClientManagerWorld1.cpp): MainProcess_OnMsg_A207 (0x40ea50).
WORD MainProcess_GetServerBodyIDIfGameServer(DWORD dwSessionID);
DWORD MainProcess_GetBodySession(WORD wBodyID);
void MainProcess_OnMsg_A207(CMsg* pMsg);
BOOL GMLevelManager_HasGMLevelForIP(BYTE byLevel);
