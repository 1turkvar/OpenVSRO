#include "EngineCommon/EngineMath.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "BSLib/BSDebug.h"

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

}  // namespace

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
