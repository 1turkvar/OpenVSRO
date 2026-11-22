#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

class CGObjPC;
class CMsg;
class CBattleArenaManager;
class trs_wait_response;

// GObjPC_Party.cpp (part 42): the party requests of a player (answers 0xB060 / 0xB062 / 0xB06C /
// 0xB06D) and the checks CPartyManager asks for. CGObjPC::LeaveParty (sub_5144E0) is declared in
// GObjPCProvidedA.h.

// ---------------------------------------------------------------------------------------------
// Provided by GS68 (CPartyManager; the callers assert the manager, it is not passed)

// sub_5BE1A0 (JID in ebx, party and mode pushed): the member of the JID leaves the party.
void PartyManager_RemoveMember(DWORD dwJID, void* pParty, int nMode);
// sub_5BE280 (inviter in eax, target and party type pushed): the invitation into a new party.
WORD PartyManager_InviteToNewParty(CGObjPC* pInviter, CGObjPC* pTarget, BYTE byType);
// sub_5BDF50 (__cdecl kind; Provided by chunk 19, trs_sm_partyjob): a message 0x3864 with the
// kind byte written.
CMsg* PartyJob_AllocMsg(BYTE byKind);
// sub_5BE2F0 (inviter in esi, target and party flags pushed): the invitation into the party of
// the inviter.
WORD PartyManager_InviteToParty(CGObjPC* pInviter, CGObjPC* pTarget, BYTE byFlags);
// sub_5BF560 / sub_5BF570 (request in ecx, player in ebx): the party matching requests.
WORD PartyManager_Sub5BF560(CMsg* pMsg, CGObjPC* pPC);
WORD PartyManager_Sub5BF570(CMsg* pMsg, CGObjPC* pPC);

// The battle arena (sub_6675C0 / sub_662290): CBattleArenaManager::FindArena /
// CBattleArenaInfo::GetTeam (BattleArena.h).
