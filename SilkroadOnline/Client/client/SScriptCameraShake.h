#pragma once

#include <windows.h>
#include <stddef.h>

// SScriptCameraShake: the camera shake of a CGScript (+0x19C; no RTTI, name ours; S_CameraShake). While
// bActive, CGScript's timer 2 advances it (UpdateCameraShake 0x504A00) and Update adds the offsets to the
// script camera's look-at point. sizeof 0x1C.
struct SScriptCameraShake
{
    // 0x507250 (the constructor) / 0x5049E0 (index ResetShakeOffsets): everything 0.
    SScriptCameraShake() { Reset(); }
    void Reset()
    {
        bActive = 0;
        dw04 = 0;
        dw08 = 0;
        dw0C = 0;
        dw10 = 0;
        fOffsetX = 0.0f;
        fOffsetY = 0.0f;
    }

    DWORD bActive;        // +0x00
    DWORD dw04;           // +0x04 the shake state UpdateCameraShake keeps (S_CameraShake)
    DWORD dw08;           // +0x08
    DWORD dw0C;           // +0x0C
    DWORD dw10;           // +0x10
    float fOffsetX;       // +0x14 added to the look-at x / y every frame
    float fOffsetY;       // +0x18
};

C_ASSERT(offsetof(SScriptCameraShake, fOffsetX) == 0x14);
C_ASSERT(sizeof(SScriptCameraShake) == 0x1C);

// 0x504A00 (free, index UpdateCameraShake; unported): advance the shake by dwDeltaMs.
extern void (__thiscall* SScriptCameraShake_Update)(SScriptCameraShake* pShake, DWORD dwDeltaMs);  // 0x504A00
