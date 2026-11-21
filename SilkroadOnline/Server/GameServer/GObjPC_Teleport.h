#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjPC;
class CGameWorld;
class CSiegeFortressMgr;
struct RefTeleLink;

// GObjPC_Teleport.cpp: the teleport request 0x705A of a player at a teleport object (answer
// 0xB05A): GObjPC_OnInstanceTeleport (sub_4F2B50, GameWorldExtern.h). The kinds of the request:
// 1 back to the town, 2 a link of the teleport (gold, siege, job gates and the instance worlds),
// 3 a point of the spawn description of the object (or the instance world of its first link with
// RunTimeTeleportMethod 1), 5 a return point (BYTE 2 / 3 of the request).

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS42 / GS77 / GS86

// sub_4E0A40 (GS34; record in edi, region in esi; position, world pushed): the point of a
// teleport record (asserted).
void GObjPC_GetTeleportPoint(const void* pTeleport, WORD* pwRegion, float* pPos, WORD* pwWorld);
// sub_513A70 (GS42; player in ebx, link pushed; CGObjPC::vf309): the restrictions of the link
// for the player; 1 when they pass, else the error code.
WORD GObjPC_CheckTeleportLink(CGObjPC* pPC, const RefTeleLink* pLink);
// CGameWorld slots 26 (+0x68) and 27 (+0x6C) (GS77): the entry of the player. Slot 27 tells the
// kind (1 a fixed instance, 3 one slot 26 creates, 30 refused) and the instance in *pdwInstance;
// slot 26 creates it (1, 15 when the world is being created, else the entry result).
WORD GameWorld_CreateEntry(CGameWorld* pWorld, CGObjPC* pPC, DWORD* pdwInstance);
BYTE GameWorld_GetEntryKind(CGameWorld* pWorld, CGObjPC* pPC, DWORD* pdwInstance);
// sub_635340 (GS86; fortress ID in eax; manager, player, error pushed): the fortress of the ID
// lets the player through its gate (FALSE without the fortress); the error goes to *pwError.
BOOL SiegeFortressMgr_CanPassGate(DWORD dwFortressID, CSiegeFortressMgr* pMgr, CGObjPC* pPC,
                                  WORD* pwError);
