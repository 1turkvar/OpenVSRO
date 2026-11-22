#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/SiegeFortressCommon.h"    // CSiegeFortressMgr (g_pSiegeFortressMgr)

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

// ---------------------------------------------------------------------------------------------
// Provided by GS19 / GS41 (CMainProcess::SendToShardManager: GS7)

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
    Vector3 vPos;           // +2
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

const Vector3* GObjChar_GetHomePos(CGObjChar* pChar);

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

// The game world manager (sub_5F6DF0 RequestGameWorlds, sub_5F6B80 FindWorld, sub_5F88F0
// IsSiegeWorld, sub_5F8920 OnLoginInSiegeWorld, sub_5F85A0 CanReturnTo): CGameWorldMgr,
// GameWorldMgr.h.
class CGameWorld;

namespace ServerFramework { class CServerChildWindowBase; }

// sub_565220: CDisplayWindow (0x9D8 bytes, the game server's view of the server window).
// DisplayWindow_New: new CDisplayWindow (CDisplayWindow::ctor), as the frame window's view.
ServerFramework::CServerChildWindowBase* DisplayWindow_New();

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

// sub_731630 / CShardDB::Disconnect (sub_731540 is CShardDB::Connect, built with SR_GAMESERVER;
// sub_7389F0 is CShardDB::RegisterInstanceTables).
BOOL GameDB_LoadReferenceData(CShardDB* pDB);

void GameDB_Disconnect(CShardDB* pDB);

// ---------------------------------------------------------------------------------------------
// The game server's copy of Util_StrCmpNoCase (0x41C0B0 as SR_ShardManager's, ShardData.cpp;
// the second string in esi): 0 when the strings are equal ignoring case.
int Util_StrCmpNoCase(const char* psz1, const char* psz2);


