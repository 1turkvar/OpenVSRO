#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>

#include "GameServer/GameServerExtern.h"

// The calls CGame (Game.cpp, GameMsg.cpp) makes into the managers and objects of later parts.
// Each block names the owner; the owner replaces the declarations with its class.

class CMsg;
class CGObj;
class CGObjPC;
class CGObjChar;
class CGItem;
class CLobby;

// ---------------------------------------------------------------------------------------------
// Provided by GS20 / GS34 (CGObj, the base of every object): virtual slots in the comments.

int GObj_IsPlayer(CGObj* pObj);                             // slot 9 (+0x24): 1 for players
BYTE GObj_GetState(CGObj* pObj);                            // slot 62 (+0xF8): 3 = to remove
void GObj_Update(CGObj* pObj, float fElapsed);              // slot 211 (+0x34C)
void GObj_OnRemoveRequested(CGObj* pObj);                   // slot 390 (+0x618)
void GObj_OnTownGuardCreated(CGObj* pObj);                  // slot 391 (+0x61C)
// +0x14C of an item: set while the item is still owned (asserted to be 0 on removal).
inline DWORD GItem_Field14C(CGItem* pItem)
{
    return *(DWORD*)((BYTE*)pItem + 0x14C);
}
// sub_4A8AD0 (__stdcall): the network messages of the player.
void __stdcall GObjPC_PumpNetMsg(CGObjPC* pPC);
// +0x1CF0 of a player and sub_4C8B90 (__stdcall): the 10 minute job of the player.
inline DWORD GObjPC_Field1CF0(CGObjPC* pPC)
{
    return *(DWORD*)((BYTE*)pPC + 0x1CF0);
}
void __stdcall GObjPC_OnTimer10Min(CGObjPC* pPC);
// sub_4EB200 (player in eax): the day of the local time changed.
void GObjPC_OnDayChanged(CGObjPC* pPC);

// The global object lists (0x18 bytes each): intrusive lists of the objects with a cursor, so
// that the visited object may leave its list (flag bit 0: the cursor already moved on).
struct GOBJ_LIST
{
    DWORD   dw00;           // +00
    DWORD   dw04;           // +04
    BYTE*   pFirst;         // +08 the link of the first object
    DWORD   dw0C;           // +0C
    BYTE*   pCursor;        // +10
    DWORD   dwFlags;        // +14
};
extern GOBJ_LIST g_GObjListA;       // 0xC825D8 (links at object + 0x14C)
extern GOBJ_LIST g_GObjListPC;      // 0xC825F0 (links at object + 0x178)
extern GOBJ_LIST g_GObjListB;       // 0xC82608 (links at object + 0x14C)
extern GOBJ_LIST g_GObjListC;       // 0xC826DC (links at object + 0x14C)
// The cursor moves to the next link (+0xC of a link) unless the visited object left already.
inline BYTE* GObjList_Begin(GOBJ_LIST* pList)
{
    pList->pCursor = pList->pFirst;
    pList->dwFlags &= ~1u;
    return pList->pCursor;
}
// sub_41D460 (list in eax)
inline BYTE* GObjList_Next(GOBJ_LIST* pList)
{
    if (pList->dwFlags & 1)
        pList->dwFlags &= ~1u;
    else
        pList->pCursor = *(BYTE**)(pList->pCursor + 0x0C);
    return pList->pCursor;
}

// The last object the update reached (written by the objects; 0xC825C4 .. 0xC825CC).
extern DWORD        g_dwLatestUpdatedTID;       // 0xC825C4
extern DWORD        g_dwLatestProcessedMsgID;   // 0xC825C8
extern const char*  g_pszLatestCodename;        // 0xC825CC

// ---------------------------------------------------------------------------------------------
// Provided by the settings part of the game server (globals of the start-up)

