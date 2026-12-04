#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LString / LWString

// SClientSettingsView: a minimal view of the client's global settings object at 0xEED578 (unported;
// reached through the inlined accessor 0x4F9CA0). Only the fields CIObject::Render's LOD pick and the
// title screen (CPSTitle) read / write are named. No sizeof claim (used only by address).
struct SClientSettingsView
{
    BYTE     reserved_000[0x10];    // +0x000
    LWString strAccountId;          // +0x010  the account name CPSTitle puts into the login form (control 41)
    DWORD    dwSelectedShardId;     // +0x02C  shard of the last login request (CPSTitle::RequestLogin)
    LWString strRecentServer;       // +0x030  the selected / most recent server name (registry RECENTSERVER)
    BYTE     reserved_04C[0x58];    // +0x04C
    LString  strMediaPath;          // +0x0A4  the media path other modules read
    BYTE     reserved_0C0[0x30];    // +0x0C0
    DWORD    dwClientVersion;       // +0x0F0  the title screen shows "Ver %d.%03d" of (value + 1000)
    BYTE     reserved_0F4[0x35];    // +0x0F4
    BYTE     byLoginOption129;      // +0x129  CPSTitle::RequestLogin: 0 for a "#$T" tagged server, else 1
    BYTE     bTaggedServerLogin;    // +0x12A  the chosen server carried the "#$T" tag (service mode 0 only)
    BYTE     bShardSelected;        // +0x12B  RequestLogin found the server name in the list
    BYTE     reserved_12C;          // +0x12C
    BYTE     byLoginOption12D;      // +0x12D  as +0x129
    BYTE     byLoginOption12E;      // +0x12E  as +0x129
    BYTE     bLodDebug;             // +0x12F  with bLodDebugTarget: log the selected object's LOD change
    BYTE     bLodDebugTarget;       // +0x130
    BYTE     reserved_131[3];       // +0x131
    float    fLodHeightFactor;      // +0x134  LOD scale = factor * scaled height + bias
    float    fLodHeightBias;        // +0x138
    LString  strDebugText;          // +0x13C  last debug line (the LOD log target)
    BYTE     reserved_158[8];       // +0x158
    int      nServiceMode;          // +0x160  service / start mode: 1 shows the pre-logo (CPSLogo); CPSTitle
                                    //         tests 1 / 3 / 5 and 0 (the server list status texts),
                                    //         CCOSDataMgr 3
    BYTE     reserved_164[0x70];    // +0x164
    LString  strTitleMusic;         // +0x1D4  the looping sound of the title screen
};
C_ASSERT(offsetof(SClientSettingsView, strAccountId)       == 0x010);
C_ASSERT(offsetof(SClientSettingsView, dwSelectedShardId)  == 0x02C);
C_ASSERT(offsetof(SClientSettingsView, strRecentServer)    == 0x030);
C_ASSERT(offsetof(SClientSettingsView, strMediaPath)       == 0x0A4);
C_ASSERT(offsetof(SClientSettingsView, dwClientVersion)    == 0x0F0);
C_ASSERT(offsetof(SClientSettingsView, byLoginOption129)   == 0x129);
C_ASSERT(offsetof(SClientSettingsView, bTaggedServerLogin) == 0x12A);
C_ASSERT(offsetof(SClientSettingsView, bShardSelected)     == 0x12B);
C_ASSERT(offsetof(SClientSettingsView, byLoginOption12D)   == 0x12D);
C_ASSERT(offsetof(SClientSettingsView, byLoginOption12E)   == 0x12E);
C_ASSERT(offsetof(SClientSettingsView, bLodDebug)          == 0x12F);
C_ASSERT(offsetof(SClientSettingsView, bLodDebugTarget)    == 0x130);
C_ASSERT(offsetof(SClientSettingsView, fLodHeightFactor)   == 0x134);
C_ASSERT(offsetof(SClientSettingsView, fLodHeightBias)     == 0x138);
C_ASSERT(offsetof(SClientSettingsView, strDebugText)       == 0x13C);
C_ASSERT(offsetof(SClientSettingsView, nServiceMode)       == 0x160);
C_ASSERT(offsetof(SClientSettingsView, strTitleMusic)      == 0x1D4);
