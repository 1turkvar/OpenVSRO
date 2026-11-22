#pragma once

#include <winsock2.h>
#include <windows.h>

// FlagWorld.h: leaf functions of the flag world (CFlagWorldManager 0xD6A9F4, its teams and the
// FLAG_WORLD_EVENT_HANDLERS). The classes come with later chunks.

// sub_644910 (flag world in eax, JID pushed; sub_645B70, the flag world handlers): the team
// of the JID in the std::map<DWORD, BYTE> +0x1C of the object (the one whose DWORD +0x90
// FlagWorldTeam_SetHolderJID sets), 0xFF without one. The binary returns al.
BYTE FlagWorld_GetTeamOfJID(void* pWorld, DWORD dwJID);
// sub_644970 (team in eax, JID in ecx; sub_647D40): the DWORD +0x90 of the team (the JID of the
// player that holds the flag, from sub_647D40's checks) is set. Returns the team.
void* FlagWorldTeam_SetHolderJID(void* pTeam, DWORD dwJID);
// sub_645740 (out in eax, team in cl; FLAG_WORLD_EVENT_HANDLERS::OnUpdate_FlagChecker::vf01,
// sub_6454B0): the start position of the team: team 0 (2104, 0, -8), team 1 (-183, 0, 5),
// otherwise (0, 0, 0). Returns pfPos.
float* FlagWorld_GetTeamPosition(float* pfPos, BYTE byTeam);
// sub_645C40 (object in eax, value in edi; sub_645E80): the std::list<DWORD> +0x34 of the
// object holds the value.
BOOL FlagWorld_HasListEntry34(void* pObj, DWORD dwValue);
// sub_645790 (NPC in ecx, player in edx, manager pushed; CGObjChar::WriteAvailableInteractions):
// the flag of the event NPC "NPC_CH_EVENT_KISAENG1" (code name substring) for a player while
// the shard's flag event (sShardInfo +0x98) runs: 1 when the player's JID is in the list +0x34
// of the manager, else 2; 0 otherwise.
class CFlagWorldManager;
class CGObjChar;
BYTE FlagWorldManager_GetKisaengFlag(CGObjChar* pNPC, CGObjChar* pPC, CFlagWorldManager* pMgr);
// sub_645E20 (this in ecx unused, value pushed; sub_645E80): 0x74B0 to the shard manager with
// BYTE 2 and the value (the packet is not checked for NULL). TRUE.
BOOL FlagWorld_SendShardResult74B0(DWORD dwValue);
