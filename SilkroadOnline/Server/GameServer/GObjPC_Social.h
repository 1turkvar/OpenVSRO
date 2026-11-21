#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_Social.cpp: the party, guild, training camp, trade and murder (PK) helpers of CGObjPC
// (0x4E6590, 0x4E7310, 0x4EA050 .. 0x4EB6B0). The helpers other parts already call are declared
// where those parts declared them (TradeMgr.h, GObjChar.h, GObj.h, AQCharData.h, GObjNPC.h,
// GItem.h, GItemExpendable.h, GObjCOS_Summoned.h, GCharAbnormalStatusMgr.h, GameExtern.h).

class CGObj;
class CGObjChar;
class CGObjPC;
class CAlliance;
class CGuildManager;
class CGuildMember;
class CFlagWorldManager;
class CBattleArenaManager;
class transaction;
struct GOBJ_PLACE;

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Social.cpp, not declared elsewhere yet

// sub_4E7310 (job in esi): starts the transaction in the overlapped job manager (0xD6A950,
// asserted); when it does not start, its slot 3 gets the error 2 and the result is FALSE.
BOOL Trs_Start(transaction* pJob);
// sub_4EA260 (party in eax, player in ecx): the party (+0x1CB8); byte 7 of the state block is
// 2 with a party, 0 without.
void GObjPC_SetParty(void* pParty, CGObjPC* pPC);
// sub_4EA290 (guild in ecx, player in esi): the guild (+0x1CBC); a changed guild ID goes into
// GuildID of the record (the update flag of the table asserted, no dirty bit) and slot 323
// gets 0x10.
void GObjPC_SetGuild(void* pGuild, CGObjPC* pPC);
// sub_4EA2F0 (__thiscall; CGObjPC::vf391, the guild parts): the guild of the player (0x30FF) to
// the region; nothing without a guild.
void GObjPC_SendGuildInfo(CGObjPC* pPC);
// sub_4EA590 (__thiscall): the player is the master of his guild (CGuildCommon::IsMemberMaster),
// 0 without a guild.
BOOL GObjPC_IsGuildMaster(CGObjPC* pPC);
// sub_4EA5C0 (__thiscall): the player is the master (+0x0C) of his party.
BOOL GObjPC_IsPartyMaster(CGObjPC* pPC);
// sub_4EA5F0 (player in eax): the ID of the training camp (+0x1CCC), 0 without one.
DWORD GObjPC_GetTrainingCampID(CGObjPC* pPC);
// sub_4EA600 (player in esi): HonorPoint of the player's training camp member record, 0
// without a camp or a member.
DWORD GObjPC_GetHonorPoint(CGObjPC* pPC);
// sub_4EA690 (player in eax): sub_4FDC70 of the COS manager (void there: the original returns
// what it leaves in eax, 0 here; no caller reads it).
int GObjPC_Sub4EA690(CGObjPC* pPC);
// sub_4EB390 (character in esi, other player pushed): the character is a player and the guild
// of the other is hostile to his guild (CGuildCommon slot 7 of the other's guild).
BOOL GObjPC_IsHostileGuild(CGObjChar* pChar, CGObjPC* pOther);
// sub_4EB3D0 (player in eax): the byte +0x44 of the guild, 0 without a guild.
BYTE GObjPC_GetGuildByte44(CGObjPC* pPC);
// sub_4EB620 (player in edi, other in esi): the other is a player whose job is the enemy of
// the player's (thief 3 against trader / hunter, trader / hunter 1 / 2 against thief).
BOOL GObjPC_IsJobEnemyOf(CGObjChar* pPC, CGObjChar* pOther);
// sub_4EAE70 (amount in eax, player in ecx): PKPenaltyPoint offset (0 .. 200000), the murder
// state, the penalty job of a murderer and 0x30CD.
void GObjPC_OffsetPKPenaltyPoint(int nAmount, CGObjPC* pPC);
// sub_4EAFD0 (amount in edx, player in edi, save flag pushed): TotalPK offset (0 .. 15) and
// 0x30D3; returns the new value.
int GObjPC_OffsetTotalPK(int nAmount, CGObjPC* pPC, BOOL bSave);
// sub_4EB080 (player in esi, save flag pushed): TotalPK and PKPenaltyPoint back to 0 and 0x30D3.
void GObjPC_ClearPK(CGObjPC* pPC, BOOL bSave);
// sub_4EB140 (amount in eax, player in esi, save flag pushed): DailyPK offset (the amount at
// most 15, the value 0 .. 15) and 0x30CE.
void GObjPC_OffsetDailyPK(int nAmount, CGObjPC* pPC, BOOL bSave);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Social.cpp calls

// GS34: sub_4E2940 GObjPC_SetPKState (GObjPCState.h). GS38: sub_4FDC70 is
// CGObjPC_COSManager::ApplyMercenaryGuildBonus.

// GS67: sub_5BC7F0 (__stdcall party, player, amount, place of the player): the gold shared by
// the party, 0 when it is not shared; sub_5B9350 (alliance in esi): CurCrestRev of the record
// (asserted).
BOOL Party_ShareGold(void* pParty, CGObjPC* pPC, DWORD dwAmount, GOBJ_PLACE place);
// sub_5BDB30 (place in eax, character in ecx; GObjPC_Social.cpp): TRUE when the character is
// within 1000 of the place (FALSE without a character).
BOOL Party_IsInShareRange(const GOBJ_PLACE* pPlace, CGObjChar* pChar);
DWORD Alliance_GetCurCrestRev(CAlliance* pAlliance);
// GS69 / GS74: slot 9 (+0x24) of the guild manager: the alliance of the ID, NULL without one.
CAlliance* GuildManager_FindAlliance(CGuildManager* pMgr, DWORD dwAllianceID);
// GS71: sub_5D0070 (member in eax): Nickname of the member record, NULL without a record.
const char* GuildMember_GetNickname(CGuildMember* pMember);
// GS90: sub_648220 (world / layer in eax, manager in edi): the flag world manager has the world;
// sub_646160 (owner in ebx, caster in esi, manager pushed): the two are enemies in the flag
// world.
BOOL FlagWorldManager_HasWorld(CFlagWorldManager* pMgr, const DWORD* pdwWorldLayer);
BOOL FlagWorldManager_Sub646160(CGObjChar* pOwner, CGObjChar* pCaster, CFlagWorldManager* pMgr);
// GS96: sub_6676C0 (world / layer in eax, manager in ecx): an arena world; sub_669C80 (owner in
// eax, caster in ecx, manager pushed): the two are enemies in the arena.
BOOL BattleArenaManager_HasWorld(CBattleArenaManager* pMgr, const DWORD* pdwWorldLayer);
BOOL BattleArenaManager_Sub669C80(CGObjChar* pOwner, CGObjChar* pCaster,
                                  CBattleArenaManager* pMgr);
