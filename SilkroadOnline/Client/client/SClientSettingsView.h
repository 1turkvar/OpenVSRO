#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LString

// SClientSettingsView: a minimal view of the client's global settings object at 0xEED578 (unported;
// reached through the inlined accessor 0x4F9CA0; +0xA4 is the media path other modules read). Only the
// fields CIObject::Render's LOD pick reads/writes and the ones WinMain / the crash filter (client.cpp)
// use are named. No sizeof claim (used only by address).
struct SClientSettingsView
{
    BYTE     reserved_000[0xC0];    // +0x000 .. +0x0BF
    LString  strGraphicDriverDate;  // +0x0C0  appended to the crash report after "Graphic Driver Date : "
    BYTE     reserved_0DC[0x14];    // +0x0DC
    DWORD    dwValue0F0;            // +0x0F0  its last decimal digit starts the crash dump file name
    BYTE     reserved_0F4[0x24];    // +0x0F4
    DWORD    dwValue118;            // +0x118  crash dump file name and the first SilkErrSender argument
    BYTE     reserved_11C[0x13];    // +0x11C .. +0x12E
    BYTE     bLodDebug;             // +0x12F  with bLodDebugTarget: log the selected object's LOD change
    BYTE     bLodDebugTarget;       // +0x130
    BYTE     reserved_131[3];       // +0x131
    float    fLodHeightFactor;      // +0x134  LOD scale = factor * scaled height + bias
    float    fLodHeightBias;        // +0x138
    LString  strDebugText;          // +0x13C  last debug line (the LOD log target)
    BYTE     reserved_158[8];       // +0x158
    DWORD    dwValue160;            // +0x160  set to 5 by WinMain; the second SilkErrSender argument
};
C_ASSERT(offsetof(SClientSettingsView, strGraphicDriverDate) == 0x0C0);
C_ASSERT(offsetof(SClientSettingsView, dwValue0F0)       == 0x0F0);
C_ASSERT(offsetof(SClientSettingsView, dwValue118)       == 0x118);
C_ASSERT(offsetof(SClientSettingsView, dwValue160)       == 0x160);
C_ASSERT(offsetof(SClientSettingsView, bLodDebug)        == 0x12F);
C_ASSERT(offsetof(SClientSettingsView, bLodDebugTarget)  == 0x130);
C_ASSERT(offsetof(SClientSettingsView, fLodHeightFactor) == 0x134);
C_ASSERT(offsetof(SClientSettingsView, fLodHeightBias)   == 0x138);
C_ASSERT(offsetof(SClientSettingsView, strDebugText)     == 0x13C);
