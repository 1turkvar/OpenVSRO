#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjPC;
class CMsg;

// GObjPC_CallUser.cpp (part 43): the party call requests of a player (0xB518 .. 0xB51D): the
// party master calls the party (0x7D1B through the shard manager) or one member (the call user
// manager CCallUserMgr 0xD6A98C), and a called player returns to his saved place. The NPCs
// offer the interactions 38, 39 and 41. The relay of the request 0xB51A to the shard manager
// (sub_51BF10) is GObjPC_RelayRequestB51A (GObjPC_Shard.cpp).

// sub_51BA80 (__thiscall player): an NPC with interaction 38 answers 0xB518 {1}.
void GObjPC_OnCallUserNPCReq(CGObjPC* pPC, CMsg* pMsg);
// sub_51BB70 (__thiscall player): {NPC ID}: the party master (2 members or more) calls the
// party: 0x7C00 / 0x7D1B {position, 15.0} to the shard manager (0xB519 on a refusal: 0x1C33
// no party, 0x1C34 not the master).
void GObjPC_OnPartyCallReq(CGObjPC* pPC, CMsg* pMsg);
// sub_51BD60 (__thiscall player): {JID}: the party master calls the member of the JID (0xB51A
// on a refusal; 0x1C35 the member is in the same world); the log 0xF4.
void GObjPC_OnPartyCallMemberReq(CGObjPC* pPC, CMsg* pMsg);
// sub_51C050 (__thiscall player): {NPC ID}: the player returns to his saved place (0xB51D {1};
// 0x1C36 dead, 0x1C10 with a cart).
void GObjPC_OnReturnToSavedPlaceReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS67

// GetMemberByJID (0x5BC5B0, party in eax, JID pushed): the member of the JID in the party, NULL
// without one (+4 the JID, +0x58 the world / layer DWORD).
void* Party_GetMemberByJID(void* pParty, DWORD dwJID);
// sub_5B9F70 (player in ecx, JID pushed; the call user manager is asserted by the caller): the
// member of the JID is called; FALSE on failure.
BOOL CallUserMgr_Sub5B9F70(CGObjPC* pPC, DWORD dwJID);
