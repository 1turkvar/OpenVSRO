#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

class CGObjPC;
class CMsg;
class CBattleArenaManager;
class trs_wait_response;

// GObjPC_Party.cpp (part 42): the party requests of a player (answers 0xB060 / 0xB062 / 0xB06C /
// 0xB06D) and the checks CPartyManager asks for. GObjPC_LeaveParty (sub_5144E0) is declared in
// GObjPCProvidedA.h.

// sub_513F90 (player in esi; sub_5143B0): the player may found a party (1 or the error).
WORD GObjPC_CheckPartyMaster(CGObjPC* pPC);
// sub_514010 (inviter in eax, target in esi; sub_5143B0, sub_514560): the target may be invited
// (in a battle arena only into his own team).
WORD GObjPC_CheckPartyInvitee(CGObjPC* pInviter, CGObjPC* pTarget);
// sub_514170 / sub_514260 / sub_5142C0 / sub_514300 (player in esi; CPartyManager sub_5BF4D0 /
// sub_5BF500 / sub_5BF530 / sub_5BF570): the party matching checks: a new entry, the master of
// an entry, an entry, the join of a matching party.
WORD GObjPC_CheckPartyMatchingForm(CGObjPC* pPC);
WORD GObjPC_CheckPartyMatchingMaster(CGObjPC* pPC);
WORD GObjPC_CheckPartyMatchingEntry(CGObjPC* pPC);
WORD GObjPC_CheckPartyMatchingJoin(CGObjPC* pPC);

// Request handlers (__thiscall player, request pushed; the player's message table):
// sub_5143B0: a party with the target is founded (target ID, party type; 0xB060).
void GObjPC_OnPartyCreateReq(CGObjPC* pPC, CMsg* pMsg);
// sub_514560: the target is invited into the party (0xB062).
void GObjPC_OnPartyInviteReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5146D0: the master kicks the member of the JID (no answer).
void GObjPC_OnPartyKickReq(CGObjPC* pPC, CMsg* pMsg);
// sub_514860 / sub_5148B0: two party matching requests handled by the party manager (0xB06C /
// 0xB06D on a refusal).
void GObjPC_OnPartyMatchingReqA(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnPartyMatchingReqB(CGObjPC* pPC, CMsg* pMsg);
// sub_514900: a party matching request relayed to the shard manager (0xBC00 / 0xB06D); a player
// without a party adds his member info when the request's BYTE is 1.
void GObjPC_OnPartyMatchingRelayReq(CGObjPC* pPC, CMsg* pMsg);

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
