#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "GameServer/GameServerExtern.h"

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

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS36 / GS41 (CGObj, CGObjChar, CGObjPC)

// slot 157 (+0x274): called with (-1, 0) for every player when a server cord closes.
void GObjPC_Slot157(CGObjPC* pPC, int nMinusOne, int nZero);
// sub_4DF050 (player in ecx, 4 pushed): closes the connection of the player (reason 4 when
// the shard manager or the agent server is gone).
void GObjPC_Disconnect(CGObjPC* pPC, int nReason);
// sub_4E00A0 (player in eax): the ID of the agent server the player is connected through.
WORD GObjPC_GetAgentServerID(CGObjPC* pPC);
// slot 7 (+0x1C) of an object: 1 for a player (the save queries).
int GObj_IsPC(CGObj* pObj);
// slot 320 (+0x500): appends the save queries of the player to the list (-1, 0).
void GObjPC_CollectSaveQueries(CGObjPC* pPC, std::list<std::string>* pList, int nMinusOne,
                               int nZero);
// slot 181 (+0x2D4): the object leaves the world (before the event and the factory).
void GObj_OnLeaveWorld(CGObj* pObj);
// slot 60 (+0xF0): the second name of the player (the map +0x2268), "" without one.
const char* GObjPC_GetName2(CGObjPC* pPC);
// slot 335 (+0x53C): 1 for a player of the +0x22A8 map; sub_59AC40 on its block +0xA30.
int GObjPC_Slot335(CGObjPC* pPC);
void GObjPC_59AC40(BYTE* pBlock);
// sub_4DF6B0 (__stdcall): the last step of the world entry.
void __stdcall GObjPC_OnEnteredWorld(CGObjPC* pPC);
// slot 172 (+0x2B0): the object enters the world at the place; FALSE on failure.
struct GOBJ_PLACE;
BOOL GObj_EnterWorld(CGObj* pObj, DWORD dwWorldRegion, const GOBJ_PLACE* pPlace, BYTE byFlag);
// slot 391 (+0x61C): ActivatePC; FALSE on failure.
BOOL GObjPC_Activate(CGObjPC* pPC);
// sub_48B840 (player in ecx): the step before the world entry.
void GObjPC_48B840(CGObjPC* pPC);
// slot 124 (+0x1F0) of a character (2 or 3, 0xFF, a time in seconds).
void GObjChar_Slot124(CGObjChar* pChar, BYTE byValue, BYTE byFF, float f);
// slot 6 (+0x18), slot 309 (+0x4D4) of a character (sub_418110).
int GObjChar_Slot6(CGObjChar* pChar, DWORD dwValue);
int GObjChar_Slot309(CGObjChar* pChar, const BYTE* pRef, DWORD dwValue);
// slot 256 (+0x400) / slot 233 (+0x3A4) of the objects of list B (sub_418380).
int GObj_Slot256(CGObj* pObj);
int GObj_Slot233(CGObj* pObj);
// slot 58 (+0xE8): the code name of the object (NULL without one).
const char* GObj_GetCodeName(CGObj* pObj);

// ---------------------------------------------------------------------------------------------
// Provided by GS8 (CLobby, g_pLobby 0xD6A900)

CLobbyEntry* Lobby_Find(CLobby* pLobby, DWORD dwJID);                       // sub_4024B0
// sub_437BC0: the player left the game world (lobby, PC object); the result is returned by
// CGame::OnPCDisconnected.
int Lobby_OnPCLeftWorld(CLobby* pLobby, CGObjPC* pPC);
// sub_437FC0: the users of the agent server that disconnected.
void Lobby_OnAgentServerClosed(CLobby* pLobby, WORD wAgentServerID);
// sub_437110: the BYTE the world entry passes on (the lobby entry in the argument).
BYTE LobbyEntry_GetEnterFlag(CLobbyEntry* pEntry);

// ---------------------------------------------------------------------------------------------
// Provided by GS85 / GS76 / GS20 and the instance part (0xD6A9A8)

// sub_6351F0 (manager in eax): a server cord closed.
void SiegeFortressMgr_OnServerClosed(CSiegeFortressMgr* pMgr);
// sub_62EDF0 (manager in eax, the WORD in ebx): 0 when the fortress is not taken.
int SiegeFortressMgr_62EDF0(CSiegeFortressMgr* pMgr, DWORD dwFortressID);
// The game world instance manager (0xD6A9A8, getter sub_41D070).
class CGameWorldInstanceMgr;
extern CGameWorldInstanceMgr* g_pGameWorldInstanceMgr;     // 0xD6A9A8
CGameWorldInstanceMgr* GetSingleton_CGameWorldInstanceMgr();    // sub_41D070
// sub_411CC0 (manager in eax): clears the instances (the shard manager is gone).
void GameWorldInstanceMgr_Clear(CGameWorldInstanceMgr* pMgr);
// sub_5F7360 (player in eax): the player leaves the game worlds.
void GameWorldMgr_OnPCLeave(CGObjPC* pPC);
// sub_489FC0 (factory, object): the object goes back to the factory; returns its ID, 0 when
// it was not an object of the factory.
DWORD GObjFactory_Release(CGObjFactory* pFactory, CGObj* pObj);
// sub_63D190 (0, 1, argument): the object event of the removal.
class CEventArg;
void GameEvent_Fire(int nZero, int nOne, CEventArg* pArg);
// sub_5BF150 (party manager, the party ID, player): the player joins the party of the entry.
class CPartyManager;
void PartyManager_RejoinParty(CPartyManager* pMgr, DWORD dwPartyID, CGObjPC* pPC);
// sub_466F90 (0, player, 9, 0, 0) of the manager 0xD6A94C.
extern void* g_pD6A94C;
void Manager_D6A94C_466F90(int nZero, CGObjPC* pPC, int nNine, int nZero2, int nZero3);

// ---------------------------------------------------------------------------------------------
// Provided by GS121 (the reference data) / GS125 (the database)

// sub_425CD0 (map +0xD0 in eax): the reference entry of the ID.
const BYTE* GameReferenceData_Find0D0(CGameReferenceData* pRef, DWORD dwID);
// sub_9724C0 (connection, 0, query, 0, 0): runs the query; bit 1 up: an error.
DWORD DBConn_ExecDirect(void* pConn, int nZero, const char* pszQuery, int nZero2, int nZero3);
void* ShardDB_GetQueryConn(CShardDB* pDB);                              // +8 of the object
// sub_7312F0 (name in ecx, database pushed, a result string in edx): 1 when the name is
// taken.
int ShardDB_IsNameTaken(const std::string* pName, CShardDB* pDB, std::string* pResult);
