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
// GS41: sub_511470 (gained levels in eax, player in ebx, gained levels pushed).
void GObjPC_Sub511470(int nLevels, CGObjPC* pPC, int nLevels2);
// GS43: sub_518B80 (player in eax, auto invest byte pushed).
void GObjPC_Sub518B80(CGObjPC* pPC, BYTE byAutoInvest);
// GS57: sub_570CB0 (__stdcall quest manager, quest ID): the default quest of a new level.
void __stdcall QuestManager_AddDefaultQuest(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// GS59: sub_580900 QuestManager_FindQuestByName (GItemExpendableUse.h).
// GS68: sub_5C3540 (__stdcall guild, CharID, level): the level of the member.
void __stdcall Guild_OnMemberLevel(void* pGuild, DWORD dwCharID, BYTE byLevel);
// GS69: sub_5C62E0 (player in edi, points pushed): the gathered skill points to the guild.
void Guild_GatherSkillPoints(CGObjPC* pPC, int nPoints);
// GS73: sub_5DE6C0 (__stdcall camp, CharID, kind, value): the value of the kind of the camp
// member (2 / 6 the level, 3 the honor points of sub_4E9AE0).
void __stdcall TrainingCamp_OnMemberLevel(CTrainingCampCommon* pCamp, DWORD dwCharID, int nKind,
                                          DWORD dwValue);
// GS74: sub_5E3A20 TrainingCampMember_CountDonorBuffs (GObjPCProvidedB.h).
