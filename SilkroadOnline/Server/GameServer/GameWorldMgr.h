#pragma once

#include <winsock2.h>
#include <windows.h>

#include <string>

// GameWorldMgr.h: the leaf functions of the game server's game world manager (CGameWorldMgr,
// static object 0xD0B380, g_pGameWorldMgr 0xD6A9A4, vftable 0xB00570; the class comes with a
// later chunk) and of its box office (CBoxOffice at +0x38, the wickets CWicket).
//
// The layout these functions use (sub_5F5950, the static constructor): +0x04 std::map (world ID
// -> game world; sub_5F6B80 / sub_5F7390), +0x10 stdext::hash_map (code name -> game world),
// +0x38 CBoxOffice, +0x48 std::map (world ID -> ...).
//
// The destructors with an empty body are the implicit ones of their classes: CGameWorld_Chins
// (0x5EF040, base CGameWorld::~CGameWorld 0x5EB410) and the event handlers of the battle arena,
// flag and Roc front worlds (base ServerFramework::CTrigger::~CTrigger). Slot 16 of the derived
// worlds (0x5EE990) is a jump to CGameWorld::vf16.

class CGameWorld;
class CGameWorldMgr;
class CBoxOffice;
class CWicket;
struct GOBJ_PLACE;

// sub_5F6BF0 (code name in eax, manager in esi): the game world template of the code name in
// the hash map +0x10, NULL without one; its +4 is the reference (WORD +0 the world ID), its +8
// the regions.
CGameWorld* GameWorldMgr_FindByCodeName(const std::string& strCodeName, CGameWorldMgr* pMgr);
// sub_5F6C40 (world ID in ax, manager in ecx; sub_669F70): the world ID is a key of the map
// +0x48.
BOOL GameWorldMgr_HasWorld48(CGameWorldMgr* pMgr, WORD wWorldID);
// sub_5F8F90 (manager in ecx, key pointer in edx; sub_60A7F0, sub_6232C0): slot 6 of the box
// office +0x38 with the key and 0; its result.
void* GameWorldMgr_Sub5F8F90(CGameWorldMgr* pMgr, const DWORD* pdwKey);

// sub_5F6B80 (world ID in ax, manager in ecx): GameWorldMgr_FindWorld (GameServerExtern.h).
// sub_5F6C90: GameWorldMgr_Sub5F6C90 (GItemExpendableUse.h). sub_5F7390: GameWorldMgr_Update
// (GameExtern.h). Their world slots (Provided by the chunk of CGameWorld): slot 16 (+0x40) the
// 300 ms pass, slot 30 (+0x78) a world the item may not be used in.
void GameWorld_Update(CGameWorld* pWorld);
BOOL GameWorld_Slot30(CGameWorld* pWorld);
// Slot 6 (+0x18; GameWorldMgr_SpawnMonster, sub_5F6EB0): a new object of the reference object in
// the world at the place (world / region, owner, reference, argument 6, AI, the place, the
// angle, the flags, argument 11, the float); NULL on failure.
void* GameWorld_SpawnObject(CGameWorld* pWorld, DWORD dwWorldRegion, int nOwner,
                            const BYTE* pRefObj, int nArg6, int nAI, GOBJ_PLACE* pPlace,
                            float fAngle, DWORD dwFlags, int nArg11, float f3);

// sub_5F8A20 (manager in esi, world key pushed; sub_61D540): 0 unless the world of the key is a
// siege world (GameWorldMgr_IsSiegeWorld 1); its slot 45 (asserted to exist; 0 without it).
DWORD GameWorldMgr_GetSiegeWorldSlot45(CGameWorldMgr* pMgr, DWORD dwWorldKey);
// Slot 45 (+0xB4) of a game world (CGameWorld_Siege: 0x601C80, a folded DWORD getter; Provided
// by the chunk of CGameWorld).
DWORD GameWorld_Slot45(CGameWorld* pWorld);

// CBoxOffice::vf06 (0x6030B0) Provided by chunk 47 (the virtual call of sub_5F8F90).
void* BoxOffice_vf06(CBoxOffice* pBoxOffice, const DWORD* pdwKey, int nZero);

// sub_5ECFB0 (wicket in eax; sub_419900, sub_5F80B0, sub_67A820 ..): the object +8 of the wicket
// is set and its WORD +8 (the folded getter 0x53BFA0) is the index of this game server
// (0xC82514).
BOOL Wicket_IsOnThisServer(CWicket* pWicket);
