#include "GameServer/GameMath.h"

#include <math.h>
#include <stdlib.h>

#include "BSLib/BSDebug.h"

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

// sub_4328C0: a zero (or negative) length gives the scale 0, so the vector becomes 0 / 0 / 0.
void Vec3_Normalize(float* pVec)
{
    float fSquare = pVec[1] * pVec[1] + pVec[0] * pVec[0] + pVec[2] * pVec[2];
    float fLength = (float)sqrt(fSquare);
    float fScale = 0.0f;
    if (fLength > 0.0f)
        fScale = 1.0f / fLength;
    pVec[0] = pVec[0] * fScale;
    pVec[1] = fScale * pVec[1];
    pVec[2] = fScale * pVec[2];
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

// ---------------------------------------------------------------------------------------------
// Region coordinates

namespace
{

inline BOOL Region_IsDungeon(WORD wRegion)
{
    return (wRegion >> 15) != 0;
}

inline int Region_X(WORD wRegion)
{
    return (BYTE)wRegion;
}

inline int Region_Z(WORD wRegion)
{
    return (BYTE)(wRegion >> 8);
}

} // namespace

int Region_GetNeighborIndex(int nDX, int nDZ)
{
    if (abs(nDX) > 1 || abs(nDZ) > 1)
        BSAssertFail();
    if (nDX < 0 && nDZ < 0)
        return 0;
    if (nDX == 0 && nDZ < 0)
        return 1;
    if (nDX > 0 && nDZ < 0)
        return 2;
    if (nDX < 0 && nDZ == 0)
        return 3;
    if (nDX > 0 && nDZ == 0)
        return 4;
    if (nDX < 0 && nDZ > 0)
        return 5;
    if (nDX == 0 && nDZ > 0)
        return 6;
    if (nDX > 0 && nDZ > 0)
        return 7;
    return 8;
}

void Region_GetOffsetXZ(float* pOut, const float* pFrom, const float* pTo,
                        const WORD* pFromRegion, const WORD* pToRegion)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) != (wTo >> 15))
    {
        pOut[0] = REGION_FAR_DISTANCE;
        pOut[1] = REGION_FAR_DISTANCE;
        pOut[2] = REGION_FAR_DISTANCE;
        return;
    }
    if (Region_IsDungeon(wFrom))
    {
        pOut[0] = pTo[0] - pFrom[0];
        pOut[1] = 0.0f;
        pOut[2] = pTo[2] - pFrom[2];
        return;
    }
    int nDZ = Region_Z(wTo) - Region_Z(wFrom);
    int nDX = Region_X(wTo) - Region_X(wFrom);
    pOut[0] = (float)((double)nDX * REGION_SIZE + pTo[0] - pFrom[0]);
    pOut[1] = 0.0f;
    pOut[2] = (float)(REGION_SIZE * nDZ + pTo[2] - pFrom[2]);
}

void Region_GetOffset(float* pOut, const float* pTo, const float* pFrom,
                      const WORD* pFromRegion, const WORD* pToRegion)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) != (wTo >> 15))
    {
        pOut[0] = REGION_FAR_DISTANCE;
        pOut[1] = REGION_FAR_DISTANCE;
        pOut[2] = REGION_FAR_DISTANCE;
        return;
    }
    if (Region_IsDungeon(wFrom))
    {
        pOut[0] = pTo[0] - pFrom[0];
        pOut[1] = pTo[1] - pFrom[1];
        pOut[2] = pTo[2] - pFrom[2];
        return;
    }
    int nDZ = Region_Z(wTo) - Region_Z(wFrom);
    int nDX = Region_X(wTo) - Region_X(wFrom);
    pOut[0] = (float)((double)nDX * REGION_SIZE + pTo[0] - pFrom[0]);
    pOut[1] = pTo[1] - pFrom[1];
    pOut[2] = (float)(REGION_SIZE * nDZ + pTo[2] - pFrom[2]);
}

void Region_GetOffsetChecked(float* pOut, const float* pTo, const float* pFrom,
                             const WORD* pFromRegion, const WORD* pToRegion)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) != (wTo >> 15))
    {
        BSAssertFail();
        return;
    }
    if (Region_IsDungeon(wFrom))
    {
        pOut[0] = pTo[0] - pFrom[0];
        pOut[1] = pTo[1] - pFrom[1];
        pOut[2] = pTo[2] - pFrom[2];
        return;
    }
    int nDZ = Region_Z(wTo) - Region_Z(wFrom);
    int nDX = Region_X(wTo) - Region_X(wFrom);
    pOut[0] = (float)((double)nDX * REGION_SIZE + pTo[0] - pFrom[0]);
    pOut[1] = pTo[1] - pFrom[1];
    pOut[2] = (float)(REGION_SIZE * nDZ + pTo[2] - pFrom[2]);
}

void Region_GetIndexOffset(const WORD* pFromRegion, const WORD* pToRegion, float* pOut)
{
    WORD wFrom = *pFromRegion;
    WORD wTo = *pToRegion;
    if ((wFrom >> 15) == (wTo >> 15) && !Region_IsDungeon(wFrom))
    {
        pOut[0] = (float)(Region_X(wTo) - Region_X(wFrom));
        pOut[1] = (float)(Region_Z(wTo) - Region_Z(wFrom));
        return;
    }
    pOut[1] = REGION_FAR_DISTANCE;
    pOut[0] = REGION_FAR_DISTANCE;
}

BOOL Region_IsNear(const WORD* pRegion1, const WORD* pRegion2)
{
    WORD w1 = *pRegion1;
    WORD w2 = *pRegion2;
    if ((w1 >> 15) != (w2 >> 15))
        return FALSE;
    if (Region_IsDungeon(w1))
        return TRUE;
    if (abs(Region_X(w2) - Region_X(w1)) > 1)
        return FALSE;
    if (abs(Region_Z(w2) - Region_Z(w1)) > 1)
        return FALSE;
    return TRUE;
}

void Region_Normalize(float* pPos, WORD* pRegion)
{
    if (*pRegion & 0x8000)
        return;
    BYTE* pIndex = (BYTE*)pRegion;
    while (pPos[0] < 0.0f)
    {
        --pIndex[0];
        pPos[0] = (float)(pPos[0] + REGION_SIZE);
    }
    while (pPos[2] < 0.0f)
    {
        --pIndex[1];
        pPos[2] = (float)(pPos[2] + REGION_SIZE);
    }
    while (pPos[0] >= REGION_SIZE)
    {
        ++pIndex[0];
        pPos[0] = (float)(pPos[0] - REGION_SIZE);
    }
    while (pPos[2] >= REGION_SIZE)
    {
        ++pIndex[1];
        pPos[2] = (float)(pPos[2] - REGION_SIZE);
    }
}

float* Vec3_TransformCoord(float* pOut, const float* pVec, const float* pMatrix)
{
    pOut[0] = pMatrix[4] * pVec[1] + pVec[0] * pMatrix[0] + pMatrix[8] * pVec[2] + pMatrix[12];
    pOut[1] = pMatrix[1] * pVec[0] + pMatrix[5] * pVec[1] + pMatrix[9] * pVec[2] + pMatrix[13];
    pOut[2] = pMatrix[2] * pVec[0] + pMatrix[6] * pVec[1] + pMatrix[10] * pVec[2] + pMatrix[14];
    return pOut;
}
