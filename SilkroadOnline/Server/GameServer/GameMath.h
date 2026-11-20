#pragma once

#include <windows.h>

// Small vector helpers of SR_GameServer.

// sub_405270: the length of a 3D vector (y * y + x * x + z * z, then the square root).
float Vec3_Length(const float* pVec);

// The town points of the two races (0xADEC00, 48 bytes per race, 3 points of 16 bytes): region
// and position. The table has two rows; a race index beyond reads the data after it.
struct TOWN_POINT
{
    WORD    wRegionID;      // +0
    WORD    w02;            // +2
    float   afPos[3];       // +4
};

extern const TOWN_POINT g_aTownPoint[2][3];

// sub_4052A0 (the race in al, the position in ebx): TRUE when one of the race's town points is
// in the region and at most 10 away.
BOOL TownPoint_IsNear(BYTE byRace, const float* pPos, WORD wRegionID);
