#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_Exp.cpp: CGObjPC slot 92 (OffsetExpPoint), slot 420 (GainKillExp; GObjNPC.h's
// GObjPC_GainKillExp calls it), sub_4E4D90 and sub_4E4D00 (GObjPC_4E4D00, declared in
// GItemExpendableUse.h).

class CGObjPC;
class CGObjPC_COSManager;
class CGObjPC_QuestManager;
class CTrainingCampCommon;
class TrainingCampMember;
class CGObjChar;
class CMsg;
namespace Quest { class CQuestManager; }

// ---------------------------------------------------------------------------------------------
// Defined in GObjPC_Exp.cpp

// sub_4E4D90 (__stdcall player, old level, new level; CGObjPC::vf92): the level change.
void GObjPC_SetLevel(CGObjPC* pPC, BYTE byOldLevel, BYTE byLevel);

// ---------------------------------------------------------------------------------------------
// Provided by later parts: what GObjPC_Exp.cpp calls

// GS34 (GObjPCState.h): GObjPC_SendStatUpdate (sub_4E3FB0), GObjPC_Sub4E4170,
// GObjPC_UpdateExpRates (sub_4E30D0), GObjPC_SetStateByte0D (sub_4E2910), GObjPC_Sub4E4360 /
// _Sub4E43E0 / _Sub4E43A0, GObjPC_OnGainExpInCamp (sub_4E41F0). GS38: sub_4FC960 / sub_4FCB00
// are CGObjPC_COSManager::RefreshCartInventory / ShareExpWithGoldPet.
// sub_511470 (strength points in eax, player in ebx, intellect points pushed;
// GObjPC_StatPoints.cpp): the stat points are invested; 1 on success.
int GObjPC_InvestStatPoints(int nStr, CGObjPC* pPC, int nInt);
// sub_518B80 (player in eax, auto invest byte pushed; sub_4E4D90, sub_518B50): the auto invest
// setting of the record (AutoInvestExp; bit 0 only up to MaxLevel 19), told to the region as
// 0xB402 {GameID, setting}; nothing when it is refused or unchanged.
void GObjPC_SetAutoInvest(CGObjPC* pPC, BYTE byAutoInvest);
// sub_518B50 (__thiscall player, request pushed): the auto invest request (BYTE setting).
void GObjPC_OnAutoInvestReq(CGObjPC* pPC, CMsg* pMsg);
// GS57: sub_570CB0 (quest manager, quest ID pushed) QuestMgr_PrepareQuestData (GObjPC_Calls.h):
// the default quest of a new level.

// GS59: sub_580900 QuestManager_FindQuestByName (GItemExpendableUse.h).
// sub_5C3540 is CGuild::OnMemberLevel (Guild.h).
// sub_5C62E0 (player in edi, points pushed; Guild.cpp): the gathered skill points go to the
// shard manager (0x78F7 {8, guild ID, CharID, points}) for a living player in a guild up to
// level 5. 2 without points or player or above level 5, 0x4C07 for a player not alive, 0x4C0D
// without a guild, else 1 (the callers ignore it).
WORD Guild_GatherSkillPoints(CGObjPC* pPC, int nPoints);
// GS73: sub_5DE6C0 (__stdcall camp, CharID, kind, value): the value of the kind of the camp
// member (2 / 6 the level, 3 the honor points of sub_4E9AE0, 7 the RefObjID of a new model).
void __stdcall TrainingCamp_OnMemberChanged(CTrainingCampCommon* pCamp, DWORD dwCharID, int nKind,
                                          DWORD dwValue);
// sub_5E3A20: TrainingCampMember::CountDonorBuffs (TrainingCampCommon.h).
