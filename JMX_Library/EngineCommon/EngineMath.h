#pragma once

#include <windows.h>

// EngineMath.h: the value types of the engine math (vector, matrix, plane, navigation triangle,
// object angle) and the small vector helpers. Shared code: no server headers. The binary has no
// names for these types; the names are ours (the client may alias them to the D3DX types later,
// in this one place).

// ---------------------------------------------------------------------------------------------
// Value types

// A 3D vector (0x0C): positions, directions and offsets everywhere (the client's D3DXVECTOR3 has
// the same layout).
struct Vector3
{
    float   x;              // +0
    float   y;              // +4
    float   z;              // +8

    // As D3DXVECTOR3: the vector as an array of three floats.
    operator float*()               { return &x; }
    operator const float*() const   { return &x; }
};

C_ASSERT(sizeof(Vector3) == 0x0C);

// A 3D vector of ints (0x0C): Vec3_ToInt writes it (the mover grid code).
struct Vector3i
{
    int     x;              // +0
    int     y;              // +4
    int     z;              // +8
};

C_ASSERT(sizeof(Vector3i) == 0x0C);

// A 4x4 matrix (0x40), D3D convention: row-major, rows 0 .. 2 the rotation, row 3 the
// translation; a point is a row vector multiplied from the left (the client's D3DXMATRIX).
struct Matrix44
{
    union
    {
        struct
        {
            float   _11, _12, _13, _14;
            float   _21, _22, _23, _24;
            float   _31, _32, _33, _34;
            float   _41, _42, _43, _44;
        };
        float   m[4][4];
    };
};

C_ASSERT(sizeof(Matrix44) == 0x40);

// A plane (0x10): a * x + b * y + c * z + d = 0 (a, b, c the normal).
struct Plane
{
    float   a;              // +0
    float   b;              // +4
    float   c;              // +8
    float   d;              // +C
};

C_ASSERT(sizeof(Plane) == 0x10);

// A triangle of a navigation mesh (0x40; sub_9BF8F0 reads floats 0 .. 8 the corners, 9 .. 11 the
// normal, 12 .. 15 the plane).
struct NavTriangle
{
    Vector3 v[3];           // +00 the corners
    Vector3 normal;         // +24
    Plane   plane;          // +30
};

C_ASSERT(sizeof(NavTriangle) == 0x40);

// The direction of an object (0x02): 0 .. 0xFFFF for 0 .. 2 pi.
typedef WORD ObjAngle;

C_ASSERT(sizeof(ObjAngle) == 0x02);

// ---------------------------------------------------------------------------------------------
// Vector helpers
//
// Vec3_Length, Vec3_Normalize and the Region_ functions below are defined at their addresses in
// SR_GameServer (AgentMsg.cpp, GObjRelationMgr.cpp); no shared code calls them.

// sub_405270: the length of a 3D vector (y * y + x * x + z * z, then the square root).
float Vec3_Length(const Vector3* pVec);

// sub_4328C0 (vector in esi): scales the vector to length 1; a length not above 0 makes it
// 0 / 0 / 0.
void Vec3_Normalize(Vector3* pVec);

// sub_997330 (out in eax, vector in edx, matrix in ecx): the point transformed by the 4x4 row
// matrix (rotation rows 0 .. 2, translation row 3; no division by w); returns pOut.
Vector3* Vec3_TransformCoord(Vector3* pOut, const Vector3* pVec, const Matrix44* pMatrix);

// sub_99EAD0 (out in edi, matrix in esi): the inverse of an affine 4x4 row matrix (column 3 must
// be 0 / 0 / 0 / 1 within 0.001, else pOut stays the identity; the determinant is not checked);
// returns pOut.
Matrix44* Matrix44_InverseAffine(Matrix44* pOut, const Matrix44* pMatrix);
// sub_99ED10 (out in esi, retn 4): the rotation about Y by fAngle radians; returns pOut (the
// result of the memset).
Matrix44* Matrix44_RotationY(Matrix44* pOut, float fAngle);
// sub_9BFB30 (plane in eax, pEnd in edx, pStart in ecx, out in esi): the point where the segment
// crosses the plane; 0 when both ends are on the same side (or one is on it).
int Plane_IntersectSegment(const Plane* pPlane, const Vector3* pEnd, const Vector3* pStart,
                           Vector3* pOut);
// sub_9BF8F0 (out in eax, pEnd in edx, pStart in ecx, triangle in edi): the segment crosses the
// triangle; pOut gets the crossing with the plane. Only al is the result (ah holds FPU status
// bits).
bool Triangle_IntersectSegment(Vector3* pOut, const Vector3* pEnd, const Vector3* pStart,
                               const NavTriangle* pTriangle);
// sub_9B6770 (pA in eax, pB in edx, pC in ecx): every angle of the triangle in the X / Z plane is
// at least 30 degrees (Vec3_Angle of the edge vectors; three unused calls come first).
BOOL Triangle_HasMinAngles(const Vector3* pA, const Vector3* pB, const Vector3* pC);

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
void Region_GetOffsetXZ(Vector3* pOut, const Vector3* pFrom, const Vector3* pTo,
                        const WORD* pFromRegion, const WORD* pToRegion);
// sub_430BA0 (out in eax, pTo in ecx, pFrom in esi): the same with the Y offset.
void Region_GetOffset(Vector3* pOut, const Vector3* pTo, const Vector3* pFrom,
                      const WORD* pFromRegion, const WORD* pToRegion);
// sub_430D40 (out in eax, pTo in ecx, pFrom in esi): Region_GetOffset that asserts (and leaves
// pOut as it is) when only one of the regions is a dungeon.
void Region_GetOffsetChecked(Vector3* pOut, const Vector3* pTo, const Vector3* pFrom,
                             const WORD* pFromRegion, const WORD* pToRegion);
// sub_430C70 (pFromRegion in ebx, pToRegion in edi, out in esi): the X / Z index difference of
// two field regions (pOut: two floats X, Z); REGION_FAR_DISTANCE twice when either is a dungeon.
void Region_GetIndexOffset(const WORD* pFromRegion, const WORD* pToRegion, float* pOut);
// sub_430CE0 (edi, esi): TRUE for two dungeon regions and for field regions at most one index
// apart on both axes; FALSE when only one is a dungeon.
BOOL Region_IsNear(const WORD* pRegion1, const WORD* pRegion2);
// sub_430E10 (position in ecx, region in edx): moves a field position that left its region back
// into 0 .. 1920 on X and Z, stepping the region indexes (dungeon regions stay as they are).
void Region_Normalize(Vector3* pPos, WORD* pRegion);

// sub_545450 (pA in eax, pB in ecx): the angle between two 3D vectors (radians, acos of the
// normalised dot product clamped to -1 .. 1). The copy in the binary sits in the AI
// code of SR_GameServer (AITactics_ExtRoutine.cpp range), but NavMesh_new calls it too
// (Triangle_HasMinAngles): a shared math function, defined in EngineMath.cpp.
float Vec3_Angle(const Vector3* pA, const Vector3* pB);
