#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "EngineCommon/EngineMath.h"
#include "NavMesh_new/RTNavCellTri.h"
#include "NavMesh_new/RTNavMesh.h"

// NavMeshBuild.h: small helpers of the navigation mesh builder of the map loader (sub_9B6DE0,
// chunk 106). The two record types are elements of the builder's vectors (60 and 140 bytes);
// their other members and real names come with that chunk.

// A 60-byte record of the builder (vector of 0x3C-byte elements; the region manager's
// sub_98D2C0 resizes one, chunk 106): an edge of the object mesh (two corners, two cells, the
// cached X-Z line +1C of sub_9C00C0). The implicit copy constructor (sub_9931F0) and
// assignment (sub_98D600) copy the members one by one.
struct SNavBuildRecord3C
{
    // sub_9C0050 (record in eax; the default value of the vector's resize sub_98D9C0): clears
    // the corners, adw0C, by34 and byUsed; byKind, by18 and adw1C are left as they are.
    SNavBuildRecord3C();

    // sub_9C0110 (index in eax, edge in ecx): corner 0 or 1, NULL for another index.
    Vector3* GetVertex(int nIndex) const;

    BYTE    byKind;         // +00 0 / 4: free kinds
    Vector3* apVertex[2];   // +04 the two corners (the vertex array of the mesh)
    DWORD   adw0C[3];       // +0C the two cells (sub_9C0130), +14
    BYTE    by18;           // +18
    DWORD   adw1C[6];       // +1C
    BYTE    by34;           // +34
    BYTE    ab35[0x03];     // +35
    BYTE    byUsed;         // +38
    BYTE    ab39[0x03];     // +39

    // sub_9B6730 (__thiscall): the kind is 0 or 4 and the record is not used.
    BOOL IsFree() const;
    // sub_9B31E0 (__cdecl; sub_9B5380): the index of the record in the vector (by address);
    // -1 when it is not in it. ax (the binary leaves the full index in eax).
    static short IndexOf(const std::vector<SNavBuildRecord3C>* pVec,
                         const SNavBuildRecord3C* pRecord);
};

C_ASSERT(sizeof(SNavBuildRecord3C) == 0x3C);

// A 140-byte record of the builder (vector of 0x8C-byte elements). Its +20 / +8B and size
// match CRTNavCellTri (the builder checks in NavBuild_* below take the cells as
// std::vector<CRTNavCellTri>); merged with that class when the builder (chunk 106) is ported.
struct SNavBuildRecord8C
{
    BYTE    ab00[0x20];     // +00
    WORD    wLink;          // +20
    BYTE    ab22[0x69];     // +22
    BYTE    byUsed;         // +8B

    // sub_9B6750 (record in eax): +20 and +8B are both 0.
    BOOL IsFree() const;
};

C_ASSERT(sizeof(SNavBuildRecord8C) == 0x8C);

// sub_9B6310 (a0 in ecx, b2 in ebx, a2 in edi, a1 in esi, b0 / b1 pushed): meant as "the two
// triangles have the same corners". See BUG(GS-1970).
BOOL NavBuild_SameCorners(DWORD dwA0, DWORD dwA1, DWORD dwA2, DWORD dwB0, DWORD dwB1,
                          DWORD dwB2);

// sub_9B6350 (pB1 in eax, pA1 in edx, pB0 in ecx, pA0 in esi): the segments A and B cross in
// the X-Z plane (Line2D_Intersect 2). FALSE for a segment of length 0, for a shared end point
// (A0 / B0, A0 / B1, B0 / A1, B1 / A1); collinear segments count as crossing when B0 lies in
// the x (else z) range of A. See BUG(GS-2451).
BOOL NavBuild_SegmentsCross(const Vector3* pA0, const Vector3* pA1, const Vector3* pB0,
                            const Vector3* pB1);
// sub_9B65B0 (__cdecl): the edge nIndex of pEdges crosses no edge of pOther and no other edge
// of pEdges (pEdges->at(nIndex): an index out of range throws out_of_range).
BOOL NavBuild_IsEdgeClear(const std::vector<SNavBuildRecord3C>* pEdges,
                          const std::vector<SNavBuildRecord3C>* pOther, size_t nIndex);
