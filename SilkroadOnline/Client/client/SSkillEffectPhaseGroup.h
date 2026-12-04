#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector
#include "SSkillEffectPhase.h"

// SSkillEffectPhaseGroup: a group of effect entries of one phase of a skill effect definition
// (SSkillEffectDef::apPhaseGroups; created by the unported skill-effect readers, deleted by
// CGlobalEffectManager::ClearSkillEffectTables 0xA991C0). No RTTI; name ours.
struct SSkillEffectPhaseGroup
{
    DWORD                               dwValue00;   // +0x00 (not read by the ported code)
    LVector<SSkillEffectPhase>::Type    vecPhase;    // +0x04
};
C_ASSERT(sizeof(SSkillEffectPhaseGroup) == 0x14);
C_ASSERT(offsetof(SSkillEffectPhaseGroup, vecPhase) == 0x04);
