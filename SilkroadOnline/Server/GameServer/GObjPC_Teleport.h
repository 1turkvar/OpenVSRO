#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjPC;
class CGameWorld;
class CSiegeFortressMgr;
struct RefTeleLink;

// GObjPC_Teleport.cpp: the teleport request 0x705A of a player at a teleport object (answer
// 0xB05A): GObjPC_OnTeleportRequest (sub_4F2B50, GameWorldExtern.h). The kinds of the request:
// 1 back to the town, 2 a link of the teleport (gold, siege, job gates and the instance worlds),
// 3 a point of the spawn description of the object (or the instance world of its first link with
// RunTimeTeleportMethod 1), 5 a return point (BYTE 2 / 3 of the request).

// Part 42 (GObjPC_Teleport.cpp as well):
// sub_513A70 (player in ebx, link pushed; CGObjPC::vf309, sub_4F2B50): the restrictions of the
// link for the player (RestrictBindMethod 0: the first failing one is returned; 1 asserts and
// returns 2); the items of the restrictions 5 are taken from the inventory. 1 when they pass,
// else the error code.
WORD GObjPC_CheckTeleportLink(CGObjPC* pPC, const RefTeleLink* pLink);
class CMsg;
// sub_513590 (__thiscall player; a handler of the message table): the teleport request of a
// player whose target is handled by the shard manager: the world / instance DWORD of the target
// and the JID go with the whole request to the shard manager (0x7CE6 kind 4); errors 0xB05A.
void GObjPC_OnTeleportRelayReq(CGObjPC* pPC, CMsg* pMsg);
// sub_513EA0 (__thiscall player, request unused): the running teleport is cancelled unless its
// target is AJ_TARGET_SLOT183; 0xB05B 6 when the player does not teleport.
void GObjPC_OnTeleportCancelReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS77 / GS86

// GObjPC_GetTeleportPoint (sub_4E0A40): GObjPCState.h (GS34).
// CGameWorld slots 26 (+0x68) and 27 (+0x6C) (GS77): the entry of the player. Slot 27 tells the
// kind (1 a fixed instance, 3 one slot 26 creates, 30 refused) and the instance in *pdwInstance;
// slot 26 creates it (1, 15 when the world is being created, else the entry result).
WORD GameWorld_CreateEntry(CGameWorld* pWorld, CGObjPC* pPC, DWORD* pdwInstance);
BYTE GameWorld_GetEntryKind(CGameWorld* pWorld, CGObjPC* pPC, DWORD* pdwInstance);
// CGameWorld slot 54 (+0xD8) (GS77; sub_513590): the entry the shard manager completes; 1 with
// the instance in *pdwInstance, 15 when the world is being created, else the entry result.
WORD GameWorld_CreateRelayEntry(CGameWorld* pWorld, CGObjPC* pPC, DWORD* pdwInstance);
// sub_635340 (GS86; fortress ID in eax; manager, player, error pushed): the fortress of the ID
// lets the player through its gate (FALSE without the fortress); the error goes to *pwError.
BOOL SiegeFortressMgr_CanPassGate(DWORD dwFortressID, CSiegeFortressMgr* pMgr, CGObjPC* pPC,
                                  WORD* pwError);
