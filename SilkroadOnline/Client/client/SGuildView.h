#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString

// SGuildView: the guild record of a CICUser (CICUser +0x7C4, inlined getter 0x9DB0F0; unported).
// Typed view; no sizeof claim.
struct SGuildView
{
    DWORD    dwUnknown00;   // +0x00
    LWString strName;       // +0x04
    BYTE     reserved_20[0x10];
    DWORD    dwGuildId;     // +0x30
};
C_ASSERT(offsetof(SGuildView, strName)   == 0x04);
C_ASSERT(offsetof(SGuildView, dwGuildId) == 0x30);
