#pragma once

#include <windows.h>

// SSkillEffectPhase: one 0xA0-byte effect entry of a skill effect phase group (SSkillEffectPhaseGroup;
// filled by ReadSkillEffectRecord 0xA9C470 / ReadSkillObjectEffectRecord 0xA9D0F0 and post-processed
// by FinalizeSkillEffectTables 0xA95310, all unported). Trivially destructible: the phase vectors
// free their storage without destroying elements. No RTTI; name ours. Only the size is pinned until
// the readers are ported.
struct SSkillEffectPhase
{
    BYTE abData[0xA0];        // +0x00 (+0x02 flags, +0x0E type, +0x40 / +0x58 pointers, +0x48 / +0x60 float[3])
};
C_ASSERT(sizeof(SSkillEffectPhase) == 0xA0);
