#include "GameServer/GameMath.h"

#include <math.h>

const TOWN_POINT g_aTownPoint[2][3] =
{
    {
        { 0x62A8, 0, {  960.0f, 20.0f,  420.0f } },
        { 0x62A8, 0, {  958.0f, 60.0f, 1087.0f } },
        { 0x61A8, 0, {  951.0f, 20.0f,  170.0f } },
    },
    {
        { 0x6B4F, 0, { 1205.0f, 80.0f,  396.0f } },
        { 0x694D, 0, { 1466.0f, 79.0f, 1488.0f } },
        { 0x694D, 0, { 1466.0f, 79.0f, 1488.0f } },
    },
};

float Vec3_Length(const float* pVec)
{
    float fSquare = pVec[1] * pVec[1] + pVec[0] * pVec[0] + pVec[2] * pVec[2];
    return (float)sqrt(fSquare);
}

BOOL TownPoint_IsNear(BYTE byRace, const float* pPos, WORD wRegionID)
{
    for (int i = 0; i < 3; ++i)
    {
        const TOWN_POINT& point = g_aTownPoint[byRace][i];
        if (point.wRegionID != wRegionID)
            continue;
        float afDiff[3];
        afDiff[0] = point.afPos[0] - pPos[0];
        afDiff[1] = point.afPos[1] - pPos[1];
        afDiff[2] = point.afPos[2] - pPos[2];
        if (Vec3_Length(afDiff) <= 10.0f)
            return TRUE;
    }
    return FALSE;
}
