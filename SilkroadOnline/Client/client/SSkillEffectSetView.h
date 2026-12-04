#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector
#include "SSkillEffectGroupView.h"

// SSkillEffectSetView: the effect groups of a skill row (SSkillRowView::pEffectSet +0xD4; unported).
// Typed view: only the group vector is named.
struct SSkillEffectSetView
{
    LVector<SSkillEffectGroupView*>::Type   groups;        // +0x00
};
C_ASSERT(offsetof(SSkillEffectSetView, groups) == 0x00);
