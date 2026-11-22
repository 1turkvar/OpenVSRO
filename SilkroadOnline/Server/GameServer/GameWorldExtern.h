#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <string>

#include "GameServer/GameServerExtern.h"
#include "GameServer/GameConfig.h"

// The calls the fourth part of the game (the cords, the world entry and exit, the shard
// manager's notices and the instance gates: GameCord.cpp, GameWorld.cpp, GameMsg4.cpp,
// GameInstance.cpp, GameGM.cpp) makes into classes of later parts. Each block names the owner,
// which replaces the declarations with its class. Virtual slots are in the comments.

class CMsg;
class CGObj;
class CGObjPC;
class CGObjChar;
class CGItem;
class CLobby;
class CGameWorld;
class CGameWorldMgr;
class CGuildManager;
class CGameReferenceData;
class CShardDB;
class CSiegeFortressMgr;
class CGObjFactory;

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 / GS41 (CGObj, CGObjChar, CGObjPC)

// slot 157 (+0x274): called with (-1, 0) for every player when a server cord closes.
inline void GObjPC_BackupData(CGObjPC* pPC, int nMinusOne, int nZero)
{
    GObj_Cast(pPC)->BackupData(nMinusOne, nZero);
}
// sub_4DF050 (player in ecx, 4 pushed): closes the connection of the player (reason 4 when
// the shard manager or the agent server is gone).
void GObjPC_Disconnect(CGObjPC* pPC, int nReason);
// sub_4E00A0 (player in eax): the ID of the agent server the player is connected through.
WORD GObjPC_GetAgentServerID(CGObjPC* pPC);
// slot 7 (+0x1C) of an object: 1 for a player (the save queries).
inline int GObj_IsPC(CGObj* pObj)
{
    return GObj_Cast(pObj)->IsPC();
}
// slot 320 (+0x500): appends the save queries of the player to the list (-1, 0).
void GObjPC_CollectSaveQueries(CGObjPC* pPC, std::list<std::string>* pList, int nMinusOne,
                               int nZero);
// slot 181 (+0x2D4): the event handlers of the object (CEventHandlers, GObj.h); sub_63D190
// fires the event (0, 1, argument).
class CEventArg;
inline CEventHandlers* GObj_GetEventHandler(CGObj* pObj)
{
    return GObj_Cast(pObj)->GetEventHandlers();
}
inline void GObjEventHandler_Fire(CEventHandlers* pHandlers, int nKind, int nEvent,
                                  CEventArg* pArg)
{
    pHandlers->Fire(nKind, nEvent, pArg);
}
// slot 60 (+0xF0): the second name of the player (the map +0x2268), "" without one.
inline const char* GObjPC_GetName2(CGObjPC* pPC)
{
    return GObj_Cast(pPC)->GetNickName();
}
// slot 335 (+0x53C): 1 for a player of the +0x22A8 map; sub_59AC40 on its block +0xA30.
int GObjPC_IsGM(CGObjPC* pPC);
void GObjPC_59AC40(BYTE* pBlock);
// sub_4DF6B0 (__stdcall): the last step of the world entry.
void __stdcall GObjPC_OnEnteredWorld(CGObjPC* pPC);
// The place of an object (+0x7C): GOBJ_PLACE (GObj.h).
inline GOBJ_PLACE& GObj_Place(CGObj* pObj)
{
    return *(GOBJ_PLACE*)((BYTE*)pObj + 0x7C);
}
// slot 172 (+0x2B0): the object enters the world (world / region DWORD, the place twice by
// value, the float of sub_48B840, the flag of the lobby entry); FALSE on failure.
inline BOOL GObj_EnterWorld(CGObj* pObj, DWORD dwWorldRegion, GOBJ_PLACE place,
                            GOBJ_PLACE place2, float f, DWORD dwFlag)
{
    return GObj_Cast(pObj)->EnterWorld(dwWorldRegion, place, place2, f, dwFlag);
}
// slot 391 (+0x61C): ActivatePC; FALSE on failure.
BOOL GObjPC_Activate(CGObjPC* pPC);
// sub_48B840 (player in esi): CGObjMobile::GetMoveAngle (defined in GObjMobile.cpp); the angle
// goes to slot 172.
float GObjPC_PrepareWorldEntry(CGObjPC* pPC);
// slot 124 (+0x1F0) of any object (2 or 3, 0xFF, a time in seconds): the object is told to
// leave (GObjChar_SetLifeState of GameServerExtern.h is the same slot).
inline void GObj_SetLifeState(CGObj* pObj, BYTE byValue, BYTE byFF, float f)
{
    GObj_Cast(pObj)->SetLifeState(byValue, byFF, f);
}
// The item data of an object (+0x34, then +0x18) and its float +0x84.
inline const BYTE* GObj_Field34_18(CGObj* pObj)
{
    return *(const BYTE**)(*(BYTE**)((BYTE*)pObj + 0x34) + 0x18);
}
// slot 6 (+0x18, no argument): 1 for a character (sub_418110, FillCharLog / FillItemLog);
// slot 309 (+0x4D4) of a character (sub_418110).
inline int GObj_IsChar(CGObj* pObj)
{
    return GObj_Cast(pObj)->IsChar();
}
int GObjChar_UseTeleport(CGObjChar* pChar, const BYTE* pRef, DWORD dwValue);
// slot 256 (+0x400) / slot 233 (+0x3A4) of the objects of list B (sub_418380).
inline int GObj_IsEventZone(CGObj* pObj)
{
    return GObj_Cast(pObj)->IsEventZone();
}
inline int GObj_GetEventZoneID(CGObj* pObj)
{
    return GObj_Cast(pObj)->GetEventZoneID();
}
// slot 58 (+0xE8): the code name of the object (NULL without one).
inline const char* GObj_GetCodeName(CGObj* pObj)
{
    return GObj_Cast(pObj)->GetCodeName();
}

