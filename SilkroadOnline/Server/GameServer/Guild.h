#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSNet/Msg.h"
#include "ServerCommon/GuildCommon.h"
#include "ServerCommon/InstanceRecords.h"
#include "GameServer/Transaction.h"

// Guild.h: the leaf functions of the game server's guild (CGuild : CGuildCommon, RTTI CGuild,
// vftable 0xAFEAC8, no data of its own; the class comes with its virtuals, chunk 46) and of the
// guild manager (CGuildManager 0xD6A994). The guild of a player is CGObjPC +0x1CBC.
//
// CGuild::~CGuild (0x5C3480) has an empty body: the implicit destructor of the class.

class CGObjPC;
class CGuild;
class CGuildMemberGS;

// ---------------------------------------------------------------------------------------------
// The guild and its record

// sub_5D0E80 (guild in eax): the level of the record, 0 without one (al; with a record the upper
// bits of eax keep the record pointer). Unlike CGuildCommon::GetLevel it checks the record.
BYTE Guild_GetLevel(CGuildCommon* pGuild);
// sub_5D0E90 (guild in eax): the alliance ID of the record, 0 without one.
DWORD Guild_GetAllianceID(CGuild* pGuild);
// sub_5E4390 (owner in eax): the ID (+0x18) of the record at +4, 0 without one. One function for
// the guild, the training camp and the member of AQ_GuildQuery (GuildMember_GetGuildID); the
// game server's copy of Guild_GetID_45E4F0 (CGuildCommon::GetID / CTrainingCampCommon::GetID).
DWORD Guild_GetID(CGuild* pGuild);
DWORD GuildMember_GetGuildID(CGuildMemberGS* pMember);
// sub_5D0CF0 (name in ebx, guild pushed): the member whose name equals the name (case
// insensitive, CompareStringA), NULL for a name shorter than two characters or no such member.
CGuildMember* Guild_FindMemberByName(const char* pszName, CGuildCommon* pGuild);
// sub_5D0E00 (GP cost in eax, attribute in dl, gold cost in ecx; sub_5C7900): the costs of a
// mercenary attribute: 0 -> 500000 gold / 10000 GP, 1 / 2 / 4 / 8 / 0x10 -> 500000 / 50000,
// else 100000000 / 100000000. Returns pdwGP.
DWORD* Guild_GetMercenaryAttrCost(DWORD* pdwGP, BYTE byAttr, DWORD* pdwGold);
// sub_5D0F80 (CharID in eax, guild in ecx, permission in esi; CGObjChar::vf382, the invite /
// kick requests): the member's record has every bit of the permission (Permission +0x54);
// FALSE without the member, asserted FALSE without its record.
BOOL Guild_HasPermission(DWORD dwCharID, CGuildCommon* pGuild, DWORD dwPermission);
// sub_5C36C0 (text in eax, sender name in ecx; guild, type pushed; CGObjChar::vf382): the guild
// (5) / alliance (11) chat to the shard manager: 0x78FE {7, the guild ID, the type, the name,
// the text}. al: the send result; the caller ignores it.
void Guild_SendChat(const std::string& strText, const std::string& strName, CGuildCommon* pGuild,
                    int nType);

// sub_5C6240 (player in ecx, level pushed; sub_5C63D0): the guild may rise from the level
// (1 .. 4): the player's gold (signed 64-bit) is at least the level's gold cost (0x4C31 if not),
// then the guild's GatheredSP at least the level's GP cost (0x4C32 if not); 1 when both hold.
// 2 (asserted) without the player; another level is asserted and gives 1. The guild record is
// read before the level is checked (ax).
WORD Guild_CheckLevelUpCost(CGObjPC* pPC, BYTE byLevel);

// sub_5CFD30 (war in eax, packet in esi, value pushed; CGuild::vf08, sub_5CADE0): ID, the
// value, victory point index, lodged gold, the two guilds and their points. Every caller ignores
// eax (the result of the last CMsg::WriteBytes).
void GuildWarRecord_WriteToMsg(const CInstanceGuildWar* pWar, CMsg* pMsg, DWORD dwValue);
// sub_5D6090 (record in eax, packet pushed; sub_5D1560): time (time_t), name, GP, reason; the
// game server's GuildGPHistory_WriteToMsg without the ID and the guild ID. The caller ignores
// eax.
void GuildGPHistory_WriteToMsgShort(const CInstanceGPHistory* pRecord, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// The members

// GuildMember_GetSiegeAuthority (game server 0x5CFFE0, SR_ShardManager 0x43fc30).
BYTE GuildMember_GetSiegeAuthority(CGuildMember* pMember);
// GuildMember_GetSiegeAuthority_wrap / _wrap_2 / _wrap_3 (0x5CFFB0 / 0x5CFFC0 / 0x5CFFD0, member
// in eax; the siege code 0x633EC0 ..): the siege authority is 1 (commander) / 2 (deputy) / 4.
BOOL GuildMember_IsSiegeCommander(CGuildMember* pMember);
BOOL GuildMember_IsSiegeDeputy(CGuildMember* pMember);
BOOL GuildMember_IsSiegeAuthority4(CGuildMember* pMember);

// sub_5C6080 (__thiscall on the player; sub_4DEF90): the player's entry in his guild forgets the
// player (member +0x10). The caller ignores eax.
void GObjPC_GuildSub5C6080(CGObjPC* pPC);

// ---------------------------------------------------------------------------------------------
// The guild manager

// sub_5C72A0 (player in esi; the 0xB114 request at a guild NPC): 0xB114 {1, the booty of the
// guild}; 2 without a player, 0x4C0D without a guild, 0x4C45 while the booty is 0, else 1.
WORD GuildManager_Sub5C72A0(CGObjPC* pPC);

// The failure answers of sub_5CC8D0 (job in eax / edi, error pushed / in ebx):
//   sub_5CCB20 WaitResponse_SendError<0xB0F1>, sub_5CCAF0 WaitResponse_SendErrorByParam2<0xB0F2,
//   0xB0F4>, sub_5CCD30 <0xB0FC>, sub_5CCD60 <0xB0FD>, sub_5CCD90 <0xB103>, sub_5CCDC0 <0xB104>,
//   sub_5CCDF0 <0xB113>, sub_5CCE20 <0xB115> (Transaction.h);
//   sub_5CCFB0 / sub_5CD260 / sub_5CD2D0 / sub_5CD340: WaitResponse_SendFailure<0xB256 / 0xB258 /
//   0xB259 / 0xB0FF>.
template <WORD wOpcode>
void WaitResponse_SendFailure(trs_wait_response* pJob, WORD wError);

// sub_5CD1E0 / sub_5CD220 (job in eax): the failed alliance crest (un)registration is logged
// with the name of the requester when he is online. The caller ignores eax (al).
void GuildManager_LogCrestRegisterFailed(trs_wait_response* pJob);
void GuildManager_LogCrestUnregisterFailed(trs_wait_response* pJob);
