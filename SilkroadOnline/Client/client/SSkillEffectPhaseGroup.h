#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector
#include "SSkillEffectPhase.h"

// SSkillEffectPhaseGroup: a group of effect entries of one phase of a skill effect definition
// (SSkillEffectDef::apPhaseGroups; created by the skill-effect readers, deleted by
// CGlobalEffectManager::ClearSkillEffectTables 0xA991C0). No RTTI; name ours.
struct SSkillEffectPhaseGroup
{
    bool                                bHasKeyEntry;   // +0x00 an entry has FLAG_KEY (FinalizeSkillEffectTables)
    BYTE                                abReserved01[3];
    LVector<SSkillEffectPhase>::Type    vecPhase;       // +0x04
};
C_ASSERT(sizeof(SSkillEffectPhaseGroup) == 0x14);
C_ASSERT(offsetof(SSkillEffectPhaseGroup, vecPhase) == 0x04);
