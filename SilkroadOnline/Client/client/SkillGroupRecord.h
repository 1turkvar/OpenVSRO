#pragma once

// SkillGroupRecord.h: SSkillGroupRecord, the data part of CSkillGroupData (SkillGroupData.h). No
// RTTI; name ours, member names from the skillgroup.txt header ("//Service <group name> MasteryID
// MasteryTempName <group> Row Description ID ICON"; the bracketed columns are Korean). No
// implicit constructor body; destructor 0x96EE50 (out of line).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString, LString

// SSkillGroupRecord (0x3C)
struct SSkillGroupRecord
{
    WORD        wMasteryID;         // +00 257
    WORD        wRow;               // +02 the group's row (0, 1 ...)
    LWString    strDescStrID;       // +04 UIIT_STT_MASTERY_GROUP_VI_0 (text table key)
    LString     strIcon;            // +20 "icon\" + skillgroup\china\pack_sword_smash.ddj
};

C_ASSERT(FIELD_OFFSET(SSkillGroupRecord, strIcon) == 0x20);
C_ASSERT(sizeof(SSkillGroupRecord) == 0x3C);
