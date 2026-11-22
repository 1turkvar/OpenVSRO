#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>

#include "BSLib/BSDebug.h"
#include "GameServer/GObj.h"

// The global singletons of SR_GameServer and the calls the main process, the application object
// and the jobs of the first part make into classes of later parts. Each block says which part
// owns the declarations; that part replaces them with the real class (keeping the names used
// here or renaming the callers).

class CMsg;
class CTask;
struct SERVER_BODY;
struct SERVER_CORD;
class CGame;
class CGObjPC;
class LobbyEntry;
class CGObjFactory;
class CMap;
class CGameWorldMgr;
class CSiegeFortressMgr;
class CServerEvent_Middleman;
class COpenMarketMgr;
class CShardDB;
class CCgiCallForMuiltiFarmMgr;
class CGameReferenceData;
namespace Quest { class CQuestManager; }

// ---------------------------------------------------------------------------------------------
// The singleton pointers (set by the constructors of the static objects, cleared by their
// destructors) and the getters of the first part. Every getter asserts when there is no object.

extern CGame*                       g_pGame;                    // 0xD6A8E8 (GS3, CGame::ctor)
extern CGObjFactory*                g_pGObjFactory;             // 0xD6A960 (GS20)
extern CMap*                        g_pMap;                     // 0xD6A968 (GS46)
extern Quest::CQuestManager*        g_pQuestManager;            // 0xD6A984 (GS59)
extern CGameWorldMgr*               g_pGameWorldMgr;            // 0xD6A9A4 (GS76)
extern CSiegeFortressMgr*           g_pSiegeFortressMgr;        // 0xD6A9EC (GS85)
extern CServerEvent_Middleman*      g_pServerEventMiddleman;    // 0xD6AA00 (GS96)
extern CCgiCallForMuiltiFarmMgr*    g_pCgiCallForMuiltiFarmMgr; // 0xD6AA04 (GS103)
extern CGameReferenceData*          g_pGameReferenceData;       // 0xD6AA14 (GS121, 0x7158f0)
extern COpenMarketMgr*              g_pOpenMarketMgr;           // 0xD6A958 (GS17)

// The shape of every singleton getter of the game server (one small function per pointer in
// the binary): assert when there is no object, then return the pointer.
#define GAME_SINGLETON_GETTER(TYPE, FUNC, POINTER)  \
    inline TYPE* FUNC()                             \
    {                                               \
        if (!POINTER)                               \
            BSAssertFail();                         \
        return POINTER;                             \
    }

// sub_401D10
inline CGame* GetSingleton_CGame()
{
    if (!g_pGame)
        BSAssertFail();
    return g_pGame;
}

// sub_401D70
inline Quest::CQuestManager* GetSingleton_CQuestManager()
{
    if (!g_pQuestManager)
        BSAssertFail();
    return g_pQuestManager;
}

// sub_4039D0
inline CGameWorldMgr* GetSingleton_CGameWorldMgr()
{
    if (!g_pGameWorldMgr)
        BSAssertFail();
    return g_pGameWorldMgr;
}

// sub_4039F0
inline CMap* GetSingleton_CMap()
{
    if (!g_pMap)
        BSAssertFail();
    return g_pMap;
}

// sub_403B50
inline CSiegeFortressMgr* GetSingleton_CSiegeFortressMgr()
{
    if (!g_pSiegeFortressMgr)
        BSAssertFail();
    return g_pSiegeFortressMgr;
}

// sub_403B70
inline CServerEvent_Middleman* GetSingleton_CServerEventMiddleman()
{
    if (!g_pServerEventMiddleman)
        BSAssertFail();
    return g_pServerEventMiddleman;
}

// sub_404CA0
inline CGameReferenceData* GetSingleton_CGameReferenceData()
{
    if (!g_pGameReferenceData)
        BSAssertFail();
    return g_pGameReferenceData;
}

// sub_401D50 is GetSingleton_CShardDB of ServerCommon/ShardDB.h (the same code as
// SR_ShardManager's 0x401c10); g_pShardDB is the database object 0x730120 (GS125).

// ---------------------------------------------------------------------------------------------
// CGame (GS3 / GS4, Game.h: Game_Initialize, Game_Update, Game_OnUnhandledMsg,
// Game_OnGameServerUp / Down are inline calls of the class there)