// ---------------------------------------------------------------------------------------------
// Provided by GS85 / GS76 / GS20 and the instance part (0xD6A9A8)

// sub_6351F0 (manager in eax): a server cord closed.
void SiegeFortressMgr_OnServerClosed(CSiegeFortressMgr* pMgr);
// sub_62EDF0 (manager in eax, the WORD in ebx): 0 when the fortress is not taken.
int SiegeFortressMgr_62EDF0(CSiegeFortressMgr* pMgr, DWORD dwFortressID);
// The game world instance manager (0xD6A9A8, getter sub_41D070).
class CGameWorldInstanceMgr;
extern CGameWorldInstanceMgr* g_pGameWorldInstanceMgr;     // 0xD6A9A8
GAME_SINGLETON_GETTER(CGameWorldInstanceMgr, GetSingleton_CGameWorldInstanceMgr,
                      g_pGameWorldInstanceMgr)                                          // 0x41D070
// sub_411CC0 (manager in eax): clears the instances (the shard manager is gone).
void GameWorldInstanceMgr_Clear(CGameWorldInstanceMgr* pMgr);
// sub_5F7360 (player in eax): the player leaves the game worlds.
void GameWorldMgr_OnPCLeave(CGObjPC* pPC);
// sub_489FC0 (factory, object): the object goes back to the factory; returns its ID, 0 when
// it was not an object of the factory.
DWORD GObjFactory_Release(CGObjFactory* pFactory, CGObj* pObj);
// sub_5BF150 (party manager, the party ID, player): the player joins the party of the entry.
class CPartyManager;
void PartyManager_RejoinParty(CPartyManager* pMgr, DWORD dwPartyID, CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// Provided by GS121 (the reference data) / GS125 (the database)

// sub_425CD0 (map +0xD0 in eax; GameRefData.cpp): the reference entry of the ID, NULL without one.
const BYTE* GameReferenceData_Find0D0(CGameReferenceData* pRef, DWORD dwID);
// sub_431590 (region in eax; GameRefData.cpp): of the entries of the map +0xB8 whose region
// (pointer +20, not 0) is a field region and whose reference object (+30) is a structure
// (TypeID 1-4), the one nearest to the region in region steps (the first of equal ones); NULL
// when there is none.
const BYTE* GameReferenceData_FindNearestStruct(const WORD* pRegion);
// sub_51D260 (__stdcall; sub_51A5B0, CGameWorld_Siege::vf36, sub_601400, sub_601C90;
// GameRefData.cpp): a random one of the entries of the map +0xB8 whose reference object is a
// structure of the fortress kind: mode 1 TypeID 1-4-1-1 with the WORD +0x48 equal to wValue
// (for wValue 1 also the fortress ID of the object's code name equal to dwFortressID), mode 2
// TypeID 1-4-1-2 with the WORD +0x48 equal to wValue. NULL without one; another mode asserts.
const BYTE* GameReferenceData_PickFortressStruct(CGameReferenceData* pRef, WORD wValue,
                                                 BYTE byMode, DWORD dwFortressID);
// sub_51D0B0 (reference data in eax, name pushed; GameRefData.cpp): the entry of the name in the
// map +0xA98 of the configuration values (name -> record: value +0x40, type +0x5C), NULL
// without one.
const BYTE* GameReferenceData_FindConfig(CGameReferenceData* pRef, const std::string& strName);
// sub_51CF70 (__stdcall name by value, out; GameRefData.cpp): the INT32 value of the
// configuration entry of the name into *pnValue; a missing entry asserts twice, another type
// once; FALSE then.
BOOL GameReferenceData_GetConfigIntStr(std::string strName, int* pnValue);
// sub_51CEC0 (name in edx, out pushed; sub_51A960, sub_60C6C0, sub_60E450, sub_60E690,
// sub_60E890): the same for a C string.
BOOL GameReferenceData_GetConfigInt(const char* pszName, int* pnValue);
// sub_9724C0 (connection, 0, query, 0, 0): runs the query; bit 1 up: an error.
DWORD DBConn_ExecDirect(void* pConn, int nZero, const char* pszQuery, int nZero2, int nZero3);
void* ShardDB_GetQueryConn(CShardDB* pDB);                              // +8 of the object
// sub_7312F0 (name in ecx, database pushed, a result string in edx): 1 when the name is
// taken.
int ShardDB_IsNameTaken(const std::string* pName, CShardDB* pDB, std::string* pResult);

// ---------------------------------------------------------------------------------------------
// The handlers of the shard manager's packets (GameMsg4.cpp)

// sub_485E20 (GObj.cpp, __cdecl): the player with the name, NULL when there is none.
CGObjPC* Game_FindPCByName(const char* pszName);
// sub_4E4580 (player in eax; 0, the second DWORD, the first DWORD of the 0x7C85 packet).
void GObjPC_4E4580(CGObjPC* pPC, int nZero, DWORD dwSecond, DWORD dwFirst);
// The CCmdSrcNet of a player (+0x188).
class CCmdSrcNet;
inline CCmdSrcNet* GObjPC_GetCmdSource(CGObjPC* pPC)
{
    return *(CCmdSrcNet**)((BYTE*)pPC + 0x188);
}
// slot 145 (+0x244, 0x20000) / slot 72 (+0x120): the 0x7030 relay is dropped when one is set.
inline int GObjPC_QB_IsBlocked(CGObjPC* pPC, DWORD dwFlag)
{
    return GObj_Cast(pPC)->QB_IsBlocked(dwFlag);
}
inline BYTE GObjPC_GetTeleportState(CGObjPC* pPC)
{
    return GObj_Cast(pPC)->GetTeleportState();
}
// slot 73 (+0x124): the BYTE of the 0x7D1B answer (the level).
inline BYTE GObjPC_GetLevel(CGObjPC* pPC)
{
    return GObj_Cast(pPC)->GetLevel();
}
// The state block of a player (+0x30): BYTE +6, +7 (cleared by 0x706D), +0xD.
inline BYTE* GObjPC_StateBlock(CGObjPC* pPC)
{
    return *(BYTE**)((BYTE*)pPC + 0x30);
}
// +0x128 (its +0x10 block, BYTE +2 == 1) and +0x1CBC (BYTE +0x44) of a player: the checks of the
// instance entry.
inline BOOL GObjPC_IsInSpecialState128(CGObjPC* pPC)
{
    BYTE* p = *(BYTE**)((BYTE*)pPC + 0x128);
    return p && (*(BYTE**)(p + 0x10))[2] == 1;
}
inline BOOL GObjPC_IsBusy1CBC(CGObjPC* pPC)
{
    BYTE* p = *(BYTE**)((BYTE*)pPC + 0x1CBC);
    return p && p[0x44];
}
// sub_411560 (slot 374 then sub_411440): 1 when the character holds an entry of the kind for
// the reference ID; sub_4115A0: that entry (vf4 +0x10: its time, vf5 +0x14: its instance).
int GObjChar_HasEntry(CGObjPC* pPC, int nKind, DWORD dwRefID);
class CGObjCharEntry;
CGObjCharEntry* GObjChar_FindEntry12(CGObjPC* pPC, DWORD dwRefID);
__time32_t GObjCharEntry_GetTime(CGObjCharEntry* pEntry);                  // vf4
DWORD GObjCharEntry_GetInstanceID(CGObjCharEntry* pEntry);                 // vf5
// sub_425E10 (world ID, reference data): the reference ID of the game world (0 without one);
// sub_425E30: the reference entry of the game world (its DWORD +8 is the ID). GameRefData.cpp.
DWORD GameReferenceData_GetWorldRefID(WORD wWorldID, CGameReferenceData* pRef);
const BYTE* GameReferenceData_FindWorld(CGameReferenceData* pRef, WORD wWorldID);
// j_STL_vector_Xran_128 (world, instance ID): the instance (DWORD +0x70: its ID), NULL when
// there is none. The world's +4 holds its reference (WORD +0x24: the level limit, BYTE +0x20).
void* GameWorld_GetInstance(CGameWorld* pWorld, WORD wInstanceID);
inline const BYTE* GameWorld_GetRef(CGameWorld* pWorld)
{
    return *(const BYTE**)((BYTE*)pWorld + 4);
}
// sub_5F9950 (world manager asserted by the caller): the error code of an entry result.
void GameWorldMgr_ToErrorCode(WORD* pwError, const DWORD* pdwResult);
// slot 25 (+0x64) of a game world: the packet to the players of an instance.
void GameWorld_SendToInstance(CGameWorld* pWorld, DWORD dwInstanceID, CMsg* pMsg);
// sub_5F6BF0 (code name, world manager; GameWorldMgr.cpp): the game world template of the code
// name; its +4 is
// the reference (WORD +0 the world ID), its +8 the regions.
CGameWorld* GameWorldMgr_FindByCodeName(const std::string& strCodeName, CGameWorldMgr* pMgr);
// sub_631FE0 (ID in eax, BYTE in bl, manager pushed) / sub_631FB0 (ID in eax, manager and name
// pushed): the 0x3542 notices of the siege.
void SiegeFortressMgr_631FE0(CSiegeFortressMgr* pMgr, DWORD dwID, BYTE byValue);
void SiegeFortressMgr_631FB0(CSiegeFortressMgr* pMgr, DWORD dwID, const std::string* pName);
// sub_5B97B0 (block, 0 / 1, manager 0xD6A988): the association reputation values; FALSE on
// failure.
struct ASSOCIATION_REPUTATION
{
    BYTE    ab[9];          // +00
    BYTE    ab09[3];        // +09
    DWORD   dw0C;           // +0C
    DWORD   dw10;           // +10
};
C_ASSERT(sizeof(ASSOCIATION_REPUTATION) == 0x14);
class CGuildWarManager;
BOOL GuildWarManager_SetReputation(ASSOCIATION_REPUTATION* pBlock, int nIndex,
                                   CGuildWarManager* pMgr);
// sub_5B9750 (block in eax, index in dl, manager in ecx): the reverse copy (GuildWarManager.cpp).
BOOL GuildWarManager_GetReputation(ASSOCIATION_REPUTATION* pOut, BYTE byIndex,
                                   CGuildWarManager* pMgr);
// The suspected users (0xD6A964, CUserMsgDumpMgr, UserMsgDumpMgr.h): sub_5273C0 registers,
// sub_527420 unregisters the JID.
class CUserMsgDumpMgr;
typedef CUserMsgDumpMgr CSuspectUserManager;
extern CSuspectUserManager* g_pSuspectUserManager;        // 0xD6A964
GAME_SINGLETON_GETTER(CSuspectUserManager, GetSingleton_CSuspectUserManager,
                      g_pSuspectUserManager)                                            // 0x41D0D0
void SuspectUserManager_Register(CSuspectUserManager* pMgr, DWORD dwJID);
void SuspectUserManager_Unregister(CSuspectUserManager* pMgr, DWORD dwJID);
// sub_676AA0 (the jump target of sub_41B320): the 0x34FE packet.
void ServerEvent_OnMsg34FE(CMsg* pMsg);
// The value of the exp event: g_fExpRatio / g_fExpRatio2 (0xC82518 / 0xC8251C), GameConfig.h.

// ---------------------------------------------------------------------------------------------
// The instance handlers (GameInstance.cpp)

// sub_4E7250 (opcode in ecx, player in esi, error pushed): the failure answer to the client.
void GObjPC_SendError(CGObjPC* pPC, WORD wOpcode, WORD wError);
// sub_4F2B50 (__stdcall): the teleport request 0x705A of a player (answer 0xB05A).
void __stdcall GObjPC_OnTeleportRequest(CGObjPC* pPC, CMsg* pMsg);
// sub_411660 (GS59; region in ax, the region map +8 of a world in ecx): the region (its +0xC
// must be set), NULL when there is none.
const BYTE* GameWorld_FindRegion(void* pRegions, WORD wRegionID);
// 0xCC387C: vf11 (+0x2C, ResolveCellAndHeight in the log of CGObj slot 172) fills the DWORD +0
// of the place; FALSE when it cannot. Slot 12: GameObjIDAllocator_ResolveMove (GObj.h).
class CGameObjIDAllocator;
extern CGameObjIDAllocator* g_pCC387C;
BOOL GameObjIDAllocator_Assign(CGameObjIDAllocator* pAlloc, GOBJ_PLACE* pPlace, int nZero);
// sub_5F6EB0 (place in eax; world manager, world / instance, owner, reference object, argument
// 6, AI, angle, radius, flags, argument 11, result pointer, float, bNotify; GameWorldMgr.cpp):
// spawns the object at a random place within fRadius (fitted to the map); without an owner and
// argument 6 both places must get a cell. A refused move keeps the given place only with flags
// & 0x0F or a COS of TypeID 1-2-3-3 / 4; a collision with a result pointer sets it to 1. The
// world (slot 6) creates the object; a unique monster with bNotify 1 is announced to the shard
// manager (0x7808: 0x300C, 0x0C05, the reference ID, region, position). Two monsters are
// traced in the log. The new object, NULL on failure.
void* GameWorldMgr_SpawnMonster(GOBJ_PLACE* pPlace, CGameWorldMgr* pMgr, DWORD dwWorldRegion,
                                int nZero, const BYTE* pRefObj, int nZero2, int nZero3, float f1,
                                float f2, BYTE byThree, int nZero4, int nZero5, float f3,
                                int nOne);

// ---------------------------------------------------------------------------------------------
// The GM commands (GameGM.cpp)

// sub_513F20 (GObjPC_Shard.cpp; text, player): the GM command log of the player.
void GObjPC_LogGMCommand(const std::string* pText, CGObjPC* pPC);
// The +0x128 block of a character: its +0x10 points to the data whose std::string +0x30 the
// 0x780B "find player" answer shows.
inline const std::string* GObjChar_GetBlock128Name(CGObjPC* pPC, BOOL* pbFound)
{
    BYTE* p = *(BYTE**)((BYTE*)pPC + 0x128);
    *pbFound = p != NULL;
    if (!p)
        return NULL;
    return (const std::string*)(*(BYTE**)(p + 0x10) + 0x30);
}
// sub_411600 (manager in ecx, ID pushed; the find of CTrainingCampMgrCommon::FindCamp): the
// guild of the ID; sub_5C35E0 (guild in eax, position in ebx; world / instance and region
// pushed) recalls its members; sub_5D0E60 (guild in eax, string in ecx): its name.
class CGuild;
CGuild* GuildManager_FindGuild(CGuildManager* pMgr, DWORD dwGuildID);
void Guild_Recall(CGuild* pGuild, const float* pPos, DWORD* pdwWorldRegion, WORD wRegionID);
void Guild_GetName(CGuild* pGuild, std::string* pName);
