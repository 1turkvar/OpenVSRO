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
// sub_5BB8C0 (text in eax, sender name in ecx, party pushed; CGObjChar::vf382; a function of
// the party, CParty of chunk 18): the party chat to the shard manager: the party job message
// kind 7 {the party ID (+8), the name, the text}. al: the send result; the caller ignores it.
void Party_SendChat(const std::string& strText, const std::string& strName, void* pParty);
// sub_5BDF50 (__cdecl kind; Provided by chunk 19, trs_sm_partyjob): a message 0x3864 with the
// kind byte written.
CMsg* PartyJob_AllocMsg(BYTE byKind);
// sub_5BE2F0 (inviter in esi, target and party flags pushed): the invitation into the party of
// the inviter.
WORD PartyManager_InviteToParty(CGObjPC* pInviter, CGObjPC* pTarget, BYTE byFlags);
// sub_5BF560 / sub_5BF570 (request in ecx, player in ebx): the party matching requests.
WORD PartyManager_Sub5BF560(CMsg* pMsg, CGObjPC* pPC);
WORD PartyManager_Sub5BF570(CMsg* pMsg, CGObjPC* pPC);
// sub_5BF9E0 / sub_5BFA20 / sub_5BFA50 / sub_5BFA90 (job in eax, error pushed; the failure of a
// party job of the query types 10 .. 13, sub_5BEAC0): the error 0xB069 / 0xB06A / 0xB06B /
// 0xB06C to the requester (+0x2C) when he is online; 0xB069 and 0xB06B also clear BYTE 7 of his
// state block when he has no party. eax: not used by the caller (GObjPC_Party.cpp).
void PartyManager_SendJobErrorB069(trs_wait_response* pJob, WORD wError);
void PartyManager_SendJobErrorB06A(trs_wait_response* pJob, WORD wError);
void PartyManager_SendJobErrorB06B(trs_wait_response* pJob, WORD wError);
void PartyManager_SendJobErrorB06C(trs_wait_response* pJob, WORD wError);

// The battle arena (sub_6675C0 / sub_662290): CBattleArenaManager::FindArena /
// CBattleArenaInfo::GetTeam (BattleArena.h).
