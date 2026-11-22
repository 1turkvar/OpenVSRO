#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <utility>
#include <vector>
#include "SR_GameServer/GObj.h"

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

namespace Skill
{

// ---------------------------------------------------------------------------------------------
// Provided by GS65: Skill::sAbnormalStatus (vftable slot 0 0x5AA1C0, the release to its pool;
// 0x60 bytes), the description of one abnormal state, and the mask table 0xC63EC8 (one bit per
// status index: indexes 6, 7 and 14 are 0x40, 0x80 and 0x4000 in sub_4A4390).


struct sAbnormalStatus
{
    sAbnormalStatus()
        : byInUse(0), w54(0)
    {
    }
    // sub_50FDA0 (target in eax, source in ecx): the copy leaves by07, by19, w26, w32 and w56
    // out.
    sAbnormalStatus(const sAbnormalStatus& other)
        : byInUse(other.byInUse), byIndex(other.byIndex), byKind(other.byKind),
          dwMask(other.dwMask), dwDuration(other.dwDuration), dwInterval(other.dwInterval),
          dw14(other.dw14), byLevel(other.byLevel), wLevel2(other.wLevel2), dw1C(other.dw1C),
          f20(other.f20), w24(other.w24), dw28(other.dw28), dw2C(other.dw2C), w30(other.w30),
          dw34(other.dw34), dw38(other.dw38), dw3C(other.dw3C), dw40(other.dw40),
          dw44(other.dw44), dw48(other.dw48), dwCasterID(other.dwCasterID), dw50(other.dw50),
          w54(other.w54), dw58(other.dw58), dwPvPValue(other.dwPvPValue)
    {
    }
    // Skill::sAbnormalStatus::vf00 (0x5AA1C0): back to the pool (+4 cleared), or logged.
    virtual void Release();                                                         // 0

    BYTE            byInUse;        // +04
    BYTE            byIndex;        // +05 the status index (0 .. 31)
    BYTE            byKind;         // +06 1: mask & 0x3F, 2: mask & 0x17FEFC0, else 0
    BYTE            by07;           // +07
    DWORD           dwMask;         // +08 g_adwAbnormalStatusMask[byIndex]
    DWORD           dwDuration;     // +0C ms
    DWORD           dwInterval;     // +10 ms between two ticks (status 11)
    DWORD           dw14;           // +14
    BYTE            byLevel;        // +18
    BYTE            by19;           // +19
    WORD            wLevel2;        // +1A compared before the level when it is set
    DWORD           dw1C;           // +1C
    float           f20;            // +20
    WORD            w24;            // +24
    WORD            w26;            // +26
    DWORD           dw28;           // +28
    DWORD           dw2C;           // +2C
    WORD            w30;            // +30
    WORD            w32;            // +32
    DWORD           dw34;           // +34
    DWORD           dw38;           // +38
    DWORD           dw3C;           // +3C
    DWORD           dw40;           // +40
    DWORD           dw44;           // +44
    DWORD           dw48;           // +48
    DWORD           dwCasterID;     // +4C the game ID of the character that caused it
    DWORD           dw50;           // +50
    WORD            w54;            // +54
    WORD            w56;            // +56
    DWORD           dw58;           // +58
    DWORD           dwPvPValue;     // +5C
};

C_ASSERT(FIELD_OFFSET(sAbnormalStatus, byIndex) == 0x05);

C_ASSERT(FIELD_OFFSET(sAbnormalStatus, dwCasterID) == 0x4C);

C_ASSERT(sizeof(sAbnormalStatus) == 0x60);

}  // namespace Skill

// ---------------------------------------------------------------------------------------------
// One status slot of a character (vftable 0xAEBE1C, slot 0 inherited): the state, its timers.

