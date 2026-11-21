#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_Exp.cpp: CGObjPC slot 92 (OffsetExpPoint), sub_4E4D90 and sub_4E4D00
// (GObjPC_4E4D00, declared in GItemExpendableUse.h).

class CGObjPC;
class CGObjPC_COSManager;
class CGObjPC_QuestManager;
class CTrainingCampCommon;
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
// GS73: sub_5DE6C0 (__stdcall camp, CharID, kind, level): the level of the camp member.
void __stdcall TrainingCamp_OnMemberLevel(CTrainingCampCommon* pCamp, DWORD dwCharID, int nKind,
                                          BYTE byLevel);
