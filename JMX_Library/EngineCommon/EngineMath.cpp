#include "EngineCommon/EngineMath.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GameAI.h"                 // Vec3_Angle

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

float* Matrix44_InverseAffine(float* pOut, const float* m)
{
    memset(pOut, 0, 0x40);
    pOut[15] = 1.0f;
    pOut[10] = 1.0f;
    pOut[5] = 1.0f;
    pOut[0] = 1.0f;
    // A NaN passes each test.
    float fDiff = (float)(m[15] - 1.0);
    fDiff = (float)fabs(fDiff);
    if (fDiff > 0.001f)
        return pOut;
    fDiff = (float)fabs(m[3]);
    if (fDiff > 0.001f)
        return pOut;
    fDiff = (float)fabs(m[7]);
    if (fDiff > 0.001f)
        return pOut;
    fDiff = (float)fabs(m[11]);
    if (fDiff > 0.001f)
        return pOut;

    double dC0 = (double)m[10] * m[5] - (double)m[9] * m[6];
    double dC1 = (double)m[10] * m[4] - (double)m[8] * m[6];
    double dC2 = (double)m[9] * m[4] - (double)m[8] * m[5];
    float fInvDet = (float)(1.0 / (m[0] * dC0 - m[1] * dC1 + m[2] * dC2));
    float f00 = (float)(dC0 * fInvDet);
    pOut[0] = f00;
    float fNegInvDet = -fInvDet;
    float f01 = (float)(((double)m[10] * m[1] - (double)m[9] * m[2]) * fNegInvDet);
    pOut[1] = f01;
    float f02 = (float)(((double)m[6] * m[1] - (double)m[5] * m[2]) * fInvDet);
    pOut[2] = f02;
    pOut[3] = 0.0f;
    float f10 = (float)(dC1 * fNegInvDet);
    pOut[4] = f10;
    float f11 = (float)(((double)m[10] * m[0] - (double)m[8] * m[2]) * fInvDet);
    pOut[5] = f11;
    float f12 = (float)(((double)m[6] * m[0] - (double)m[4] * m[2]) * fNegInvDet);
    pOut[6] = f12;
    pOut[7] = 0.0f;
    float f20 = (float)(dC2 * fInvDet);
    pOut[8] = f20;
    float f21 = (float)(fNegInvDet * ((double)m[9] * m[0] - (double)m[8] * m[1]));
    pOut[9] = f21;
    float f22 = (float)(fInvDet * ((double)m[5] * m[0] - (double)m[4] * m[1]));
    pOut[10] = f22;
    pOut[11] = 0.0f;
    pOut[12] = (float)-((double)f10 * m[13] + (double)m[12] * f00 + (double)m[14] * f20);
    pOut[13] = (float)-((double)f11 * m[13] + (double)m[12] * f01 + (double)m[14] * f21);
    pOut[14] = (float)-((double)f12 * m[13] + (double)m[12] * f02 + (double)m[14] * f22);
    pOut[15] = 1.0f;
    return pOut;
}

float* Matrix44_RotationY(float* pOut, float fAngle)
{
    float fSin = (float)sin((double)fAngle);
    float fCos = (float)cos((double)fAngle);
    memset(pOut, 0, 0x40);
    pOut[15] = 1.0f;
    pOut[5] = 1.0f;
    pOut[0] = fCos;
    pOut[2] = fSin;
    pOut[8] = -fSin;
    pOut[10] = fCos;
    return pOut;
}

int Plane_IntersectSegment(const float* pPlane, const float* pEnd, const float* pStart,
                           float* pOut)
{
    float fStart = pStart[0] * pPlane[0] + pStart[1] * pPlane[1] + pStart[2] * pPlane[2]
                 + pPlane[3];
    float fEnd = pEnd[0] * pPlane[0] + pEnd[1] * pPlane[1] + pEnd[2] * pPlane[2] + pPlane[3];
    // Only a product below 0 goes on (0 and NaN return).
    if (!((double)fEnd * fStart < 0.0))
        return 0;
    float fAbsStart = (float)fabs(fStart);
    float fAbsEnd = (float)fabs(fEnd);
    float fSum = fAbsEnd + fAbsStart;
    float fT = fAbsStart / fSum;
    float fDX = pEnd[0] - pStart[0];
    float fDY = pEnd[1] - pStart[1];
    float fDZ = pEnd[2] - pStart[2];
    float fStepX = fDX * fT;
    float fStepY = fDY * fT;
    float fStepZ = fT * fDZ;
    float fX = pStart[0] + fStepX;
    float fY = fStepY + pStart[1];
    float fZ = pStart[2] + fStepZ;
    pOut[0] = fX;
    pOut[1] = fY;
    pOut[2] = fZ;
    return 1;
}

namespace
{

// One edge test of Triangle_IntersectSegment: the side of pPoint against the edge pFrom - pTo
// (the cross product of the normal and the edge, dotted with pPoint - pFrom; the floats are
// stored as the binary does).
float Triangle_EdgeSide(const float* pTriangle, const float* pFrom, const float* pTo,
                        const float* pPoint)
{
    const float* pNormal = pTriangle + 9;
    float fEX = pTo[0] - pFrom[0];
    float fEY = pTo[1] - pFrom[1];
    float fEZ = pTo[2] - pFrom[2];
    float fCX = pNormal[1] * fEZ - pNormal[2] * fEY;
    float fCY = pNormal[2] * fEX - fEZ * pNormal[0];
    float fCZ = fEY * pNormal[0] - fEX * pNormal[1];
    float fDX = pPoint[0] - pFrom[0];
    float fDY = pPoint[1] - pFrom[1];
    float fDZ = pPoint[2] - pFrom[2];
    float fSide = fDY * fCY + fDX * fCX + fDZ * fCZ;
    return fSide;
}

} // namespace

bool Triangle_IntersectSegment(float* pOut, const float* pEnd, const float* pStart,
                               const float* pTriangle)
{
    if (!Plane_IntersectSegment(pTriangle + 12, pEnd, pStart, pOut))
        return false;
    // A NaN side passes each test.
    if (Triangle_EdgeSide(pTriangle, pTriangle + 0, pTriangle + 3, pOut) < 0.0)
        return false;
    if (Triangle_EdgeSide(pTriangle, pTriangle + 3, pTriangle + 6, pOut) < 0.0)
        return false;
    return !(Triangle_EdgeSide(pTriangle, pTriangle + 6, pTriangle + 0, pOut) < 0.0);
}

BOOL Triangle_HasMinAngles(const float* pA, const float* pB, const float* pC)
{
    float afCB[3];
    float afAC[3];
    float afBA[3];
    afCB[0] = pC[0] - pB[0];
    afCB[2] = pC[2] - pB[2];
    afAC[0] = pA[0] - pC[0];
    afAC[2] = pA[2] - pC[2];
    afBA[0] = pB[0] - pA[0];
    afBA[2] = pB[2] - pA[2];
    afBA[1] = 0.0f;
    afAC[1] = 0.0f;
    afCB[1] = 0.0f;
    Vec3_Angle(afAC, afCB);
    Vec3_Angle(afBA, afAC);
    Vec3_Angle(afCB, afBA);
    // 30 degrees (0.5235988f); a NaN angle passes.
    if (Vec3_Angle(afAC, afCB) < 0.52359879f)
        return FALSE;
    if (Vec3_Angle(afBA, afAC) < 0.52359879f)
        return FALSE;
    if (Vec3_Angle(afCB, afBA) < 0.52359879f)
        return FALSE;
    return TRUE;
}
