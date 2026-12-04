#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SGameProcessView: the object the global pointer 0x00EED870 holds (unported; the running game
// process / scene). Only the two fields CICPlayer reads are named. No sizeof claim.
struct SGameProcessView
{
    BYTE  reserved_000[0xE0];   // +0x000 .. +0x0DF
    int   nState;               // +0x0E0 6: CICPlayer::ApplySpawnPosition does not prepare the area
    BYTE  reserved_0E4[0x3C];   // +0x0E4 .. +0x11F
    void* pWeatherObjects;      // +0x120 receiver of TranslateWeatherObjects (0xA42D70)
};
C_ASSERT(offsetof(SGameProcessView, nState)          == 0x0E0);
C_ASSERT(offsetof(SGameProcessView, pWeatherObjects) == 0x120);
extern SGameProcessView* g_pGameProcess;   // 0x00EED870