extern char         g_szGameDataPath[];         // 0xD6769C
extern WORD         g_wGameServerIndex;         // 0xC82514
extern BYTE*        g_pC82794;                  // 0xC82794 (DWORD +0xC4 gets bit 4)
extern int          g_nC82540;                  // 0xC82540
extern int          g_bDisplayWindowUpdate;     // 0xC82534
extern DWORD        g_dwC82570;                 // 0xC82570
// sub_426B00 (GS6): the value of the setting, NULL without one.
const char* GameConfig_GetValue(const char* pszName);
// sub_4B3960 (GS27) / sub_427050 (GS6): start-up steps after the server index.
void GameInit_4B3960();
void GameInit_427050();
// The two start-up buffers 0xC66A04 (10000000 bytes) and 0xC66A18 (10000 bytes): pointer, two
// positions, capacity.
struct GAME_BUFFER
{
    BYTE*   pData;          // +00
    int     nPos04;         // +04
    int     nPos08;         // +08
    int     nCapacity;      // +0C
};
extern GAME_BUFFER  g_GameBufferLarge;          // 0xC66A04
extern GAME_BUFFER  g_GameBufferSmall;          // 0xC66A18
// 0xD161F4 / 0xD16208 and sub_9757C0 (__stdcall), sub_676490 (in esi).
extern BYTE         g_D161F4[];
extern DWORD        g_dwD16208;
void __stdcall GameInit_9757C0(BYTE* pObject);
void GameInit_676490(BYTE* pObject);
// Counter of the queries (the "DBQuery Count" monitor; summed by the 1 s job).
extern volatile LONG g_lQueryCount;
// sub_41D370 (Game.cpp): every 10 s of the 1 s job.
void Game_StoreQueryCounts();

// ---------------------------------------------------------------------------------------------
// Singletons of later parts (getter in the comment; every getter asserts without the object)

class CPartyManager;            // 0xD6A990 sub_41BAA0
class CFMarketManager;          // 0xD6A954 sub_41BAE0
class CGuildManager;            // 0xD6A994 sub_41BAC0, vf1 Initialize
class CTrainingCampManager;     // 0xD6A99C sub_41CEA0, vf1 Initialize, vf2 Clear
class CSilkmall;                // 0xD6A9E4 sub_41D050
class CFlagWorldManager;        // 0xD6A9F4 sub_41D090
class CBattleArenaManager;      // 0xD6A9FC sub_41D0B0
class CDisplayWindowGame;       // 0xD6A980 sub_41CEC0
class CManager_D6A98C;          // 0xD6A98C sub_41CEE0
class CManager_D6A9A0;          // 0xD6A9A0 sub_41CE80
class CManager_D6A998;          // 0xD6A998 sub_41CE60
class CManager_D6A950;          // 0xD6A950 sub_41BC80 (the overlapped job results)
class CManager_D6A9B0;          // 0xD6A9B0
class CManager_D6A9B4;          // 0xD6A9B4
class CGameAI;                  // 0xD6A96C
class CGuildWarManager;         // 0xD6A988

extern CPartyManager*   g_pPartyManager;        // 0xD6A990
extern CFMarketManager* g_pFMarketManager;      // 0xD6A954
extern CGuildManager*   g_pGuildManager;        // 0xD6A994
extern CManager_D6A950* g_pManager_D6A950;      // 0xD6A950

// sub_41BAA0
inline CPartyManager* GetSingleton_CPartyManager()
{
    if (!g_pPartyManager)
        BSAssertFail();
    return g_pPartyManager;
}

// sub_41BAE0
inline CFMarketManager* GetSingleton_CFMarketManager()
{
    if (!g_pFMarketManager)
        BSAssertFail();
    return g_pFMarketManager;
}

// sub_41BAC0
inline CGuildManager* GetSingleton_CGuildManager()
{
    if (!g_pGuildManager)
        BSAssertFail();
    return g_pGuildManager;
}

