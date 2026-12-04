#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString

// SSkillRecordView: the head of the unported skill record (one skilldata row; the skill object of
// CGlobalDataManager::FindSkillDataOnDemand 0x93F250 holds it at +0x774, inlined accessor 0x95F4D0;
// CGlobalDataManager::GetSkillData 0x93F5D0 returns it). The columns follow the skilldata table
// (ID, GroupID, Basic_Code, Basic_Name, Basic_Group, Basic_Original, Basic_Level, Basic_Activity).
// Typed view of the fields the client reads; no sizeof claim (used only through a pointer).
struct SSkillRecordView
{
    DWORD       dwID;              // +0x00
    DWORD       dwGroupID;         // +0x04
    LWString    strBasicCode;      // +0x08 the code name ("SKILL_CH_SWORD_SMASH_A_01")
    LWString    strBasicName;      // +0x24
    LWString    strBasicGroup;     // +0x40 the code name of the skill line ("SKILL_CH_SWORD_SMASH")
    DWORD       dwBasicOriginal;   // +0x5C the skill this one derives from (0: an original skill)
    BYTE        byBasicLevel;      // +0x60
    BYTE        bHasToken;         // +0x61 the spawn packet carries a token for the skill (Basic_Activity)
    BYTE        reserved_062[0xD8 - 0x62];
    DWORD       dwWeaponType;      // +0xD8 the weapon kind the skill needs (CICMonster / CICCos pick the
                                   //       disguise gear by it)
    BYTE        reserved_0DC[0x264 - 0xDC];
    DWORD       dwIdleEffectId;    // +0x264 the effect a disguised monster shows with the skill
                                   //        (CICMonster::BuildJobDisguise)
};
C_ASSERT(offsetof(SSkillRecordView, strBasicCode)    == 0x08);
C_ASSERT(offsetof(SSkillRecordView, strBasicGroup)   == 0x40);
C_ASSERT(offsetof(SSkillRecordView, dwBasicOriginal) == 0x5C);
C_ASSERT(offsetof(SSkillRecordView, bHasToken)       == 0x61);
C_ASSERT(offsetof(SSkillRecordView, dwWeaponType)    == 0xD8);
C_ASSERT(offsetof(SSkillRecordView, dwIdleEffectId)  == 0x264);
