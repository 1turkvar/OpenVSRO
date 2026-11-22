#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;
class CGObjPC;
class CMsg;
class CSiegeFortressMgr;

// GObjPC_Siege.cpp (part 43): the fortress war requests of a player. The NPC request 0x705E
// (answer 0xB05E) picks one of the jobs of the siege fortress manager (g_pSiegeFortressMgr
// 0xD6A9EC) by its kind byte; the teleport request 0xB05D moves the player to a structure of a
// fortress.

// sub_519E60 (__thiscall player, request pushed): {NPC game ID, kind, ...}: the NPC must offer
// the interaction of the kind (23 .. 27, 31, 40; not for the kinds 22 / 23, which take the
// game ID itself); a refusal is answered {kind, 2, WORD error} (3 interaction, 5 kind).
void GObjPC_OnSiegeNPCReq(CGObjPC* pPC, CMsg* pMsg);
// sub_51A4F0 (player in eax, kind in cl, request in esi; the GM command 32): the jobs 10, 11, 12
// and 21 of the manager without an NPC; 0 for the other kinds.
int GObjPC_RunSiegeGMJob(CGObjPC* pPC, CMsg* pMsg, BYTE byKind);
// sub_51A5B0 (__thiscall player, request pushed): {DWORD}: the player is moved to a random
// structure of the fortress (timed job 2 / 5 of 600 seconds); 0xB05D {2, WORD error} on a
// refusal (3 no fortress, 2 no structure, 0x7C09 the world, 0x7C08 the timed job runs, or the
// result of the manager's check).
void GObjPC_OnFortressTeleportReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS85 / GS86 (CSiegeFortressMgr)

// The jobs of the NPC request (the kind in the comment). They are called with the manager
// pushed, the request in eax / ecx / edx, the player in ebx / edi / pushed and the NPC in ecx /
// pushed as each needs them; the rewrite passes all four (pNPC: the NPC of the request; the GM
// command passes NULL, or the player for sub_634E30).
// SIEGE_NPC_JOB (the member function pointer of a job): SiegeFortress.h.
// CSiegeFortressMgr::Sub62F4E0 (SiegeFortress.h).
// CSiegeFortressMgr::Sub62F640 (SiegeFortress.h).
// CSiegeFortressMgr::Sub62F7C0 (SiegeFortress.h).
// CSiegeFortressMgr::Sub632020 (SiegeFortress.h).
// CSiegeFortressMgr::Sub632100 (SiegeFortress.h).
// CSiegeFortressMgr::Sub6322A0 (SiegeFortress.h).
// CSiegeFortressMgr::Sub633610 (SiegeFortress.h).
// CSiegeFortressMgr::Sub633910 (SiegeFortress.h).
// CSiegeFortressMgr::Sub633C40 (SiegeFortress.h).
// CSiegeFortressMgr::Sub6341B0 (SiegeFortress.h).
// CSiegeFortressMgr::Sub634350 (SiegeFortress.h).
// CSiegeFortressMgr::Sub634950 (SiegeFortress.h).
// CSiegeFortressMgr::Sub6324A0 (SiegeFortress.h).
// CSiegeFortressMgr::Sub632660 (SiegeFortress.h).
// CSiegeFortressMgr::Sub632E50 (SiegeFortress.h).
// CSiegeFortressMgr::Sub633170 (SiegeFortress.h).
// CSiegeFortressMgr::Sub632580 (SiegeFortress.h).
// CSiegeFortressMgr::Sub632A50 (SiegeFortress.h).
// CSiegeFortressMgr::Sub632FE0 (SiegeFortress.h).
// CSiegeFortressMgr::Sub6333C0 (SiegeFortress.h).
// CSiegeFortressMgr::Sub634C90 (SiegeFortress.h).
// CSiegeFortressMgr::Sub634850 (SiegeFortress.h).
// CSiegeFortressMgr::Sub62F940 (SiegeFortress.h).
// CSiegeFortressMgr::Sub62FA80 (SiegeFortress.h).
// CSiegeFortressMgr::Sub62FD50 (SiegeFortress.h).
// CSiegeFortressMgr::Sub62FE70 (SiegeFortress.h).
// CSiegeFortressMgr::Sub6301A0 (SiegeFortress.h).
// CSiegeFortressMgr::Sub630450 (SiegeFortress.h).
// CSiegeFortressMgr::Sub630760 (SiegeFortress.h).
// CSiegeFortressMgr::Sub630AC0 (SiegeFortress.h).
// The GM command's kind 21 (the player pushed where the NPC job takes the NPC).
// CSiegeFortressMgr::Sub634E30 (SiegeFortress.h).
// The kinds 22 / 23 (no NPC; the game ID of the request pushed).
// CSiegeFortressMgr::Sub633EC0 (SiegeFortress.h).
// CSiegeFortressMgr::Sub634020 (SiegeFortress.h).
// sub_635370 (ID in eax, result in ebx, player in edi, manager pushed): the player may go to
// the fortress of the ID; FALSE with the error in *pwResult.
// CSiegeFortressMgr::Sub635370 (SiegeFortress.h).
// sub_6353A0 (ID in eax, manager pushed; SiegeFortress.cpp): the WORD +0x10 of the fortress of
// the ID, 0 without one (ax; the upper half of eax is that of the fortress pointer).
// CSiegeFortressMgr::Sub6353A0 (SiegeFortress.h).