extern CManager_D6A9B0* g_pManager_D6A9B0;
extern CManager_D6A9B4* g_pManager_D6A9B4;      // 0xD6A9B4
extern CGameAI*         g_pGameAI;
extern CGuildWarManager* g_pGuildWarManager;    // 0xD6A988
extern CDisplayWindowGame* g_pDisplayWindowGame;        // 0xD6A980
extern CTrainingCampManager* g_pTrainingCampManager;    // 0xD6A99C
extern CSilkmall*       g_pSilkmall;            // 0xD6A9E4
extern CFlagWorldManager* g_pFlagWorldManager;  // 0xD6A9F4
extern CBattleArenaManager* g_pBattleArenaManager;      // 0xD6A9FC
extern CManager_D6A98C* g_pManager_D6A98C;      // 0xD6A98C
extern CManager_D6A9A0* g_pManager_D6A9A0;      // 0xD6A9A0
extern CManager_D6A998* g_pManager_D6A998;      // 0xD6A998
extern CLobby*          g_pLobby;               // 0xD6A900 (GS8)

GAME_SINGLETON_GETTER(CManager_D6A998, GetSingleton_D6A998, g_pManager_D6A998)         // 0x41CE60
GAME_SINGLETON_GETTER(CManager_D6A9A0, GetSingleton_D6A9A0, g_pManager_D6A9A0)         // 0x41CE80
GAME_SINGLETON_GETTER(CTrainingCampManager, GetSingleton_CTrainingCampManager,
                      g_pTrainingCampManager)                                           // 0x41CEA0
GAME_SINGLETON_GETTER(CDisplayWindowGame, GetSingleton_CDisplayWindowGame,
                      g_pDisplayWindowGame)                                             // 0x41CEC0
GAME_SINGLETON_GETTER(CManager_D6A98C, GetSingleton_D6A98C, g_pManager_D6A98C)         // 0x41CEE0
GAME_SINGLETON_GETTER(CSilkmall, GetSingleton_CSilkmall, g_pSilkmall)                  // 0x41D050
GAME_SINGLETON_GETTER(CFlagWorldManager, GetSingleton_CFlagWorldManager,
                      g_pFlagWorldManager)                                              // 0x41D090
GAME_SINGLETON_GETTER(CBattleArenaManager, GetSingleton_CBattleArenaManager,
                      g_pBattleArenaManager)                                            // 0x41D0B0
GAME_SINGLETON_GETTER(CGuildWarManager, GetSingleton_CGuildWarManager,
                      g_pGuildWarManager)                                               // 0x41D2E0
GAME_SINGLETON_GETTER(CManager_D6A9B4, GetSingleton_D6A9B4, g_pManager_D6A9B4)         // 0x41D300

// sub_41BC80
inline CManager_D6A950* GetSingleton_D6A950()
{
    if (!g_pManager_D6A950)
        BSAssertFail();
    return g_pManager_D6A950;
}

// sub_41BC40
inline CGameAI* GetSingleton_CGameAI()
{
    if (!g_pGameAI)
        BSAssertFail();
    return g_pGameAI;
}

// sub_41BC60
inline CLobby* GetSingleton_CLobby()
{
    if (!g_pLobby)
        BSAssertFail();
    return g_pLobby;
}

// sub_41BCA0
inline CGObjFactory* GetSingleton_CGObjFactory()
{
    if (!g_pGObjFactory)
        BSAssertFail();
    return g_pGObjFactory;
}

