#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector
#include "SSkillEffectEntryView.h"

// SSkillEffectGroupView: one effect group of a skill row (SSkillEffectSetView::groups; unported).
// Typed view: only the entry vector is named.
struct SSkillEffectGroupView
{
    DWORD                                   dwUnknown00;   // +0x00
    LVector<SSkillEffectEntryView>::Type    entries;       // +0x04 the 160-byte entries
};
C_ASSERT(offsetof(SSkillEffectGroupView, entries) == 0x04);
