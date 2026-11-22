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
// (sub_51BF10) is CGObjPC::RelayRequestB51A (GObjPC_Shard.cpp).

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

class CGObjPC;

class CMsg;

// GObjPC_Messenger.cpp (part 42): the messenger requests of a player (__thiscall on the player,
// request pushed; the player's message table).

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
// state block is 9 while it runs). CGObjPC::EndOpenMarketSearch (sub_51B5D0) is declared in
// GObjPCProvidedA.h.

// GObjPC_Requests.cpp: NPC and COS requests of a player (part 41). The request handlers are
// reached through the player's message table (g_apfnPCMsgHandler, GObjPC_Msg.cpp).

class CGObjPC;

class CharData;

class CMsg;

// ---------------------------------------------------------------------------------------------
// GObjPC_Select.cpp (part 41)

// sub_52B040 (__fastcall object, player; GS45, GObjPC_Select.cpp): the select of an object by
// the siege world controller (slot 13 through sub_52DA40).
class CGObjChar;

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
// GObjPC_NPCTalk.cpp (part 41); CGObjPC::TerminateMenuReq (sub_5107C0) is declared in
// GObjPC_Calls.h.

class CGObjChar;

// sub_50CD80 (__stdcall; the NPC requests 0x510250 .. 0x515340): the character offers the
// interaction kind (the set +0x1C78); kind 0 asserts.
BOOL __stdcall GObjChar_HasInteraction(CGObjChar* pChar, BYTE byKind);

// sub_5106D0 (character in eax; sub_594AC0): the menu end to the players observing the
// character, then every observer leaves.
void GObjChar_EndObserverMenus(CGObjChar* pChar);

// ---------------------------------------------------------------------------------------------
// GObjPC_StatPoints.cpp (part 41); CGObjPC::InvestStatPoints (sub_511470) is in GObjPC_Exp.h.

// ---------------------------------------------------------------------------------------------
// GObjPC_UseItem.cpp (part 41)

// ---------------------------------------------------------------------------------------------
// GObjPC_Requests.cpp (part 41): the service, item mall, buy back, chest and COS requests.

// ---------------------------------------------------------------------------------------------
// GObjPC_Trijob.cpp (part 42): the job requests at the job NPCs.

// ---------------------------------------------------------------------------------------------
// GObjPC_NPCService.cpp (part 42)

// ---------------------------------------------------------------------------------------------
// Part 42: GObjPC_NPCTalk.cpp / GObjPC_Quest.cpp

class CGObjPC_QuestManager;

// sub_571B80 (__thiscall quest manager +0x1D98, quest ID): GObjPC_QuestManager.cpp.
int QuestMgr_Sub571B80(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);

// ---------------------------------------------------------------------------------------------
// Part 43: GObjPC_Requests.cpp / GObjPC_Messenger.cpp (CGObjPC::OnClientConfigRequest is in
// GObjPC_Calls.h, the auto invest request in GObjPC_Exp.h)

// GObjPC_Trijob.cpp (part 43; CGObjPC::SendTrijobState is declared in GObjNPCNPC.h)

// GObjPC_Quest.cpp (part 43)

class CGObjChar;

class CGObjPC;

class CMsg;

class CSiegeFortressMgr;

// GObjPC_Siege.cpp (part 43): the fortress war requests of a player. The NPC request 0x705E
// (answer 0xB05E) picks one of the jobs of the siege fortress manager (g_pSiegeFortressMgr
// 0xD6A9EC) by its kind byte; the teleport request 0xB05D moves the player to a structure of a
// fortress.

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

// ---------------------------------------------------------------------------------------------
// Provided by GS62 / GS63 (CGCharSkillBlock)

// sub_59C4E0 (1 when the request is taken) is CGCharSkillBlock::RaiseMastery.
// sub_59F8B0 / sub_59FD60 (0x7800 when the job is posted): CGCharSkillBlock::WithdrawSkill /
// WithdrawMastery (GCharSkillBlock.h); the restore kind is their flags.

class CGObjPC;

class CMsg;

// GObjPC_Trade.cpp (part 42): the trade requests of a player (__thiscall on the player, request
// pushed; the player's message table).

class CGObjPC;

class CMsg;

class CTrainingCampCommon;

class CTrainingCampManager;

class TrainingCampMember;

// GObjPC_TrainingCampReq.cpp (part 43): the training camp (academy) requests of a player
// (0xB470 .. 0xB47E). They are checked here (GObjPC_TrainingCamp.cpp has the checks of
// sub_4E4680 ..) and carried out by the camp manager (g_pTrainingCampManager 0xD6A99C, asserted
// by the callers). The handlers are __thiscall on the player with the request pushed (the
// player's message table); each answers a refusal with CGObjPC::SendError and the opcode in its
// comment.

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