// CGame::EnterWorld (0x417240, GameWorld.cpp): the player of the lobby entry enters the game
// world; FALSE on failure.
BOOL Game_EnterWorld(CGame* pGame, LobbyEntry* pEntry);
// sub_416F80 (GameCord.cpp): a cord to a peer closed.
void Game_OnCordClosed(CGame* pGame, SERVER_BODY* pPeer);
// sub_416E90 (GameCord.cpp): a cord to a peer was established ("Connected to ShardManager"
// sets g_dwShardManagerSession).
void MainProcess_OnCordEstablished(SERVER_CORD* pCord, SERVER_BODY* pPeer);

// ---------------------------------------------------------------------------------------------
// Provided by GS19 / GS41 (MainProcess_SendToShardManager: GS7)

// sub_430990 (GameNet.cpp): sends the message to the shard manager session and releases it;
// without a session it is logged and only marked read (GS-120). eax: see GameNet.cpp.
int MainProcess_SendToShardManager(CMsg* pMsg);
// sub_485DC0 (GObj.cpp): the player with the JID (the map of CGame + 0x2290), NULL when there is
// none.
CGObjPC* Game_FindPCByJID(DWORD dwJID);
// sub_485DF0 (GObj.cpp): the player with the CharID (the map of CGame + 0x229C), NULL when there is
// none.
CGObjPC* Game_FindPCByCharID(DWORD dwCharID);
// sub_485D90 (GObj.cpp): the object with the ID (CGame::FindObject after asserting g_pGame), NULL
// when there is none.
CGObjChar* Game_FindObjectByID(DWORD dwID);
// sub_50EF70 (GS41): logs the player out of the world (bSave 0 from the 0x7804 request).
void GObjPC_Logout(CGObjPC* pPC, BOOL bSave);
// sub_50EFF0 (GObjPC_Msg.cpp): the 0x7005 logout request (answer 0xB005).
void GObjPC_OnLogoutReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Defined by GS34 / GS36 (CGObjPC). The virtual slots of the calls are in the comments; the
// owner turns them into the class's virtuals.

