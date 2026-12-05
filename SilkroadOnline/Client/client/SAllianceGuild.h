#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SAllianceGuild: a guild of the local alliance (the value of SGuildInfo::mapAllianceGuilds,
// operator new 0x48, CharacterDependentData.cpp). Constructor 0x98C920, destructor 0x98AF80 (the two
// names). Read by CNIFAllianceSlot (name, member count) and CNIFMultiLetterSlot (name).
struct SAllianceGuild
{
    // 0x98C920
    SAllianceGuild() : dwGuildId(0), byMemberCount(0), dwValue40(0), byValue44(0) {}

    DWORD    dwGuildId;         // +0x00 the map key
    LWString strName;           // +0x04
    BYTE     byMemberCount;     // +0x20 shown after the "UIIT_STT_LV_LEVEL" text (SetAllianceGuildByteField32)
    BYTE     abyReserved21[3];  // +0x21
    LWString strMasterName;     // +0x24 the second name of AddAllianceGuild
    DWORD    dwValue40;         // +0x40
    BYTE     byValue44;         // +0x44 (SetAllianceGuildByteField68)
    BYTE     abyReserved45[3];  // +0x45
};
C_ASSERT(sizeof(SAllianceGuild) == 0x48);
C_ASSERT(offsetof(SAllianceGuild, strName)       == 0x04);
C_ASSERT(offsetof(SAllianceGuild, byMemberCount) == 0x20);
C_ASSERT(offsetof(SAllianceGuild, strMasterName) == 0x24);
C_ASSERT(offsetof(SAllianceGuild, dwValue40)     == 0x40);
C_ASSERT(offsetof(SAllianceGuild, byValue44)     == 0x44);