void GuildManager_Initialize(CGuildManager* pMgr);                  // vf1
void TrainingCampManager_Initialize(CTrainingCampManager* pMgr);    // vf1
void TrainingCampManager_Clear(CTrainingCampManager* pMgr);         // vf2
// sub_644CB0: FALSE when the flag world cannot start.
BOOL FlagWorldManager_Initialize(CFlagWorldManager* pMgr);
// 0x5ECFD0 (a folded "return TRUE"): the overlapped message manager and the battle arena.
BOOL OverlappedMsgManager_Create();
BOOL BattleArenaManager_Initialize(CBattleArenaManager* pMgr);
// sub_6157E0 (in eax), sub_5893E0 (skills), sub_829BE0 (security), sub_57FE70 (quests),
// sub_62E980 (after the game worlds), sub_60C6C0, sub_60C610 (GS80).
void Manager_D6A9B4_Initialize(CManager_D6A9B4* pMgr);
void SkillSystem_Initialize();
void SecurityManager_Initialize();
void QuestManager_Initialize(Quest::CQuestManager* pMgr);
void SiegeFortressMgr_OnGameWorldsCreated();
void GameInit_60C6C0();
void Game_Update60C610();
// The siege fortress manager's vf1 (Initialize): FALSE on failure.
BOOL SiegeFortressMgr_Initialize(CSiegeFortressMgr* pMgr);
// sub_5F5B60: the game world instances (BYTE, 0 on failure).
BYTE GameWorldMgr_Initialize(CGameWorldMgr* pMgr);
// sub_5F7390 (in eax): the 300 ms pass of the game worlds.
void GameWorldMgr_Update(CGameWorldMgr* pMgr);
// The regions of a game world: the object +8 of the world holds them in a map at +0xC.
class CRegion;
const std::map<DWORD, CRegion*>* GameWorld_GetRegions(CGameWorld* pWorld);
int Region_IsActive(CRegion* pRegion);                              // slot 11 (+0x2C)
// sub_54B1D0 / sub_54B300: the AI system.
BOOL GameAI_Initialize();
void GameAI_Update(CGameAI* pAI);
// sub_5B9840: the guild war state to everybody.
void GuildWarManager_Broadcast();
// sub_565C10 (__stdcall).
void __stdcall DisplayWindowGame_Update(CDisplayWindowGame* pWindow);
// GS8: CLobby::_RemoveStalePlayers_wrap (lobby in eax).
void Lobby_RemoveStalePlayers(CLobby* pLobby, float fElapsed);
// STL_tree_EraseSubtree_Proactor_wrap_2 (from CGame::Shutdown): clears a global map of the
// game.
void GameServer_ClearGlobalMap();
// The game's schedule executor (NewSchedule::CScheduleExecutor::TickAllJobs of its object).
void GameSchedule_TickAllJobs();
// loc_580620: the quest scripts' pass (slot 0 of the object 0xC82578).
void QuestManager_Update();
// sub_93B220 is the server body list of the framework (g_pServerBodyList).

// --- the town guard (InitializeGame) --- provided by GS6 / GS19 / GS125
// sub_426760 (name in eax, reference data in esi): the reference object of the code name
// (+0x08 ID, +0x19C, +0x1A0).
const BYTE* GameReferenceData_FindObjByCodeName(CGameReferenceData* pRef,
                                                const std::string& strCodeName);
// The character data the guard is created with (sub_426690 ctor, sub_426440, sub_426570
// dtor). Its size is fixed by GS6.
class CCharData
{
public:
    CCharData();
    ~CCharData();
    void Finish();                              // sub_426440

    BYTE    m_ab[0x30];
};
// CDBConnPool_GetConnAt (0x4077F0, pool in ecx, index in esi), CDBTable::CreateBoundHelper
// (0x9721E0, connection in edi) and the setters sub_426540 / sub_426510 / sub_4264E0 of the
// bound values (helper in eax).
class CDBBoundHelper;
void* ShardDB_GetConnAt(CShardDB* pDB, int nIndex);
CDBBoundHelper* DBTable_CreateBoundHelper(void* pConn);
void DBBoundHelper_Reset(CDBBoundHelper* pHelper);                  // vf5 (+0x14)
void DBBoundHelper_SetRefObjID(CDBBoundHelper* pHelper, DWORD dw);  // sub_426540
void DBBoundHelper_Set426510(CDBBoundHelper* pHelper, DWORD dw);
void DBBoundHelper_Set4264E0(CDBBoundHelper* pHelper, DWORD dw);
// sub_485E70 (GS19, __cdecl): creates the NPC at the place.
CGObjChar* GObjFactory_CreateNPC(DWORD dwPlace, CDBBoundHelper* pHelper, int nZero,
                                 CCharData* pCharData, int nOne);
