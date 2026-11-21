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

// GS34: sub_4E3FB0 (player in edi; kind, value pushed): the stat update 0x304E of the kind;
// sub_4E4170 (player in eax): the masteries above level 40 for the training camp; sub_4E30D0
// (player in esi): the parameters of the level; sub_4E2910 (value in cl, player in eax): byte
// 0x0D of the state block (a change sends the state kind 8; 1 also sets +0x203C to 20);
// sub_4E4360 / sub_4E43E0 / sub_4E43A0 (player in esi): the training camp bonus checks of
// slot 92. (GObjPC_SetStateByte0D / GObjPC_UpdateExpRates / GObjPC_SetPKState: GS34 names,
// GObjPCState.h there.)
void GObjPC_SendStatUpdate(CGObjPC* pPC, BYTE byKind, BYTE byValue);
void GObjPC_Sub4E4170(CGObjPC* pPC);
void GObjPC_UpdateExpRates(CGObjPC* pPC);
void GObjPC_SetStateByte0D(BYTE byValue, CGObjPC* pPC);
int GObjPC_Sub4E4360(CGObjPC* pPC);
int GObjPC_Sub4E43E0(CGObjPC* pPC);
int GObjPC_Sub4E43A0(CGObjPC* pPC);
// GS38: sub_4FC960 (__stdcall manager): the COS of a player that gained a level.
void __stdcall COSManager_OnLevelUp(CGObjPC_COSManager* pMgr);
// GS41: sub_511470 (gained levels in eax, player in ebx, gained levels pushed).
void GObjPC_Sub511470(int nLevels, CGObjPC* pPC, int nLevels2);
// GS43: sub_518B80 (player in eax, auto invest byte pushed).
void GObjPC_Sub518B80(CGObjPC* pPC, BYTE byAutoInvest);
// GS57: sub_570CB0 (__stdcall quest manager, quest ID): the default quest of a new level.
void __stdcall QuestManager_AddDefaultQuest(CGObjPC_QuestManager* pMgr, DWORD dwQuestID);
// GS59: sub_580900 (name in ecx, quest manager 0xD6A984 pushed): the quest of the name (+4 its
// ID), NULL without one.
void* QuestManager_FindQuestByName(const char* pszName, Quest::CQuestManager* pMgr);
// GS68: sub_5C3540 (__stdcall guild, CharID, level): the level of the member.
void __stdcall Guild_OnMemberLevel(void* pGuild, DWORD dwCharID, BYTE byLevel);
// GS69: sub_5C62E0 (player in edi, points pushed): the gathered skill points to the guild.
void Guild_GatherSkillPoints(CGObjPC* pPC, int nPoints);
// GS73: sub_5DE6C0 (__stdcall camp, CharID, kind, value): the value of the kind of the camp
// member (2 / 6 the level, 3 the honor points of sub_4E9AE0).
void __stdcall TrainingCamp_OnMemberLevel(CTrainingCampCommon* pCamp, DWORD dwCharID, int nKind,
                                          DWORD dwValue);
// GS34: sub_4E41F0 (player in ecx, *pdwPercent in eax; CGObjPC::vf420): the training camp bonus
// of the kill experience for the percent and the member class (*pdwBonus the bonus percent,
// *pdwDone 0 lets vf420 send sub_4E4580 kind 5 with *pdwValue).
void GObjPC_Sub4E41F0(CGObjPC* pPC, DWORD* pdwPercent, DWORD* pdwDone, DWORD* pdwBonus,
                      DWORD* pdwValue, BYTE byMemberClass);
// GS74: sub_5E3A20 (member in edi): the buffs of type 4 with a donor (GObjPCProvidedB.h of GS34).
int TrainingCampMember_CountDonorBuffs(TrainingCampMember* pMember);
// GS38: sub_4FCB00 (manager in eax; CGObjPC::vf420) CGObjPC_COSManager::ShareExpWithGoldPet: the
// gold pet gets the experience of the kill.
void COSManager_ShareExpWithGoldPet(CGObjPC_COSManager* pMgr, CGObjChar* pTarget, DWORD dwDamage,
                                    float fRate, int nExpBonus, int nSpBonus, BYTE byFlags);