// slot 158 (+0x278)
inline CMsg* GObjPC_AllocClientMsg(CGObjPC* pPC, WORD wOpcode)
{
    return GObj_Cast(pPC)->AllocMsgForPeer(wOpcode);
}
// slot 159 (+0x27C)
inline void GObjPC_SendClientMsg(CGObjPC* pPC, CMsg* pMsg)
{
    GObj_Cast(pPC)->SendMsgToPeer(pMsg);
}
// slot 5 (+0x14): GOBJ_POSITION (GObj.h).
// The entry point of a game world (slot 50 of CGameWorld): region and position, packed.
#pragma pack(push, 2)
struct GOBJ_ENTRY_POINT
{
    WORD    wRegionID;      // +0
    float   afPos[3];       // +2
};
#pragma pack(pop)
inline const GOBJ_POSITION* GObjPC_GetPosition(CGObjPC* pPC, GOBJ_POSITION* pBuffer)
{
    return GObj_Cast(pPC)->GetWorldID(pBuffer);
}
// slot 2 (+0x08)
inline DWORD GObjPC_GetJID(CGObjPC* pPC)
{
    return GObj_Cast(pPC)->GetJID();
}
// slot 59 (+0xEC)
inline const char* GObjPC_GetName(CGObjPC* pPC)
{
    return GObj_Cast(pPC)->GetCharName();
}
// slot 224 (+0x380)
inline DWORD GObjPC_GetCharID(CGObjPC* pPC)
{
    return (DWORD)GObj_Cast(pPC)->GetID64();
}
// Slot 224 returns a 64-bit value (edx:eax); GObjPC_GetCharID is its low DWORD. Callers that
// test or compare all 64 bits in the original use this one.
inline __int64 GObjPC_GetCharID64(CGObjPC* pPC)
{
    return GObj_Cast(pPC)->GetID64();
}
// The DWORD at +0x2300 written by the 0x6903 packet: CGObjPC::m_dw2300 (GObjPC.h).
// sub_4DEE90: the WORD of the 0x7803 request.
void GObjPC_SetEnterGameValue(CGObjPC* pPC, WORD wValue);
// sub_4E08A0 (the player in ebx): the saved return point (region, position, world), region 0
// without one.
void GObjPC_GetReturnPoint(CGObjPC* pPC, WORD* pwRegion, float* pPos, DWORD* pdwWorld);
// sub_4E0410: moves the player to the position.
void GObjPC_SetPosition(const float* pPos, WORD wRegion, DWORD dwWorld, CGObjPC* pPC);
// sub_4E3BB0 / sub_4E3EB0: the steps of the world entry.
void GObjPC_PrepareEnterWorld(CGObjPC* pPC);
void GObjPC_SendEnterWorldData(CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 (CGObjChar, the base of the players, monsters and NPCs): the calls of
// AJStateChanger. Slots in the comments.

class CGObjChar;
// slot 5
inline const GOBJ_POSITION* GObjChar_GetPosition(CGObjChar* pChar, GOBJ_POSITION* pBuffer)
{
    return GObj_Cast(pChar)->GetWorldID(pBuffer);
}
// slot 7 (+0x1C), 1
inline int GObjChar_IsPC(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->IsPC();
}
// slot 64 (+0x100, GetBodyMode)
inline BYTE GObjChar_GetBodyMode(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetBodyMode();
}
// slot 124 (+0x1F0)
inline void GObjChar_SetLifeState(CGObjChar* pChar, BYTE byValue, BYTE byFF, float f)
{
    GObj_Cast(pChar)->SetLifeState(byValue, byFF, f);
}
void GObjChar_SetMotionState(CGObjChar* pChar, BYTE byValue, BYTE byFF, float f);  // +0x55C
// slot 198 (+0x318)
inline void GObjChar_SetBodyMode(CGObjChar* pChar, BYTE byValue, BYTE byFF, float f, DWORD dw)
{
    GObj_Cast(pChar)->SetBodyMode(byValue, byFF, f, dw);
}
void GObjChar_SetAsyncQueryPending(CGObjChar* pChar, BYTE byValue);     // +0x558
// slot 183 (+0x2DC)
inline void GObjChar_LeaveWorldReq(CGObjChar* pChar)
{
    GObj_Cast(pChar)->LeaveWorldReq();
}
// slot 222 (+0x378): moves the character (world / region, region, position, 2).
inline void GObjChar_MoveTo(CGObjChar* pChar, DWORD* pdwWorldRegion, WORD wRegionID, float x,
                            float y, float z, int nMode)
{
    GObj_Cast(pChar)->MoveTo(pdwWorldRegion, wRegionID, x, y, z, nMode);
}
// The state block of a player (+0x30): BYTE +4 (1: dead), +6, +7, DWORD +8.
BYTE* GObjChar_GetStateBlock(CGObjChar* pChar);
// +0x84 WORD region, +0x88 position: the place the character was created at.
WORD GObjChar_GetHomeRegion(CGObjChar* pChar);
const float* GObjChar_GetHomePos(CGObjChar* pChar);
// sub_4DF290 / sub_4E0130 / sub_4E01C0: the return points (the last two FALSE without one).
// sub_4E0130 / sub_4E01C0: character in ecx, region in edx, position in eax, world pushed
// (ret 4); the WORD / 3 floats of the record +0xCC / +0xD0 / +0xEE (B: +0xDC / +0xE0 / +0xF0).
void GObjChar_ReturnToTown(CGObjChar* pChar, int nZero);
BOOL GObjChar_GetReturnPointA(CGObjChar* pChar, WORD* pwRegion, float* pPos, WORD* pwWorld);
BOOL GObjChar_GetReturnPointB(CGObjChar* pChar, WORD* pwRegion, float* pPos, WORD* pwWorld);
// sub_4E0B20 / sub_4E0B50 / sub_4E0C10 / sub_4E0C60 / sub_4F0C90
// sub_4E0B50: character in eax, dwData in edi (freed when the teleport state equals b2 and dw
// is 5), the other four pushed (ret 0x10).
void GObjChar_4E0B20(CGObjChar* pChar, BYTE byValue);
void GObjChar_4E0B50(CGObjChar* pChar, DWORD dwData, BYTE b2, BYTE b3, float f, DWORD dw);
void GObjChar_4E0C10(CGObjChar* pChar, BYTE byValue);
void GObjChar_4E0C60(CGObjChar* pChar, BYTE byValue);
void GObjChar_4F0C90(CGObjChar* pChar);

// ---------------------------------------------------------------------------------------------
// Provided by GS76 / GS85 / GS96 / GS46 / GS17

// sub_5F6DF0: asks the shard manager for the game worlds (0x7C10) when connected.
void GameWorldMgr_RequestGameWorlds();
// sub_5F6B80: the game world with the ID, NULL when there is none.
class CGameWorld;
CGameWorld* GameWorldMgr_FindWorld(CGameWorldMgr* pMgr, WORD wWorldID);
// sub_5F88F0 / sub_5F8920 / sub_5F85A0: the region checks of the login position.
BOOL GameWorldMgr_IsSiegeWorld(CGameWorldMgr* pMgr, WORD wGameWorldID);
// sub_5F8920 also returns the fortress ID of the world (CGItemExpendable::vf330).
DWORD GameWorldMgr_OnLoginInSiegeWorld(CGameWorldMgr* pMgr, WORD wGameWorldID);
// sub_5F85A0 takes the world ID in ax and reads only its low WORD.
BOOL GameWorldMgr_CanReturnTo(CGameWorldMgr* pMgr, DWORD dwWorldID);
// CGameWorld slots 20 (+0x50) and 50 (+0xC8).
WORD GameWorld_CheckEnter(CGameWorld* pWorld, CGObjPC* pPC, WORD wRegionID);
int GameWorld_GetEntryPoint(CGameWorld* pWorld, CGObjPC* pPC, WORD* pwWorldID,
                            GOBJ_ENTRY_POINT* pPoint);
// sub_62EB50 / sub_62EB80 / sub_62EBB0 (SiegeFortress.cpp; the manager is only asserted by the
// callers): the shard information's siege flags (+0x25 the siege runs, +0x24 the request
// period, +0x26 the tax period) are 1.
BOOL SiegeFortressMgr_IsSiegeRunning(CSiegeFortressMgr* pMgr);
BOOL SiegeFortressMgr_IsRequestPeriod(CSiegeFortressMgr* pMgr);
BOOL SiegeFortressMgr_IsTaxPeriod(CSiegeFortressMgr* pMgr);
// SendServerEventDataForEnterGame / SendServerEventRemainRewardTimeForEnterGame
void SendServerEventDataForEnterGame(CServerEvent_Middleman* pMgr, CGObjPC* pPC);
void SendServerEventRemainRewardTimeForEnterGame(CServerEvent_Middleman* pMgr, CGObjPC* pPC);
// sub_530910 (Map.cpp): a game server of the shard is up (1) or down (0); the regions of world
// 1 it serves get the state; their count.
int Map_SetGameServerOnline(WORD wBodyID, BOOL bOnline);
// sub_489A10 / sub_580AD0: the custom dump and the quest script reset of the server window.
void GObjFactory_Dump(CGObjFactory* pFactory);
int QuestManager_ResetScripts(Quest::CQuestManager* pMgr);
// sub_565220: CDisplayWindow (0x9D8 bytes, the game server's view of the server window).
// DisplayWindow_New: new CDisplayWindow (CDisplayWindow::ctor), as the frame window's view.
namespace ServerFramework { class CServerChildWindowBase; }
ServerFramework::CServerChildWindowBase* DisplayWindow_New();
void DisplayWindow_Create(ServerFramework::CServerChildWindowBase* pWindow, HINSTANCE hInstance,
                          HWND hParent);

// sub_6A1060 (GS103, STL_string_AssignCStr_48C6B0): the base URL of the billing pages.
void CgiCallForMuiltiFarmMgr_SetBaseURL(CCgiCallForMuiltiFarmMgr* pMgr, const char* pszURL);

// ---------------------------------------------------------------------------------------------
// Provided by GS121 (the reference data object g_pGameReferenceData)

// The map at +4 of the object: region ID -> region data (looked up with MapFindValue, the
// instance sub_404CC0).
struct RefRegionData;
typedef std::map<DWORD, RefRegionData*> RefRegionDataMap;
RefRegionDataMap& GameReferenceData_GetRegionMap(CGameReferenceData* pRef);

// ---------------------------------------------------------------------------------------------
// Provided by GS125 (the database object g_pShardDB)

// sub_731540 / sub_731630 / sub_7389F0 / CShardDB::Disconnect
BOOL GameDB_Connect(const char* pszConString, const char* pszLogConString, CShardDB* pDB);
BOOL GameDB_LoadReferenceData(CShardDB* pDB);
BOOL GameDB_SetupInstanceDataAccess(CShardDB* pDB);
void GameDB_Disconnect(CShardDB* pDB);

// ---------------------------------------------------------------------------------------------
// The game server's copy of Util_StrCmpNoCase (0x41C0B0 as SR_ShardManager's, ShardData.cpp;
// the second string in esi): 0 when the strings are equal ignoring case.
int Util_StrCmpNoCase(const char* psz1, const char* psz2);
