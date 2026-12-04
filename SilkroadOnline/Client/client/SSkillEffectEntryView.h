#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SSkillEffectEntryView: one 160-byte entry of a skill row's effect group (SSkillEffectGroupView::
// entries; the record is unported). CIParticleObj::OnCreate reads the repeat count of the first
// entry. Typed view of the element; the other fields are not named yet.
struct SSkillEffectEntryView
{
    BYTE  reserved_00[9];
    BYTE  byRepeatCount;        // +0x09 how many times the effect is started (CIParticleObj: particle count)
    BYTE  reserved_0A[0xA0 - 0x0A];
};
C_ASSERT(offsetof(SSkillEffectEntryView, byRepeatCount) == 0x09);
C_ASSERT(sizeof(SSkillEffectEntryView) == 0xA0);
