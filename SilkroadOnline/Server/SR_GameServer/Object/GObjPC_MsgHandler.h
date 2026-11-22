#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <utility>
#include <vector>

class CGObjPC;
class CMsg;
class CGuildCommon;
class CGuildMember;
class CSiegeFortressMgr;
class CVoteManager;
struct GUILD_WAR_REQUEST;

// GObjPC_Guild.cpp (part 42): the guild and union requests of a player. The handlers are
// __thiscall on the player with the request pushed (the player's message table); each answers
// its refusals with the opcode in its name (or in the comment).

// The (DWORD, DWORD) list of the request 0x7104 (sub_51C480 makes it with the count).
typedef std::vector<std::pair<DWORD, DWORD> > GuildValuePairVector;

// sub_514B20 (player in eax, out pushed; sub_514CE0): the player may found a guild; a running
// guild penalty (timed job 2 / 1) gives 0x4C3C with its seconds left in *pdwPenalty.
WORD GObjPC_CheckGuildCreate(CGObjPC* pPC, DWORD* pdwPenalty);
// sub_514C40 (target in esi, inviter pushed; sub_514F10): the target may join the guild.
WORD GObjPC_CheckGuildInvitee(CGObjPC* pTarget, CGObjPC* pInviter);

// sub_514CE0: a guild is founded at a guild NPC (the penalty answer {2, 0x4C3C, seconds}; 0xB0F0).
void GObjPC_OnGuildCreateReq(CGObjPC* pPC, CMsg* pMsg);
// sub_514F10: a player is invited into the guild (0xB0F3).
void GObjPC_OnGuildInviteReq(CGObjPC* pPC, CMsg* pMsg);
// sub_515070: the player leaves his guild (0xB0F2; the master gets no answer).
void GObjPC_OnGuildLeaveReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5151D0: a member of the name is kicked (0xB0F4).
void GObjPC_OnGuildKickReq(CGObjPC* pPC, CMsg* pMsg);
// sub_515340: the master disbands the guild (0xB0F1; the checks before the NPC answer 0xB0F4).
void GObjPC_OnGuildDisbandReq(CGObjPC* pPC, CMsg* pMsg);
// sub_516DA0 / sub_516EA0 / sub_5170B0 / sub_517250 / sub_517300 / sub_5173E0 / sub_517600:
// the guild requests answered with 0xB0FA / 0xB0F9 (two names) / 0xB0FB (a target) / 0xB0FD (a
// guild ID) / 0xB103 / 0xB104 (pairs) / 0xB105.
void GObjPC_OnGuildReqB0FA(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB0F9(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB0FB(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB0FD(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB103(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB104(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB105(CGObjPC* pPC, CMsg* pMsg);
// sub_517730: a vote of the guild through the vote manager (0xB107).
void GObjPC_OnGuildVoteReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5178B0 / sub_517980: 0xB250 / 0xB251 at a guild NPC.
void GObjPC_OnGuildReqB250(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB251(CGObjPC* pPC, CMsg* pMsg);
// sub_517A50: the guild storage at a guild NPC for the member that holds the guild lock
// (CGObjNPCNPC::OnAvatarStorageRequest; 0xB252).
void GObjPC_OnGuildStorageReq(CGObjPC* pPC, CMsg* pMsg);
// sub_517B70 / sub_517CC0 / sub_517D60 / sub_517E30: 0xB256 (DWORD, text) / 0xB258 (DWORD) /
// 0xB259 (NPC, BYTE) / 0xB0FF (DWORD, BYTE).
void GObjPC_OnGuildReqB256(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB258(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB259(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB0FF(CGObjPC* pPC, CMsg* pMsg);
// sub_517E90: the guild data at a guild NPC ({1, the guild}; 0xB501).
void GObjPC_OnGuildInfoReq(CGObjPC* pPC, CMsg* pMsg);
// sub_518820: a guild war against the guild of the name (0xB110).
void GObjPC_OnGuildWarReq(CGObjPC* pPC, CMsg* pMsg);
// sub_5189A0 / sub_518A80: 0xB114 / 0xB113 at a guild NPC.
void GObjPC_OnGuildReqB114(CGObjPC* pPC, CMsg* pMsg);
void GObjPC_OnGuildReqB113(CGObjPC* pPC, CMsg* pMsg);

class CGuildManager;
// sub_51DD40 (name in eax, manager in esi; sub_51DE90, sub_5C6B60; part 43): the guild of the
// name in the hash map +0x2C of the guild manager, NULL without one.
void* GuildManager_FindGuildByName(const std::string& strName, CGuildManager* pMgr);

// ---------------------------------------------------------------------------------------------
// Provided by GS69 (CGuildManager 0xD6A994; the callers assert the manager, it is not passed).
// Each is the only callee of its request handler.

// sub_5C5F90 (player in ecx, name in ebx): a new guild of the name.
WORD GuildManager_CreateGuild(CGObjPC* pPC, const std::string* pName);
// sub_5C84B0 (player in ecx, target in eax, guild pushed): the invitation of the target.
WORD GuildManager_Invite(CGObjPC* pPC, CGObjPC* pTarget, CGuildCommon* pGuild);
// sub_5C60B0 (__stdcall player, member, mode): the member leaves (1) or is kicked (2).
WORD GuildManager_RemoveMember(CGObjPC* pPC, CGuildMember* pMember, int nMode);
// sub_5C6870 (player in esi): the guild of the player is disbanded.
WORD GuildManager_Disband(CGObjPC* pPC);
// sub_5C63D0 / sub_5C6AC0 / sub_5C7440 / sub_5C74D0 / sub_5C72A0 / sub_5C7330 (player in a
// register): the NPC requests 0xB0FA / 0xB105 / 0xB250 / 0xB251 / 0xB114 / 0xB113 (sub_5C72A0:
// Guild.cpp).
WORD GuildManager_Sub5C63D0(CGObjPC* pPC);
WORD GuildManager_Sub5C6AC0(CGObjPC* pPC);
WORD GuildManager_Sub5C7440(CGObjPC* pPC);
WORD GuildManager_Sub5C74D0(CGObjPC* pPC);
WORD GuildManager_Sub5C72A0(CGObjPC* pPC);
WORD GuildManager_Sub5C7330(CGObjPC* pPC);
// sub_5C6480 (player in ebx, the two names pushed): 0xB0F9.
WORD GuildManager_Sub5C6480(CGObjPC* pPC, const std::string* pName1, const std::string* pName2);
// sub_5C6550 (__stdcall player, target object ID; Guild.cpp; the caller takes the guild manager
// singleton first, but the function gets no object): the alliance invitation of the target's
// guild (0xB0FB). The player must be alive, the master of a guild of level 2 or more that leads
// its alliance (if any); the target alive, the master of another, non-hostile guild of level 2
// or more without an alliance. Then a wait response of query type 6 (the requester's game ID
// and guild ID) goes to the target: 1, or 3 when it cannot be posted. Error codes otherwise (2
// without a player, 3 without a living target). BUG(GS-2052): the target is not checked to be a
// player.
WORD GuildManager_CheckAllianceInvite(CGObjPC* pPC, DWORD dwTargetID);
// sub_5C67A0 (player in ebx, guild ID pushed): 0xB0FD.
WORD GuildManager_Sub5C67A0(CGObjPC* pPC, DWORD dwGuildID);
// sub_5C6900 (player in edi, value pushed): 0xB103.
WORD GuildManager_Sub5C6900(CGObjPC* pPC, DWORD dwValue);
// sub_5C69F0 (pairs in edi, player pushed): 0xB104.
WORD GuildManager_Sub5C69F0(GuildValuePairVector* pPairs, CGObjPC* pPC);
// sub_5C7560 (text in ebx; player, value): 0xB256.
WORD GuildManager_Sub5C7560(const std::string* pText, CGObjPC* pPC, DWORD dwValue);
// sub_5C7880 (value in edi, player in esi): 0xB258.
WORD GuildManager_Sub5C7880(DWORD dwValue, CGObjPC* pPC);
// sub_5C7900 (value in bl, player in esi): 0xB259.
WORD GuildManager_Sub5C7900(BYTE byValue, CGObjPC* pPC);
// sub_5C7BB0 (BYTE in bl; player, DWORD pushed): 0xB0FF.
WORD GuildManager_Sub5C7BB0(BYTE byValue, CGObjPC* pPC, DWORD dwValue);
// sub_5C6B60 (guild name in ecx; player, request pushed): the guild war request.
WORD GuildManager_RequestWar(const std::string* pGuildName, CGObjPC* pPC,
                             const GUILD_WAR_REQUEST* pRequest);

// Provided by GS71 (the guild of the game server, CGuildCommon)

// sub_5D0F80 (CharID in eax, guild in ecx, permission in esi; Guild.cpp, declared in Guild.h
// too): the member has every bit of the permission.
BOOL Guild_HasPermission(DWORD dwCharID, CGuildCommon* pGuild, DWORD dwPermission);
// sub_5D0CF0 (name in ebx, guild pushed): the member of the name, NULL without one (Guild.cpp).
CGuildMember* Guild_FindMemberByName(const char* pszName, CGuildCommon* pGuild);
// sub_5D1560 (guild in eax, packet pushed): the guild data into the packet.
void Guild_WriteInfo(CGuildCommon* pGuild, CMsg* pMsg);

// Provided by GS74 / GS86

// sub_5E7EA0: CVoteManager::Vote (Vote.h).
// sub_635470 (manager in eax, guild ID in ebx): the guild may change its members while a siege
// runs.
// CSiegeFortressMgr::Sub635470 (SiegeFortress.h).
