#pragma once

#include <windows.h>                    // DWORD, C_ASSERT
#include <stddef.h>                     // offsetof
#include "EngineCommon/EngineMath.h"    // Vector3

// STrajectory: the homing flight of an absorption particle (stAbsorptionParticle +0x08). Its three
// functions (owner unresolved in the index: InitializeTrajectory 0x9EAAA0, UpdateTrajectory 0x9EAC50,
// TranslateTrajectory 0x9EB080) are unported and reached through typed externs by CICPlayer. Field
// names from the per-function analysis. The pool's destructor call on it is an empty function
// (nullsub_13), so the record has no destructor of its own.
struct STrajectory
{
    Vector3 vVelocity;  // +0x00
    Vector3 vPos;       // +0x0C the current position
    Vector3 vTarget;    // +0x18 where it flies to (re-aimed every frame)
    DWORD   dwState;    // +0x24 1 after InitializeTrajectory
    DWORD   dwElapsed;  // +0x28 ms
    DWORD   dwDelay;    // +0x2C ms before the homing starts
    float   fSpeed;     // +0x30
};
C_ASSERT(offsetof(STrajectory, vPos)    == 0x0C);
C_ASSERT(offsetof(STrajectory, vTarget) == 0x18);
C_ASSERT(offsetof(STrajectory, fSpeed)  == 0x30);
C_ASSERT(sizeof(STrajectory) == 0x34);
