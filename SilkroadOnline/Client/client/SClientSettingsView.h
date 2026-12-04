#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LString

// SClientSettingsView: a minimal view of the client's global settings object at 0xEED578 (unported;
// reached through the inlined accessor 0x4F9CA0; +0xA4 is the media path other modules read). Only the
// fields CIObject::Render's LOD pick reads/writes are named. No sizeof claim (used only by address).
struct SClientSettingsView
{
    BYTE     reserved_000[0x12F];   // +0x000 .. +0x12E
    BYTE     bLodDebug;             // +0x12F  with bLodDebugTarget: log the selected object's LOD change
    BYTE     bLodDebugTarget;       // +0x130
    BYTE     reserved_131[3];       // +0x131
    float    fLodHeightFactor;      // +0x134  LOD scale = factor * scaled height + bias
    float    fLodHeightBias;        // +0x138
    LString  strDebugText;          // +0x13C  last debug line (the LOD log target)
    BYTE     reserved_158[8];       // +0x158
    int      nServiceMode;          // +0x160  service / start mode: 1 shows the pre-logo (CPSLogo); CPSTitle
                                    //         tests 1 and 5, CCOSDataMgr 3
};
C_ASSERT(offsetof(SClientSettingsView, bLodDebug)        == 0x12F);
C_ASSERT(offsetof(SClientSettingsView, bLodDebugTarget)  == 0x130);
C_ASSERT(offsetof(SClientSettingsView, fLodHeightFactor) == 0x134);
C_ASSERT(offsetof(SClientSettingsView, fLodHeightBias)   == 0x138);
C_ASSERT(offsetof(SClientSettingsView, strDebugText)     == 0x13C);
C_ASSERT(offsetof(SClientSettingsView, nServiceMode)     == 0x160);
