#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString, LVector

struct IDirect3DTexture9;
struct SSkillEffectPhase;
struct SSkillEffectPhaseGroup;

// SSkillEffectDef: the 0xFC-byte skill effect definition of the "#section skilleffectset" /
// "skillaniset" rows of textdata\skilleffect.txt (created zeroed by CreateSkillEffectRecord 0xA9C090
// for ReadSkillEffectRecord 0xA9C470 / ReadSkillObjectEffectRecord 0xA9D0F0), filed by name in
// g_sSkillEffMapStr and by id in the skill-effect table, freed by ClearSkillEffectTables 0xA991C0.
// Trivially destructible (freed with operator delete; the LString* members are not freed). No
// RTTI; name ours. Only the fields the ported code uses are named.
struct SSkillEffectDef
{
    enum { PHASE_COUNT = 10 };

    BYTE                                    reserved_00[0x7A];   // +0x00 (+0x04 name ...)
    BYTE                                    byKeyEntryCount;     // +0x7A entries with FLAG_KEY (FinalizeSkillEffectTables)
    BYTE                                    reserved_7B[0x19];   // +0x7B
    LString*                                pTextureName;        // +0x94 texture of Particles.pk2
    IDirect3DTexture9*                      pTexture;            // +0x98 non-NULL: pTextureName is held in the particle cache
    BYTE                                    reserved_9C[0x20];   // +0x9C
    LVector<SSkillEffectPhaseGroup*>::Type* apPhaseGroups[PHASE_COUNT]; // +0xBC per phase, NULL when none
    BYTE                                    reserved_E4[0x10];   // +0xE4
    SSkillEffectPhase*                      pLightPhase;         // +0xF4 the last entry of type 7..11
    BYTE                                    reserved_F8[4];      // +0xF8
};
C_ASSERT(sizeof(SSkillEffectDef) == 0xFC);
C_ASSERT(offsetof(SSkillEffectDef, byKeyEntryCount) == 0x7A);
C_ASSERT(offsetof(SSkillEffectDef, pTextureName)    == 0x94);
C_ASSERT(offsetof(SSkillEffectDef, pTexture)        == 0x98);
C_ASSERT(offsetof(SSkillEffectDef, apPhaseGroups)   == 0xBC);
C_ASSERT(offsetof(SSkillEffectDef, pLightPhase)     == 0xF4);
