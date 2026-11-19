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
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "ShardManager/ShardDBQueries.h"
#include "ShardManager/ShardMaintainer.h"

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
// The shard DB (ServerCommon\ShardDB.h) and the direct statements (ShardDBQueries.h).
// The _DeletedChar row (table 0x10) the delete request posts to the shard maintainer:
// CDBTable::CreateBoundHelper, the CharID setter (+0x18, guarded), DBRecord_SetField1C_Dirty4
// (JID), GM_GetLocalTimestamp (+8).
void* ShardDB_NewDeletedCharRow(DWORD dwCharID, DWORD dwJID);

// ---------------------------------------------------------------------------------------------
// Provided by SM_world (CGameWorldMgr, g_pGameWorldMgr 0x8A8950; CClimateManager).
class CGameWorldMgr;
extern CGameWorldMgr* g_pGameWorldMgr;
// CClimateManager (16 bytes) is a member of the main process; Climate.h of SM_world2.
class CClimateManager;
// The climate rows of the reference data (map at +0x20 of the object at 0x8A8944).
struct RefClimateData;
typedef std::map<DWORD, RefClimateData*> RefClimateMap;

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
class CServerEventMgr;
extern CServerEventMgr* g_pServerEventMgr;                              // 0x8A8960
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


// The next open and close time of the temple schedule jobs; FALSE without schedule.
BOOL TempleOfAnubisAndIsis_QueryNextOpenTime(CDateTime* pOpen, CDateTime* pClose);
BOOL TempleOfHaroerisAndSeth_QueryNextOpenTime(CDateTime* pOpen, CDateTime* pClose);
extern CAssociationReputationMgr* g_pAssociationReputationMgr;                         // 0x8A891C
extern CFlagWorldMgr* g_pFlagWorldMgr;                                                 // 0x8A8958
extern CBattleArenaMgr* g_pBattleArenaMgr;                                             // 0x8A895C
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


// The billing web object (CCgiCallForMuiltiFarmMgr 0x8A8938, sm-admin).
class CCgiCallForMuiltiFarmMgr;
extern CCgiCallForMuiltiFarmMgr* g_pCgiCallForMuiltiFarmMgr;
BOOL CgiCallForMuiltiFarmMgr_CheckBillingServerState(CCgiCallForMuiltiFarmMgr* pMgr);  // 0x48c830

// =============================================================================================
// What SM_main3 (CUser, CCharacter, the overlapped job manager, the call user manager) calls in
// other subsystems. Declared only; the owners replace these declarations at merge.

// SM_admin1 (ShardMaintainer.h): the time left until the permanent deletion (0x430b00).
CTimeSpan ShardMaintainer_GetRemainUntilPermanentDelete(const CDateTime& dtNow,
                                                        const CDateTime& dtDeleted);
// SM_world (GameWorld.h): CGameWorldMgr::IsCharInLayer (0x65c170); SM_world1:
// sUserLoginInfo_BindServerBody (0x429490).
bool GameWorldMgr_IsCharInLayer(const CCharInstanceGameWorldData* pPos);
BOOL sUserLoginInfo_BindServerBody(sUserLoginInfo* pInfo, WORD wBodyID);
// SM_world1 / party: CGMLevelManager_HasGMLevelForIP (0x61be20 on the asserted 0x8A894C).
BOOL GMLevelManager_HasGMLevelForIP(BYTE byLevel);