struct sGCharAbnormalStatus : public Skill::sAbnormalStatus
{
    sGCharAbnormalStatus() {}
    // sGCharAbnormalStatus::ctor (0x50FD60, source in edi, target in esi): the base copy, then
    // the fields (by63 and the padding stay out).
    sGCharAbnormalStatus(const sGCharAbnormalStatus& other)
        : Skill::sAbnormalStatus(other), byActive(other.byActive), byCured(other.byCured),
          byRefreshed(other.byRefreshed), dwStartTick(other.dwStartTick),
          dwLastTick(other.dwLastTick), byCasterLost(other.byCasterLost)
    {
    }

    BYTE            byActive;       // +60
    BYTE            byCured;        // +61 ended by a cure (1) instead of by time (0)
    BYTE            byRefreshed;    // +62 replaced by a stronger one while active
    BYTE            by63;           // +63
    DWORD           dwStartTick;    // +64
    DWORD           dwLastTick;     // +68
    BYTE            byCasterLost;   // +6C the caster died or left (no kill credit)
    BYTE            pad6D[3];       // +6D
};

C_ASSERT(FIELD_OFFSET(sGCharAbnormalStatus, byActive) == 0x60);

C_ASSERT(FIELD_OFFSET(sGCharAbnormalStatus, byCasterLost) == 0x6C);

C_ASSERT(sizeof(sGCharAbnormalStatus) == 0x70);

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

class CGObjPC;

class CMsg;

// sub_51B7B0 (__thiscall player, request pushed; GObjPC_FreeBattle.cpp, part 43): {team 0 .. 5}:
// the player joins the free battle team (0x3041 {GameID, 2, 1, 10} to the region while the
// state 0x13 job runs) or leaves it with team 0 while the job runs. A refusal is 0xB516 with
// 0x8006 (join), 0x8008 (leave), 0x800A (state) or 0x8007 (a job suit is worn).
void GObjPC_OnFreeBattleTeamReq(CGObjPC* pPC, CMsg* pMsg);

class CGObjPC;

class CMsg;

// GObjPC_Messenger.cpp (part 42): the messenger requests of a player (__thiscall on the player,
// request pushed; the player's message table).