// sub_426410 (GS6): TRUE when a battle arena kind is enabled in the shard info.
struct sShardInfo;
int ShardInfo_IsBattleArenaEnabled(const sShardInfo* pInfo);
// sub_66F200 (middleman in esi): FALSE on failure.
BOOL ServerEventMiddleman_Initialize(CServerEvent_Middleman* pMgr);
// sub_94EAB0: a monitor value of the server window (record of 0x1C bytes, callback +0x18).
struct GAME_MONITOR
{
    DWORD   adw[6];         // +00
    BYTE    (*pfnRead)(GAME_MONITOR* pMonitor);   // +18 writes the float at +8
};
void ServerMonitor_Register(DWORD dwID, const char* pszName, GAME_MONITOR* pMonitor);
// AgentServer_ReadUserCount: the "DBQuery Count" monitor.
BYTE AgentServer_ReadUserCount(GAME_MONITOR* pMonitor);
// The timing record of a pass (Game.cpp; the slow pass at 0xC669AC). The update and the
// message pass keep the same shape in single globals (0xC669C8 / 0xC669E4, inlined).
struct GAME_TICK_STAT
{
    DWORD   dw00;           // +00 cleared with each new average
    DWORD   dwStartTick;    // +04
    DWORD   dwSum;          // +08
    DWORD   dwCount;        // +0C
    DWORD   dwAverage;      // +10
    DWORD   dwPeriod;       // +14 passes per average (the settings part sets it)
    DWORD   dwAverageCopy;  // +18
};
C_ASSERT(sizeof(GAME_TICK_STAT) == 0x1C);
extern GAME_TICK_STAT g_SlowPassStat;            // 0xC669AC
// GetTickCount_wrap_2 (0x41D3C0, Game.cpp)
void GameTickStat_End(GAME_TICK_STAT* pStat);

// ---------------------------------------------------------------------------------------------
// Provided by the silkmall part (CSilkmall, the singleton 0xD6A9E4): the shop entries the game
// builds from the reference data at the start (sub_411B30 .. sub_411A80 are of this part).

class CSilkmallItem;
class CSilkmallChild;
typedef std::map<DWORD, CSilkmallItem*> SilkmallItemMap;
typedef std::map<DWORD, void*> SilkmallChildMap;
// The members the build uses (the classes have vtables at +0).
struct SILKMALL_VIEW
{
    void*               pVtbl;          // +00
    SilkmallItemMap     mapItem;        // +04 by the WORD +8 of the reference entry
};
struct SILKMALL_ITEM_VIEW
{
    void*                           pVtbl;      // +00
    const BYTE*                     pRef;       // +04 the reference entry
    std::vector<CSilkmallChild*>    vecChild;   // +08
    SilkmallChildMap                mapChild;   // +18 (sub_411AD0)
};
CSilkmallItem* Silkmall_CreateItem(CSilkmall* pMall);                       // vf1
CSilkmallChild* SilkmallItem_CreateChild(CSilkmallItem* pItem);             // vf0
void SilkmallChild_Init(CSilkmallChild* pChild, CSilkmallItem* pItem, DWORD dwID);  // vf2
void SilkmallChild_OnBuilt(CSilkmallChild* pChild);                         // vf3
// The reference entries: the map +0x170 of the reference data (entry: WORD +8 the key,
// DWORD +0x28 skip when set, std::vector<DWORD> +0xAC the IDs of the children).
const std::map<DWORD, const BYTE*>& GameReferenceData_GetSilkmallEntries(CGameReferenceData* pRef);

// ---------------------------------------------------------------------------------------------
// The handlers CGame::OnUnhandledMsg (sub_414260) passes packets to. The register a handler
// takes the packet in is noted where it is not the first argument; the managers are the ones
// the dispatcher fetches before the call.

