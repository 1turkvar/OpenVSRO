#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SAllianceGuildView: the alliance guild record CCharacterDependentData::FindAllianceGuild (0x996E70,
// unported) returns. Read by CNIFAllianceSlot (name, member count) and CNIFMultiLetterSlot (name).
// Typed view; no sizeof claim.
struct SAllianceGuildView
{
    DWORD    dwGuildId;         // +0x00
    LWString strName;           // +0x04
    BYTE     byMemberCount;     // +0x20 shown after the "UIIT_STT_LV_LEVEL" text
};
C_ASSERT(offsetof(SAllianceGuildView, strName)       == 0x04);
C_ASSERT(offsetof(SAllianceGuildView, byMemberCount) == 0x20);