// sub_9B6840 (__cdecl, pPos in edx): both corners of pEdge moved to *pPos for the test (and
// restored): every edge of pEdgeIDs (indexes into pEdges) other than pEdge stays clear
// (NavBuild_IsEdgeClear).
BOOL NavBuild_CanCollapseEdge(std::vector<SNavBuildRecord3C>* pEdges,
                              std::vector<SNavBuildRecord3C>* pOther,
                              const std::vector<DWORD>* pEdgeIDs, SNavBuildRecord3C* pEdge,
                              const Vector3* pPos);
// sub_9B6990 (__cdecl): with the corners of pEdge moved to *pPos, no cell of pCellIDs that
// does not border pEdge turns over (the dot product of its old and new X-Z normals is not
// below 0). Asserts that every cell ID is inside pCells (line 1983).
BOOL NavBuild_CollapseKeepsOrientation(const std::vector<CRTNavCellTri>* pCells,
                                       const std::vector<DWORD>* pCellIDs,
                                       const SNavBuildRecord3C* pEdge, const Vector3* pPos);
// sub_9B6C80 (__cdecl): with the corner pOld moved to *pNew, every cell of pCellIDs that does
// not border pEdge keeps its minimum angles (NavTriangle::HasMinAngles). Asserts as above
// (line 2030).
BOOL NavBuild_MoveKeepsMinAngles(const std::vector<CRTNavCellTri>* pCells,
                                 const std::vector<DWORD>* pCellIDs,
                                 const SNavBuildRecord3C* pEdge, const Vector3* pOld,
                                 const Vector3* pNew);

// ---------------------------------------------------------------------------------------------
// CRTNavMeshObj (vftable 0xB43EBC, 6 slots; constructor 0x9B2E10 chunk 106, destructor
// 0x9B2F20 chunk 106): the navigation mesh of an object (a building, a dungeon block), loaded
// by the map loader's object mesh cache. Declared with the members read so far.

class CRTNavMeshObj : public CRTNavMesh
{
public:
    // CRTNavMeshObj::ctor (0x9B2E10, chunk 106) / dtor (0x9B2F20; slot 0 0x9B2F00).
    CRTNavMeshObj();
    virtual ~CRTNavMeshObj();                                                   // 0
    // CRTNavMeshObj::vf01 (0x9B4A90, chunk 123).
    virtual BOOL FindHeight(Vector3* pPos);                                     // 1
    // CRTNavMeshObj::vf02 (0x9B5A80, chunk 123).
    virtual DWORD ResolveMove(int nArg1, int nArg2, NavPlace* pCur, NavPlace* pNew,
                              SNavMoveContext* pCtx);                           // 2
    // nullsub_4 (0x9BF500, retn 4).
    virtual void ResolveCell(NavPlace* pPlace) {}                               // 3
    // ReturnConst_1_3 (0x5ECFD0, shared body): 1.
    virtual int Activate() { return 1; }                                        // 4

    // sub_9B5D10 (mesh in eax, retn 0xC): the cell whose triangle the segment pFrom -> pTo
    // crosses nearest to pFrom (*pOut the crossing); NULL when none (the start distance is
    // 1e38).
    CRTNavCellTri* FindNearestHit(Vector3* pOut, const Vector3* pFrom, const Vector3* pTo);

public:
    // +14 .. +43: a vector and an array of two vectors (the constructor's eh vector iterator,
    // 0x10 each); their element types come with chunk 106.
    BYTE                        m_ab14[0x30];       // +14
    std::vector<CRTNavCellTri>  m_vecCell;          // +44
    // +54 .. +9B: three vectors (+64 / +74 / +84), BYTE +94, DWORD +98 (chunk 106).
    BYTE                        m_ab54[0x48];       // +54
};

C_ASSERT(FIELD_OFFSET(CRTNavMeshObj, m_vecCell) == 0x44);
