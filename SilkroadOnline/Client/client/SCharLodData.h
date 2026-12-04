#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

// SCharLodData: the per-model record CICharactor holds at +0x728 (m_pLodData; type not yet named, no
// RTTI). It comes from the global-id hash map (FindInGlobalIdHashMap 0xA95D30, instance 0x0110AF80),
// keyed by the ref object id with the ref record as fallback (CICharactor::LoadReferenceData /
// ResetReferenceData; CIGIDObject::ChangeReferenceObject reads pSoundClass). Only the fields the
// ported code reads are named. No sizeof claim (used only through a pointer).
struct SCharLodData
{
    DWORD    dwKey;              // +0x00
    const LWString* pSoundClass; // +0x04  the effect-sound class of the model (the first part of its
                                 //        cue keys); copied into CICharactor::m_pSoundClass
    float    fHeight;            // +0x08  model height; CICharactor::GetScaledHeight multiplies it by the scale
    float    afEffectOffset[3];  // +0x0C  effect origin offset (CICharactor::ComputeEffectOrigin): x, height, distance
    BYTE     byRideMode;         // +0x18  CICharactor::m_byRideMode of the ride CICMonster::ReadSpawnData creates
    BYTE     reserved_19[0x0B];  // +0x19 .. +0x23
    LString* pRideModelFile;     // +0x24  model of the ride the character is spawned on (CICMonster::ReadSpawnData);
                                 //        non-NULL: a rider shows its ride (CICharactor::GetDisplayCharacter)
    BYTE     reserved_28[0x08];  // +0x28 .. +0x2F
    LString* pEffectBoneName;    // +0x30  bone of the effect origin (NULL = the model origin)
    LString* pSoundName;        // +0x34  looping sound of the model (played on load, stopped on removal)
    BYTE     reserved_38[1];     // +0x38
    BYTE     byFlags;            // +0x39  bit 0 (0x01): turns world option 25 on while the model lives;
                                 //        bit 2 (0x04): always full detail (LOD 0)
    BYTE     reserved_3A[2];     // +0x3A
    DWORD    dwSpawnEffectId;    // +0x3C  effect started on spawn (CICharactor::ApplySpawnPosition)
    short    nConfiguredHeight;  // +0x40  CICharactor::GetConfiguredHeight
};
C_ASSERT(offsetof(SCharLodData, pSoundClass)       == 0x04);
C_ASSERT(offsetof(SCharLodData, fHeight)           == 0x08);
C_ASSERT(offsetof(SCharLodData, afEffectOffset)    == 0x0C);
C_ASSERT(offsetof(SCharLodData, byRideMode)        == 0x18);
C_ASSERT(offsetof(SCharLodData, pRideModelFile)    == 0x24);
C_ASSERT(offsetof(SCharLodData, pEffectBoneName)   == 0x30);
C_ASSERT(offsetof(SCharLodData, pSoundName)        == 0x34);
C_ASSERT(offsetof(SCharLodData, byFlags)           == 0x39);
C_ASSERT(offsetof(SCharLodData, dwSpawnEffectId)   == 0x3C);
C_ASSERT(offsetof(SCharLodData, nConfiguredHeight) == 0x40);
