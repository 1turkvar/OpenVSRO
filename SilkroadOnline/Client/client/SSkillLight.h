#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

// SSkillLight: one "#section light" row of textdata\skilleffect.txt, filed under its name in
// g_sSkillLightMap (the name of the original's assert; reader ReadSkillLightRecord 0xA9BA20,
// unported). Created with new and freed by CGlobalEffectManager::ClearSkillEffectTables 0xA991C0.
// No RTTI; name ours. Field names from the reader's columns.
struct SSkillLight
{
    BYTE    byType;           // +0x00 light type (enum column)
    BYTE    reserved_01[3];   // +0x01
    DWORD   dwColor;          // +0x04 packed colour
    float   fRange;           // +0x08 column value / 1000
    float   fValue0C;         // +0x0C
    float   fValue10;         // +0x10
};
C_ASSERT(sizeof(SSkillLight) == 0x14);
C_ASSERT(offsetof(SSkillLight, dwColor) == 0x04);
C_ASSERT(offsetof(SSkillLight, fRange)  == 0x08);