// sub_517F90 / sub_5180B0: 0xB302 (a name) / 0xB304 (a DWORD).
void GObjPC_OnMessengerReqB302(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnMessengerReqB304(CGObjPC* pPC, CMsg* pMsg);

// sub_518120: two names through the name check (the first refused: 2, the second: 0x6410;
// 0xB309).
void GObjPC_OnMessengerReqB309(CGObjPC* pPC, CMsg* pMsg);

// sub_518330: a mail to the members of the guild (kind 1: the listed names that are members,
// guild level 3; kind 2: every listed name, guild level 4); a name or text the check refuses
// ends the request without an answer (0xB30C).
void GObjPC_OnGuildMailReq(CGObjPC* pPC, CMsg* pMsg);

// sub_518780 / sub_5187D0: 0xB308 / 0xB30A (a BYTE).
void GObjPC_OnMessengerReqB308(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnMessengerReqB30A(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS72 (the messenger manager 0xD6A998; the callers assert it, it is not passed).
// Each is the only callee of its request handler.

// sub_5D7620 (player in ecx, name in ebx): Messenger_RequestAddFriend (Messenger.h).
// sub_5D77D0 (player in eax, value in esi)
WORD MessengerMgr_Sub5D77D0(CGObjPC* pPC, DWORD dwValue);

// sub_5D7890 (player in ecx, the first name in edx, the second in eax)
WORD MessengerMgr_Sub5D7890(CGObjPC* pPC, const std::string* pName1, const std::string* pName2);

// sub_5D7900 (names in eax; player, text pushed): the guild mail.
WORD MessengerMgr_SendGuildMail(std::vector<std::string>* pNames, CGObjPC* pPC,
                                const std::string* pText);

// sub_5D79C0 / sub_5D7A90 (player, BYTE pushed)
WORD MessengerMgr_Sub5D79C0(CGObjPC* pPC, BYTE byValue);

WORD MessengerMgr_Sub5D7A90(CGObjPC* pPC, BYTE byValue);

class CGObjPC;

class CMsg;

// GObjPC_OpenMarket.cpp (part 43): the open market search of a player (state byte 6 of the
// state block is 9 while it runs). GObjPC_EndOpenMarketSearch (sub_51B5D0) is declared in
// GObjPCProvidedA.h.

// sub_51B580 (player in eax; the NPC talk kind 35, GObjPC_NPCTalk.cpp): 0x7016 while
// GObjPC_4F0A00 (kind 1) refuses; else the motion 4 ends, slot 426 runs and the search starts
// (state 9); 1.
WORD GObjPC_StartOpenMarketSearch(CGObjPC* pPC);

// sub_51B610 (__thiscall player): the search ends (0xB507 {1}).
void GObjPC_OnOpenMarketSearchEndReq(CGObjPC* pPC, CMsg* pMsg);

// GObjPC_Requests.cpp: NPC and COS requests of a player (part 41). The request handlers are
// reached through the player's message table (g_apfnPCMsgHandler, GObjPC_Msg.cpp).

class CGObjPC;

class CharData;

class CMsg;

// sub_511570 (player in ecx): the gacha request of an NPC (answer 0xB118 on an error).
void GObjPC_OnGachaReq(CGObjPC* pPC, CMsg* pMsg);

// sub_5115E0 (player in ecx): interaction 18 of an NPC (answer 0xB119 on an error).
void GObjPC_OnInteraction18Req(CGObjPC* pPC, CMsg* pMsg);

// sub_5119B0 (player in ecx): mounting / dismounting a COS (answer 0xB0CB on an error).
void GObjPC_OnMountReq(CGObjPC* pPC, CMsg* pMsg);

// sub_511DE0 (player in ecx): a command for the player's COS of the ID.
WORD GObjPC_OnCOSCommandReq(CGObjPC* pPC, CMsg* pMsg);

// NoOp_4 (0x511EF0; player in ecx, data in edi; CGItemCOSSummoner::vf304): the pet data goes to
// the COS manager (CGObjPC_COSManager::AddPetData).
BOOL GObjPC_AddPetData(CGObjPC* pPC, CharData* pData);

// ---------------------------------------------------------------------------------------------
// GObjPC_Select.cpp (part 41)

// sub_50FAF0 (__thiscall player): the first target of another player is selected (0xB045).
void GObjPC_OnSelectTargetOfReq(CGObjPC* pPC, CMsg* pMsg);

// sub_50FE50 (__thiscall player): an object is selected through the world controller (slot 13).
void GObjPC_OnWorldSelectReq(CGObjPC* pPC, CMsg* pMsg);

// sub_52B040 (__fastcall object, player; GS45, GObjPC_Select.cpp): the select of an object by
// the siege world controller (slot 13 through sub_52DA40).
class CGObjChar;

int GObjPC_SelectObject(CGObjChar* pObj, CGObjPC* pPC);

// sub_50FEE0 (__thiscall player): the resurrection option of a dead player.
void GObjPC_OnResurrectReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_Quest.cpp (part 41)

class CInstanceQuest;

#pragma pack(push, 1)
// The head of a quest entry as sub_50CDE0 reads it (the owner parts own the rest): the record
// and the two quest data values.
struct PC_QUEST_DATA_HEAD
{
    BYTE            ab00[0x0D];     // +00
    CInstanceQuest* pRecord;        // +0D
    __int64         nQuestData1;    // +11
    __int64         nQuestData2;    // +19
};
#pragma pack(pop)

C_ASSERT(sizeof(PC_QUEST_DATA_HEAD) == 0x21);

// sub_50CDE0 (entry in eax; sub_516870, sub_56FDF0, sub_571600): QuestData1 / QuestData2 into
// the _CHARQUEST record (dirty group 2; asserted when the table may not be updated).
void PCQuest_StoreQuestData(PC_QUEST_DATA_HEAD* pQuest);

// ---------------------------------------------------------------------------------------------
// GObjPC_NPCTalk.cpp (part 41); GObjPC_TerminateMenu (sub_5107C0) is declared in GObjPC_Calls.h.

class CGObjChar;

// sub_50CD80 (__stdcall; the NPC requests 0x510250 .. 0x515340): the character offers the
// interaction kind (the set +0x1C78); kind 0 asserts.
BOOL __stdcall GObjChar_HasInteraction(CGObjChar* pChar, BYTE byKind);

// sub_510250 (__thiscall player): the interaction request of an NPC (answer 0xB046).
void GObjPC_OnNPCTalkReq(CGObjPC* pPC, CMsg* pMsg);

// sub_510660 (__thiscall player): the close request of an NPC talk.
void GObjPC_OnCloseNPCReq(CGObjPC* pPC, CMsg* pMsg);

// sub_5106D0 (character in eax; sub_594AC0): the menu end to the players observing the
// character, then every observer leaves.
void GObjChar_EndObserverMenus(CGObjChar* pChar);

// ---------------------------------------------------------------------------------------------
// GObjPC_StatPoints.cpp (part 41); GObjPC_InvestStatPoints (sub_511470) is in GObjPC_Exp.h.

// sub_5112F0 / sub_5113B0 (__thiscall player): one stat point into strength (0xB050) /
// intellect (0xB051).
void GObjPC_OnStrPointReq(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnIntPointReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_UseItem.cpp (part 41)

// sub_510980 (__thiscall player; "PC::UseItem"): the use of an inventory item (0xB04C).
void GObjPC_OnUseItemReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_Requests.cpp (part 41): the service, item mall, buy back, chest and COS requests.

// sub_511640 / sub_511730 (__thiscall player): the two service requests (0xB15F / 0xB160).
void GObjPC_OnServiceUseReq(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnServiceUse2Req(CGObjPC* pPC, CMsg* pMsg);

// sub_511800 (__thiscall player): the item mall shop of an ID (0xB121 on an error).
void GObjPC_OnSilkmallShopReq(CGObjPC* pPC, CMsg* pMsg);

// sub_511860 (ID in eax, player in edi; sub_5118A0): the NPC of the ID for a player's request;
// 1, its error or 3 when it does not offer interaction 1.
WORD GObjPC_FindTradeNPC(DWORD dwTargetID, CGObjPC* pPC);

// sub_5118A0 (__thiscall player): the buy back request (0xB168 on an error).
void GObjPC_OnBuyBackReq(CGObjPC* pPC, CMsg* pMsg);

// sub_511910 (__thiscall player): the chest request of an NPC (0xB03C on an error).
void GObjPC_OnChestReq(CGObjPC* pPC, CMsg* pMsg);

// sub_511A60 (__thiscall player): a pet goes back into its item (0xB116 on an error).
void GObjPC_OnCOSStoreReq(CGObjPC* pPC, CMsg* pMsg);

// sub_511BB0 (__thiscall player): the name of a COS (0xB117 on an error).
void GObjPC_OnCOSRenameReq(CGObjPC* pPC, CMsg* pMsg);

// sub_511D10 (__thiscall player): the option of a gold / silk pet (0xB420).
void GObjPC_OnPetOptionReq(CGObjPC* pPC, CMsg* pMsg);

// sub_511E00 (__thiscall player): the release of a COS (0xB0C6).
void GObjPC_OnCOSReleaseReq(CGObjPC* pPC, CMsg* pMsg);

// sub_511F40 (__thiscall player): the cart is sold to an NPC (0xB0C7).
void GObjPC_OnCOSSellReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_Trijob.cpp (part 42): the job requests at the job NPCs.

// sub_5120F0 / sub_5122B0 / sub_512540 / sub_512C20 / sub_512E70 / sub_513190 (__thiscall
// player): join a job (0xB0E1), leave it (0xB0E2), the nick name (0xB0E3), the ranking
// (0xB0E4), the reward (0xB0E5) and the old jobs (0xB0E6).
void GObjPC_OnTrijobJoinReq(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnTrijobLeaveReq(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnTrijobNickNameReq(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnTrijobRankingReq(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnTrijobRewardReq(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnTrijobOldDataReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// GObjPC_NPCService.cpp (part 42)

// sub_513250 (__thiscall player): the repair requests 0x703E / 0x703F (0xB03E / 0xB03F).
void GObjPC_OnRepairReq(CGObjPC* pPC, CMsg* pMsg);

// sub_513410 (__thiscall player): the NPC becomes the designated return point (0xB059).
void GObjPC_OnDesignateReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Part 42: GObjPC_NPCTalk.cpp / GObjPC_Quest.cpp

// sub_516670 (__thiscall player): the menu entry chosen in the talk with the target NPC.
void GObjPC_OnTalkMenuSelectReq(CGObjPC* pPC, CMsg* pMsg);

// sub_5167D0 (player, request): the quest of the ID to the quest manager (sub_571B80).
void GObjPC_OnQuestReq5167D0(CGObjPC* pPC, CMsg* pMsg);

// sub_516870 (__thiscall player): QuestData1 bits of the QEVENT_GUIDE quest (0xB1EA).
void GObjPC_OnEventGuideReq(CGObjPC* pPC, CMsg* pMsg);

class CGObjPC_QuestManager;

// sub_571B80 (__thiscall quest manager +0x1D98, quest ID): GObjPC_QuestManager.cpp.
int QuestMgr_Sub571B80(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);

// ---------------------------------------------------------------------------------------------
// Part 43: GObjPC_Requests.cpp / GObjPC_Messenger.cpp (GObjPC_OnClientConfigRequest is in
// GObjPC_Calls.h, the auto invest request in GObjPC_Exp.h)

// sub_518CD0 (__thiscall player): two BYTEs of the request go to the shard manager as 0x711B
// {JID, GameID, BYTE, BYTE}; no answer.
void GObjPC_RelayRequest711B(CGObjPC* pPC, CMsg* pMsg);

// sub_518DB0 (__thiscall player): the whisper block list (kind 1 add, 2 remove, a name; 0xB30D
// {kind, result}; no answer when the block list posted the job).
void GObjPC_OnWhisperBlockReq(CGObjPC* pPC, CMsg* pMsg);

// sub_51A7E0 (__thiscall player): a BYTE to the battle arena manager (sub_669350 with the JID
// and the request); no answer here.
void GObjPC_OnBattleArenaReq(CGObjPC* pPC, CMsg* pMsg);

// sub_51A840 (__thiscall player): {kind, BYTE}: the service entry of the kind of the player's
// timed job manager gets the BYTE (sub_653560); nothing without one.
void GObjPC_OnServiceEntryReq(CGObjPC* pPC, CMsg* pMsg);

// sub_51A8C0 (__thiscall player): {NPC ID}: AQ_ItemQuotation selects the quotation of the NPC
// for the player (posted with 0; a failure is logged).
void GObjPC_OnItemQuotationReq(CGObjPC* pPC, CMsg* pMsg);

// GObjPC_Trijob.cpp (part 43; GObjPC_SendTrijobState is declared in GObjNPCNPC.h)

// sub_51AD80 (__thiscall player): the association reputation at an association NPC (0xB4DF).
void GObjPC_OnAssociationInfoReq(CGObjPC* pPC, CMsg* pMsg);

// sub_51B240 (__thiscall player): the two values of both association reputations (0xB4E0).
void GObjPC_OnAssociationReputationReq(CGObjPC* pPC, CMsg* pMsg);

// GObjPC_Quest.cpp (part 43)

// sub_51B370 (__thiscall player): the reward items chosen at the talk NPC (0xB515).
void GObjPC_OnRewardSelectReq(CGObjPC* pPC, CMsg* pMsg);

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

class CGObjPC;

class CMsg;

class CGCharSkillBlock;

// GObjPC_SkillReq.cpp (part 42): the skill block requests of a player (__thiscall on the player,
// request pushed; the player's message table).

// sub_515AB0: the mastery request (DWORD mastery ID, BYTE); the relations hear 0x20 when the
// skill block took it (no answer here).
void GObjPC_OnMasteryReq(CGObjPC* pPC, CMsg* pMsg);

// sub_515B30: the berserk request (kind 1 starts it with a full gauge; 0xB0A7 on a refusal).
void GObjPC_OnBerserkReq(CGObjPC* pPC, CMsg* pMsg);

// sub_5169D0 / sub_516BB0: the skill restoration items (the item's RefObjID, a DWORD, a BYTE;
// 0xB202 / 0xB203 {2, error} unless the skill block posted the job).
void GObjPC_OnSkillRestoreReq(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnSkillRestore2Req(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS62 / GS63 (CGCharSkillBlock)

// sub_59C4E0 (1 when the request is taken) is CGCharSkillBlock::RaiseMastery.
// sub_59F8B0 / sub_59FD60 (0x7800 when the job is posted): CGCharSkillBlock::WithdrawSkill /
// WithdrawMastery (GCharSkillBlock.h); the restore kind is their flags.

class CGObjPC;

class CMsg;

// GObjPC_Trade.cpp (part 42): the trade requests of a player (__thiscall on the player, request
// pushed; the player's message table).

// sub_515490 (error in ax; sub_515820, sub_5158F0, sub_526910, sub_526A50, sub_526E20): the
// result of a trade step ends the trade (2, 3, 5, 0x1811, 0x181B, 0x181C, 0x181F, 0x1820,
// 0x1823, 0x1825, 0x1841).
BOOL GObjPC_IsTradeCloseError(WORD wError);

// sub_5154E0: a trade with the target player (closer than 320; a running trade with another
// player is cancelled first; 0xB081).
void GObjPC_OnTradeReq(CGObjPC* pPC, CMsg* pMsg);

// sub_515820 / sub_5158F0: the confirm (0xB082) and the exchange (0xB083) of the trade.
void GObjPC_OnTradeConfirmReq(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnTradeExchangeReq(CGObjPC* pPC, CMsg* pMsg);

// sub_5159C0 (also sub_5154E0 with a message of its own): the trade is cancelled (0x182C;
// 0xB084).
void GObjPC_OnTradeCancelReq(CGObjPC* pPC, CMsg* pMsg);

class CGObjPC;

class CMsg;

class CTrainingCampCommon;

class CTrainingCampManager;

class TrainingCampMember;

// GObjPC_TrainingCampReq.cpp (part 43): the training camp (academy) requests of a player
// (0xB470 .. 0xB47E). They are checked here (GObjPC_TrainingCamp.cpp has the checks of
// sub_4E4680 ..) and carried out by the camp manager (g_pTrainingCampManager 0xD6A99C, asserted
// by the callers). The handlers are __thiscall on the player with the request pushed (the
// player's message table); each answers a refusal with GObjPC_SendError and the opcode in its
// comment.

// sub_518FD0: a camp is founded at an NPC with interaction 3 (0xB470; the refusal 0x681C
// carries the DWORD of the check: {2, 0x681C, DWORD}).
void GObjPC_OnCampCreateReq(CGObjPC* pPC, CMsg* pMsg);

// sub_519120: the leader request 0xB471 (the refusal 0x681D carries the DWORD of the check).
void GObjPC_OnCampReqB471(CGObjPC* pPC, CMsg* pMsg);

// sub_519230: the leader invites the player of the game ID (0xB472; a level up to 39 joins as
// a trainee, up to 59 as a mentor).
void GObjPC_OnCampInviteReq(CGObjPC* pPC, CMsg* pMsg);

// sub_5193A0: the leader removes the member of the name (0xB473).
void GObjPC_OnCampKickReq(CGObjPC* pPC, CMsg* pMsg);

// sub_519510: a member leaves the camp (0xB474).
void GObjPC_OnCampLeaveReq(CGObjPC* pPC, CMsg* pMsg);

// sub_519600: a member graduates (0xB475; a trainee rates with a BYTE index 0 .. 4).
void GObjPC_OnCampGraduateReq(CGObjPC* pPC, CMsg* pMsg);

// sub_519770: the leader graduates the member of the name (0xB476).
void GObjPC_OnCampGraduateMemberReq(CGObjPC* pPC, CMsg* pMsg);

// sub_519900: the leader sends two names (0xB477; a name taken in the shard database ends the
// request without an answer).
void GObjPC_OnCampReqB477(CGObjPC* pPC, CMsg* pMsg);

// sub_519AD0: the request 0xB478 at an NPC with interaction 3.
void GObjPC_OnCampReqB478(CGObjPC* pPC, CMsg* pMsg);

// sub_519C70 / sub_519CC0: the requests 0xB47D / 0xB47E, read by the manager.
void GObjPC_OnCampReqB47D(CGObjPC* pPC, CMsg* pMsg);

void GObjPC_OnCampReqB47E(CGObjPC* pPC, CMsg* pMsg);

// sub_519D40: a member (not the leader) whose save-up buff runs 60 minutes or more tells the
// shard manager 0x7C84 {own name, leader name, RemainBuffPoint}; no answer.
void GObjPC_OnCampBuffNoticeReq(CGObjPC* pPC, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS73 (the camp manager jobs; the manager is asserted by the callers, it is not
// passed except to sub_5DF010) and GS74 (the camp lookups)

// sub_5DEDC0 (player in ecx): the camp of the player is founded; 1 or the error.
WORD TrainingCampManager_Sub5DEDC0(CGObjPC* pPC);

// sub_5DF140 (player in eax): the job of the 0xB471 request; 1 or the error.
WORD TrainingCampManager_Sub5DF140(CGObjPC* pPC);

// sub_5DF8B0 (target in eax, player in ecx, camp pushed): the invitation; 1 or the error.
WORD TrainingCampManager_Sub5DF8B0(CGObjPC* pTarget, CGObjPC* pPC, CTrainingCampCommon* pCamp);

// sub_5DEEB0 (player in eax, member in ebx, kind pushed: 1 leave, 2 kick): 1 or the error.
WORD TrainingCampManager_Sub5DEEB0(CGObjPC* pPC, TrainingCampMember* pMember, BYTE byKind);

// sub_5DEF20 (player in ebx; member, kind, value pushed): the graduation (kind 1 own with the
// rating, kind 0 by the leader with 1); 1 or the error.
WORD TrainingCampManager_Sub5DEF20(CGObjPC* pPC, TrainingCampMember* pMember, BYTE byKind,
                                   int nValue);

// sub_5DF070 (player in eax, second name in ebx, first name pushed): 1 or the error.
WORD TrainingCampManager_Sub5DF070(CGObjPC* pPC, std::string* pSecond, std::string* pFirst);

// sub_5DF010: CTrainingCampManager::SendRecruitBoard (TrainingCamp.h).
// sub_5DF240 (request in ecx, player in ebx) / sub_5DF260 (request in ebx, player in edi): the
// requests 0xB47D / 0xB47E; 1 or the error.
WORD TrainingCampManager_Sub5DF240(CGObjPC* pPC, CMsg* pMsg);

WORD TrainingCampManager_Sub5DF260(CGObjPC* pPC, CMsg* pMsg);

// sub_5DD3F0 / sub_5DD490 (member in eax): the member may be kicked / may leave.
BOOL TrainingCampMember_Sub5DD3F0(TrainingCampMember* pMember);

BOOL TrainingCampMember_Sub5DD490(TrainingCampMember* pMember);

// sub_5E42C0 (name in ebx, camp pushed): the member of the name, NULL without one
// (TrainingCamp.cpp).
TrainingCampMember* TrainingCamp_FindMemberByName(CTrainingCampCommon* pCamp,
                                                  const char* pszName);
