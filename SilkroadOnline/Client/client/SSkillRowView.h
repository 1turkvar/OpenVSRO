#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SSkillRowView: the fields of the skill table row (GetSkillData 0xA95DC0; CIDecoSkill +0x60) that
// CICharactor's effect queries read. Unported; typed view. No sizeof claim (used through a pointer).
struct SSkillRowView
{
    BYTE  byLevel;              // +0x00 compared between the attached skills (the highest wins)
    BYTE  reserved_01[0x7F];
    DWORD dwValue80;            // +0x80 CICharactor::GetHighestEffectValue
    DWORD dwParam84;            // +0x84 first of the parameters CICharactor::GetHighestEffectParameters returns
    BYTE  reserved_88[0x0C];
    DWORD dwParam94;            // +0x94 nonzero: the parameters are set
};
C_ASSERT(offsetof(SSkillRowView, dwValue80) == 0x80);
C_ASSERT(offsetof(SSkillRowView, dwParam84) == 0x84);
C_ASSERT(offsetof(SSkillRowView, dwParam94) == 0x94);
