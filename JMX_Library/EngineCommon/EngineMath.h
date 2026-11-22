#pragma once

#include <windows.h>

// Small vector helpers of SR_GameServer.

// sub_405270: the length of a 3D vector (y * y + x * x + z * z, then the square root).
float Vec3_Length(const float* pVec);

// sub_4328C0 (vector in esi): scales the vector to length 1; a length not above 0 makes it
// 0 / 0 / 0.
void Vec3_Normalize(float* pVec);

// sub_997330 (out in eax, vector in edx, matrix in ecx): the point transformed by the 4x4 row
// matrix (rotation rows 0 .. 2, translation row 3; no division by w); returns pOut.
float* Vec3_TransformCoord(float* pOut, const float* pVec, const float* pMatrix);

// sub_99EAD0 (out in edi, matrix in esi): the inverse of an affine 4x4 row matrix (column 3 must
// be 0 / 0 / 0 / 1 within 0.001, else pOut stays the identity; the determinant is not checked);
// returns pOut.
float* Matrix44_InverseAffine(float* pOut, const float* pMatrix);
// sub_99ED10 (out in esi, retn 4): the rotation about Y by fAngle radians; returns pOut (the
// result of the memset).
float* Matrix44_RotationY(float* pOut, float fAngle);
// sub_9BFB30 (plane in eax, pEnd in edx, pStart in ecx, out in esi): the point where the segment
// crosses the plane (a, b, c, d); 0 when both ends are on the same side (or one is on it).
int Plane_IntersectSegment(const float* pPlane, const float* pEnd, const float* pStart,
                           float* pOut);
// sub_9BF8F0 (out in eax, pEnd in edx, pStart in ecx, triangle in edi): the segment crosses the
// triangle (floats 0 .. 8 the corners, 9 .. 11 the normal, 12 .. 15 the plane); pOut gets the
// crossing with the plane. Only al is the result (ah holds FPU status bits).
bool Triangle_IntersectSegment(float* pOut, const float* pEnd, const float* pStart,
                               const float* pTriangle);
// sub_9B6770 (pA in eax, pB in edx, pC in ecx): every angle of the triangle in the X / Z plane is
// at least 30 degrees (Vec3_Angle of the edge vectors; three unused calls come first).
BOOL Triangle_HasMinAngles(const float* pA, const float* pB, const float* pC);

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

// ---------------------------------------------------------------------------------------------
// Region coordinates. A region ID keeps the X index in the low byte and the Z index in the high
// byte; bit 15 marks a dungeon region, whose positions are not split into 1920-unit cells.

// 1e38 (0xB45C44): the offset between a field and a dungeon region.
const float REGION_FAR_DISTANCE = 9.9999997e37f;
// 1920.0 (0xB45AD0): the edge of a field region.
const double REGION_SIZE = 1920.0;

// sub_430900 (dx in edi, dz in esi; each -1 .. 1, asserted): the neighbour index 0 .. 7 of the
// step (row by row from -1 / -1, the centre left out), 8 for 0 / 0.
int Region_GetNeighborIndex(int nDX, int nDZ);
// sub_430AD0 (out in eax, pFrom in edi, pTo in esi): the X / Z offset from pFrom in
// *pFromRegion to pTo in *pToRegion (Y 0); REGION_FAR_DISTANCE three times when only one of
// them is a dungeon.
void Region_GetOffsetXZ(float* pOut, const float* pFrom, const float* pTo,
                        const WORD* pFromRegion, const WORD* pToRegion);
// sub_430BA0 (out in eax, pTo in ecx, pFrom in esi): the same with the Y offset.
void Region_GetOffset(float* pOut, const float* pTo, const float* pFrom,
                      const WORD* pFromRegion, const WORD* pToRegion);
// sub_430D40 (out in eax, pTo in ecx, pFrom in esi): Region_GetOffset that asserts (and leaves
// pOut as it is) when only one of the regions is a dungeon.
void Region_GetOffsetChecked(float* pOut, const float* pTo, const float* pFrom,
                             const WORD* pFromRegion, const WORD* pToRegion);
// sub_430C70 (pFromRegion in ebx, pToRegion in edi, out in esi): the X / Z index difference of
// two field regions; REGION_FAR_DISTANCE twice when either is a dungeon.
void Region_GetIndexOffset(const WORD* pFromRegion, const WORD* pToRegion, float* pOut);
// sub_430CE0 (edi, esi): TRUE for two dungeon regions and for field regions at most one index
// apart on both axes; FALSE when only one is a dungeon.
BOOL Region_IsNear(const WORD* pRegion1, const WORD* pRegion2);
// sub_430E10 (position in ecx, region in edx): moves a field position that left its region back
// into 0 .. 1920 on X and Z, stepping the region indexes (dungeon regions stay as they are).
void Region_Normalize(float* pPos, WORD* pRegion);

// The angle between two 3D vectors (radians); Triangle_HasMinAngles calls it. The definition
// is at its address in SR_GameServer (AITactics_ExtRoutine.cpp).
float Vec3_Angle(const float* pA, const float* pB);

// The place of an object (+0x7C, 0x18 bytes; sub_4115D0 copies it).
struct GOBJ_PLACE
{
    DWORD   dw00;           // +00
    DWORD   dw04;           // +04
    WORD    wRegionID;      // +08 (x in the low byte, y in the high byte)
    WORD    w0A;            // +0A
    float   x;              // +0C
    float   y;              // +10
    float   z;              // +14
};

C_ASSERT(sizeof(GOBJ_PLACE) == 0x18);
