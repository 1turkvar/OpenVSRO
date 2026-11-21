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
typedef int (*SIEGE_NPC_JOB)(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg, CGObjChar* pNPC);
int SiegeFortressMgr_Sub62F4E0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 0
int SiegeFortressMgr_Sub62F640(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 1
int SiegeFortressMgr_Sub62F7C0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 2
int SiegeFortressMgr_Sub632020(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 3
int SiegeFortressMgr_Sub632100(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 4
int SiegeFortressMgr_Sub6322A0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 5
int SiegeFortressMgr_Sub633610(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 6
int SiegeFortressMgr_Sub633910(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 7
int SiegeFortressMgr_Sub633C40(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 8
int SiegeFortressMgr_Sub6341B0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 10
int SiegeFortressMgr_Sub634350(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 11
int SiegeFortressMgr_Sub634950(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 12
int SiegeFortressMgr_Sub6324A0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 13
int SiegeFortressMgr_Sub632660(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 14
int SiegeFortressMgr_Sub632E50(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 15
int SiegeFortressMgr_Sub633170(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 16
int SiegeFortressMgr_Sub632580(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 17
int SiegeFortressMgr_Sub632A50(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 18
int SiegeFortressMgr_Sub632FE0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 19
int SiegeFortressMgr_Sub6333C0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 20
int SiegeFortressMgr_Sub634C90(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 21
int SiegeFortressMgr_Sub634850(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 24
int SiegeFortressMgr_Sub62F940(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 25
int SiegeFortressMgr_Sub62FA80(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 26
int SiegeFortressMgr_Sub62FD50(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 27
int SiegeFortressMgr_Sub62FE70(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 28
int SiegeFortressMgr_Sub6301A0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 29
int SiegeFortressMgr_Sub630450(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 30
int SiegeFortressMgr_Sub630760(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 31
int SiegeFortressMgr_Sub630AC0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);  // 32
// The GM command's kind 21 (the player pushed where the NPC job takes the NPC).
int SiegeFortressMgr_Sub634E30(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               CGObjChar* pNPC);
// The kinds 22 / 23 (no NPC; the game ID of the request pushed).
int SiegeFortressMgr_Sub633EC0(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               DWORD dwGameID);
int SiegeFortressMgr_Sub634020(CSiegeFortressMgr* pMgr, CGObjPC* pPC, CMsg* pMsg,
                               DWORD dwGameID);
// sub_635370 (ID in eax, result in ebx, player in edi, manager pushed): the player may go to
// the fortress of the ID; FALSE with the error in *pwResult.
BOOL SiegeFortressMgr_Sub635370(CSiegeFortressMgr* pMgr, DWORD dwID, WORD* pwResult,
                                CGObjPC* pPC);
// sub_6353A0 (ID in eax, manager pushed; SiegeFortress.cpp): the WORD +0x10 of the fortress of
// the ID, 0 without one (ax; the upper half of eax is that of the fortress pointer).
DWORD SiegeFortressMgr_Sub6353A0(CSiegeFortressMgr* pMgr, DWORD dwID);