void GameMsg_416D00(CMsg* pMsg);                                // 0x3122 (GS4)
void GameMsg_644FA0(CFlagWorldManager* pMgr, CMsg* pMsg);       // 0x34B1
void Manager_D6A9B0_OnMsg(CManager_D6A9B0* pMgr, DWORD dwValue, BYTE byValue);  // 0x34BA
void GameMsg_4190C0(CMsg* pMsg);                                // 0x34BB (in edi)
void GameMsg_667760(CBattleArenaManager* pMgr, CMsg* pMsg);     // 0x34D2
void GameMsg_66F3D0(CServerEvent_Middleman* pMgr, CMsg* pMsg);  // 0x34F2
void GameMsg_41B320(CMsg* pMsg);                                // 0x34FE
void GameMsg_41B420(CMsg* pMsg);                                // 0x3542
void GameMsg_5BEB80(CPartyManager* pMgr, CMsg* pMsg);           // 0x3864
void __stdcall GameMsg_5BA170(CMsg* pMsg);                      // 0x3833 (manager 0xD6A98C)
void GameMsg_62EE90(CSiegeFortressMgr* pMgr, CMsg* pMsg);       // 0x385F
void GameMsg_416DB0(CMsg* pMsg);                                // 0x38E9 (GS4)
void GameMsg_5C9BD0(CGuildManager* pMgr, CMsg* pMsg);           // 0x38F5
void GameMsg_5E8140(CManager_D6A9A0* pMgr, CMsg* pMsg);         // 0x3908
void GameMsg_5D7D20(CMsg* pMsg);                                // 0x3B07 (manager 0xD6A998)
void GameMsg_4169D0(CMsg* pMsg);                                // 0x3C01 (GS4)
void GameMsg_416AD0(CMsg* pMsg);                                // 0x3C03 (GS4)
void GameMsg_416BD0(CMsg* pMsg);                                // 0x3C04 (GS4)
void GameMsg_5F7B50(CGameWorldMgr* pMgr, CMsg* pMsg);           // 0x3C15 (manager in ebx)
void GameMsg_5E0190(CTrainingCampManager* pMgr, CMsg* pMsg);    // 0x3C80
void GameMsg_4187C0(CMsg* pMsg);                                // 0x3C90 (GS4)
void GameMsg_4188E0(CMsg* pMsg);                                // 0x3C92 (GS4)
void GameMsg_419390(CMsg* pMsg);                                // 0x3CC3
void GameMsg_419900(CMsg* pMsg);                                // 0x3CDE
void GameMsg_41B220(CMsg* pMsg);                                // 0x3CE8
void GameMsg_648360(CMsg* pMsg);                                // 0x74B7 (flag world, in edi)
void GameMsg_667E60(CMsg* pMsg);                                // 0x74D1 (battle arena, in edi)
void GameMsg_415EB0(CMsg* pMsg);                                // 0x7C00
void GameMsg_4185A0(CMsg* pMsg);                                // 0x7C85 (GS4)
void GameMsg_4186D0(CMsg* pMsg);                                // 0xB11B (GS4)
void GameMsg_645910(CFlagWorldManager* pMgr, CMsg* pMsg);       // 0xB4B0
void __stdcall GameMsg_667B40(CBattleArenaManager* pMgr, CMsg* pMsg);  // 0xB4D0 (msg in eax)
void GameMsg_5F7730(CGameWorldMgr* pMgr, CMsg* pMsg);           // 0xBC10
void GameMsg_419520(CMsg* pMsg);                                // 0xBCDC
void GameMsg_41A9C0(CMsg* pMsg);                                // 0xBCE6
void GameMsg_41B3C0(CMsg* pMsg);                                // 0xBD1B
// sub_46F2D0: the result of an overlapped job (ID, packet) to the manager 0xD6A950.
void OverlappedJob_OnResult(CManager_D6A950* pMgr, DWORD dwJobID, CMsg* pMsg);
// The 0x3167 packet: the entry of the silkmall (sub_865D50 gets the BYTE).
void SilkmallChild_OnMsg(void* pChild, BYTE byValue);
// sub_5F8620: the packet to every player of the game worlds.
void GameWorldMgr_Broadcast(CGameWorldMgr* pMgr, CMsg* pMsg);
// RefData_HashFindAt108: the reference object of the ID (std::string code name at +0x10).
const BYTE* GameReferenceData_FindObj(CGameReferenceData* pRef, DWORD dwRefObjID);
// sub_4F0750 (packet in eax, player in ecx): the 0xAA00 request of the shard manager.
void GObjPC_OnShardMsgAA00(CGObjPC* pPC, CMsg* pMsg);
// sub_435DB0 (the block +0x1FC0 of the player, the name by value): 2 = the sender is blocked.
int GObjPC_CheckMessenger(BYTE* pBlock, std::string strName);
