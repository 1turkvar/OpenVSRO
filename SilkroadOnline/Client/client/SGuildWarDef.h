#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SGuildWarDef: the guild war record CCharacterDependentData::AddHostileGuild (0x999260) builds an
// SHostileGuildWar from ("!IsHostileGuild(sGuildWarDef.dwGuildWarID)"). The two sides are guild A /
// guild B; the entry takes the side that is not the local guild.
struct SGuildWarDef
{
    DWORD dwGuildWarID;   // +0x00
    DWORD dwValue04;      // +0x04 -> SHostileGuildWar::dwField3C
    BYTE  byWarFlag;      // +0x08 -> SHostileGuildWar::byWarFlag
    BYTE  abyReserved09[3];
    DWORD dwValue0C;      // +0x0C -> SHostileGuildWar::dwField38
    DWORD dwGuildIdA;     // +0x10
    DWORD dwGuildIdB;     // +0x14
    DWORD dwScoreA;       // +0x18
    DWORD dwScoreB;       // +0x1C
};
C_ASSERT(sizeof(SGuildWarDef) == 0x20);
C_ASSERT(offsetof(SGuildWarDef, byWarFlag)  == 0x08);
C_ASSERT(offsetof(SGuildWarDef, dwGuildIdA) == 0x10);
C_ASSERT(offsetof(SGuildWarDef, dwScoreB)   == 0x1C);
