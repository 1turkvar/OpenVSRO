#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

struct SSkillEffectSetView;

// SSkillRowView: the fields of the skill table row (GetSkillData 0xA95DC0; CIDecoSkill +0x60) that
// CICharactor's effect queries read. Unported; typed view. No sizeof claim (used through a pointer).
struct SSkillRowView
{
    BYTE  byLevel;              // +0x00 compared between the attached skills (the highest wins)
    BYTE  reserved_01[0x7F];
    DWORD dwValue80;            // +0x80 CICharactor::GetHighestEffectValue
    DWORD dwParam84;            // +0x84 first of the parameters CICharactor::GetHighestEffectParameters returns
    // The weapon afterimage of the row (CICUser::OnPendingStateEntered passes them to the model's
    // StartFirstAfterimage / StartSecondAfterimage).
    BYTE  byAfterimageKey;      // +0x88
    BYTE  reserved_89[3];
    DWORD dwAfterimage8C;       // +0x8C
    DWORD dwAfterimage90;       // +0x90
    DWORD dwParam94;            // +0x94 nonzero: the parameters are set
    DWORD dwAfterimage98;       // +0x98
    BYTE  reserved_9C[0xD4 - 0x9C];
    // The effect groups of the row (CIParticleObj::OnCreate reads the repeat count of the first entry
    // of the first group).
    SSkillEffectSetView* pEffectSet;   // +0xD4
};
C_ASSERT(offsetof(SSkillRowView, dwValue80) == 0x80);
C_ASSERT(offsetof(SSkillRowView, dwParam84) == 0x84);
C_ASSERT(offsetof(SSkillRowView, byAfterimageKey) == 0x88);
C_ASSERT(offsetof(SSkillRowView, dwAfterimage8C)  == 0x8C);
C_ASSERT(offsetof(SSkillRowView, dwAfterimage90)  == 0x90);
C_ASSERT(offsetof(SSkillRowView, dwParam94) == 0x94);
C_ASSERT(offsetof(SSkillRowView, dwAfterimage98)  == 0x98);
C_ASSERT(offsetof(SSkillRowView, pEffectSet)      == 0xD4);
