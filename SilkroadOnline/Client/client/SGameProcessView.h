#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CGWeatherManager;

// SGameProcessView: the object the global pointer 0x00EED870 holds (unported; the running game
// process / scene). Only the fields CICPlayer and CNetProcessIn use are named. No sizeof claim.
struct SGameProcessView
{
    BYTE  reserved_000[0xE0];   // +0x000 .. +0x0DF
    int   nState;               // +0x0E0 6: CICPlayer::ApplySpawnPosition does not prepare the area
    BYTE  reserved_0E4[0x3C];   // +0x0E4 .. +0x11F
    CGWeatherManager* pWeatherObjects;   // +0x120 the weather manager entity
    // The local time and the weather of the CNetProcessIn handlers 0x3020 / 0x3027 / 0x3809.
    DWORD dwLocalRealTime;      // +0x124 the timer interval (0x3020 sets 30)
    WORD  wLocalDay;            // +0x128
    BYTE  byLocalHour;          // +0x12A
    BYTE  byLocalMinute;        // +0x12B
    BYTE  reserved_12C;         // +0x12C
    BYTE  byWeatherType;        // +0x12D 1 / 2 / 3 (anything else is stored as 1)
    BYTE  byWeatherIntensity;   // +0x12E
};
C_ASSERT(offsetof(SGameProcessView, nState)          == 0x0E0);
C_ASSERT(offsetof(SGameProcessView, pWeatherObjects) == 0x120);
C_ASSERT(offsetof(SGameProcessView, dwLocalRealTime) == 0x124);
C_ASSERT(offsetof(SGameProcessView, wLocalDay)       == 0x128);
C_ASSERT(offsetof(SGameProcessView, byLocalMinute)   == 0x12B);
C_ASSERT(offsetof(SGameProcessView, byWeatherType)   == 0x12D);
C_ASSERT(offsetof(SGameProcessView, byWeatherIntensity) == 0x12E);
extern SGameProcessView* g_pGameProcess;   // 0x00EED870
