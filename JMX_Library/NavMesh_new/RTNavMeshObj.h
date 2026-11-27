#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>

#include "EngineCommon/EngineMath.h"
#include "NavMesh_new/RTNavCellTri.h"
#include "NavMesh_new/RTNavEdgeGlobal.h"        // NavEdgeLine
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
    // the corners, the cells, +14, the normal flag of the line and byUsed; byKind, by18 and the
    // line are left as they are.
    SNavBuildRecord3C();

    // sub_9C0110 (index in eax, edge in ecx): corner 0 or 1, NULL for another index.
    Vector3* GetVertex(int nIndex) const;
    // sub_9C0130 (index in eax, edge in ecx): cell 0 or 1, NULL for another index.
    CRTNavCellTri* GetCell(int nIndex) const;                               // 0x9C0130
    // sub_9C0150 (edge in ecx): the number of cells set (0, 1 or 2).
    int GetCellCount() const;                                               // 0x9C0150
    // sub_9C00C0 (edge in eax): the X-Z line of the two corners, cached on first use (by18;
    // the normal flag is cleared then); eax: the line.
    Line2D* GetLine();                                                      // 0x9C00C0

    BYTE    byKind;         // +00 0 / 4: free kinds; bits 0x01 / 0x10 / 0x20 / 0x80 are flags
                            //     (CRTNavMeshObj::FindEdgeCross)
    Vector3* apVertex[2];   // +04 the two corners (the vertex array of the mesh)
    CRTNavCellTri* apCell[2]; // +0C the two cells (GetCell)
    DWORD   dw14;           // +14
    BYTE    by18;           // +18 the line is valid
    NavEdgeLine m_Line;     // +1C GetLine (the normal flag +34)
    BYTE    byUsed;         // +38 bits 6 / 7: an event kind, bits 0 .. 5 its index
    BYTE    ab39[0x03];     // +39

    // sub_9B6730 (__thiscall): the kind is 0 or 4 and the record is not used.
    BOOL IsFree() const;
    // sub_9C0070 (record in eax; v0 in edx, dw14 in ecx; v1, cells and kind pushed; the builder
    // sub_9B36A0): the corners, cells, +14 and kind; the line flag by18 and byUsed cleared.
    void Set(Vector3* pVertex0, DWORD dw14Value, Vector3* pVertex1, CRTNavCellTri* pCell0,
             CRTNavCellTri* pCell1, BYTE byKindValue);                      // 0x9C0070
    // sub_9C00A0 (record in eax, v1 in edx, v0 in ecx; the builder sub_9B6DE0): the corners;
    // the line flag by18 cleared.
    void SetVertices(Vector3* pVertex0, Vector3* pVertex1);                 // 0x9C00A0
    // sub_9C00B0 (record in eax, cell 1 in edx, cell 0 in ecx; sub_9B6DE0): the cells.
    void SetCells(CRTNavCellTri* pCell0, CRTNavCellTri* pCell1);            // 0x9C00B0
    // sub_9B31E0 (__cdecl; sub_9B5380): the index of the record in the vector (by address);
    // -1 when it is not in it. ax (the binary leaves the full index in eax).
    static short IndexOf(const std::vector<SNavBuildRecord3C>* pVec,
                         const SNavBuildRecord3C* pRecord);
};

C_ASSERT(FIELD_OFFSET(SNavBuildRecord3C, m_Line) == 0x1C);
C_ASSERT(FIELD_OFFSET(SNavBuildRecord3C, byUsed) == 0x38);
C_ASSERT(sizeof(SNavBuildRecord3C) == 0x3C);

// An entry of a grid cell of CRTNavMeshObj (6 bytes; the search steps through the cell's
// vector 6 bytes at a time): an edge of the mesh and a WORD (chunk 106).
#pragma pack(push, 2)
struct SNavObjGridEdge
{
    SNavBuildRecord3C*  pEdge;      // +00
    WORD                w04;        // +04
};
#pragma pack(pop)

C_ASSERT(sizeof(SNavObjGridEdge) == 6);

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
    // 20-byte element of the vector +14 (its members come with chunk 106).
    struct SRecord14
    {
        BYTE    ab00[0x14];
    };

    // CRTNavMeshObj::ctor (0x9B2E10, chunk 106) / dtor (0x9B2F20; slot 0 0x9B2F00).
    CRTNavMeshObj();
    virtual ~CRTNavMeshObj();                                                   // 0
    // sub_9B30B0 (mesh in edi, value pushed; CInstPool<CRTNavMeshObj>::Free and the object
    // mesh loader sub_9AC6D0): nothing for a nonzero value; else the linked mesh is cleared,
    // the vectors +14, the two edge vectors, the cells, the grid, +74 and +84 are emptied (their
    // storage stays), +94 0 and the mesh type 2 again.
    void ResetForPool(int nValue);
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
    // sub_9B4D30 (pFrom in eax; this, cell, pTo, flags, mode pushed; retn 0x14): the edge of
    // the grid cells between pFrom and pTo (100-unit cells from the grid origin, CLAMPed to the
    // grid) that the segment crosses nearest to pTo (edges with flag 0x10 are skipped). Without
    // one pCell. With one: an event of the edge (+38 bits 6 / 7) or of its first cell (+8B) is
    // dispatched (DispatchEdgeEvent; a result with 0x10000001 goes into *pdwFlags and gives
    // NULL); flag 0x80 marks the crossing (0x80, 0x100 for mesh flag 8; g_vNavObjEdgeHit gets
    // the point and its height), flag 0x20 sets 8; flag 0x01 with nMode 1 moves pTo past the
    // nearer corner (its direction * 0.01; flags 1) and gives pCell; otherwise flags 4, pTo
    // becomes the crossing stepped towards the first cell's centre and that cell is returned.
    CRTNavCellTri* FindEdgeCross(const Vector3* pFrom, CRTNavCellTri* pCell, Vector3* pTo,
                                 DWORD* pdwFlags, int nMode);
    // sub_9B4CD0 (this in ecx, kind in bl, nA in edi, nB in esi, index pushed; retn 4): the
    // event entry of the index (vector +84, checked): kind bit 0 with nA < nB, kind bit 1 with
    // nA > nB dispatch it (sub_98AC00); else 0. Provided by chunk 106 (C49 pending row).
    DWORD DispatchEdgeEvent(BYTE byIndex, BYTE byKind, int nA, int nB);    // 0x9B4CD0
    // sub_9BA0E0 (__cdecl mesh, vector, index; edge in ecx; the builder, chunk 106): FALSE when
    // an edge of m_avecEdge other than the one at (nVector, nIndex) has the same two corners as
    // pEdge, in either direction (each squared distance, stored as float, below 0.0001); else
    // TRUE. The elements are read through at() (out_of_range for a bad iterator).
    BOOL IsEdgeUnique(const SNavBuildRecord3C* pEdge, int nVector, int nIndex);

public:
    std::vector<SRecord14>      m_vec14;            // +14
    // +24: an array of two edge vectors (the constructor's eh vector iterator; IsEdgeUnique
    // walks both).
    std::vector<SNavBuildRecord3C> m_avecEdge[2];   // +24
    std::vector<CRTNavCellTri>  m_vecCell;          // +44
    float                       m_fGridOriginX;     // +54 the grid (100-unit cells)
    float                       m_fGridOriginZ;     // +58
    int                         m_nGridWidth;       // +5C
    int                         m_nGridHeight;      // +60
    std::vector<std::vector<SNavObjGridEdge> > m_vecGrid; // +64 width * height cells
    // +74: names (the destructor destroys strings); +84: the event entries of
    // DispatchEdgeEvent (4 bytes each, handed to sub_98AC00; chunk 106 types them).
    std::vector<std::string>    m_vec74;            // +74
    std::vector<DWORD>          m_vecEvent;         // +84
    BYTE                        m_by94;             // +94
    BYTE                        m_ab95[0x03];       // +95
    DWORD                       m_dwFlags98;        // +98 bit 3: FindEdgeCross flag 0x100
};

C_ASSERT(FIELD_OFFSET(CRTNavMeshObj, m_avecEdge) == 0x24);
C_ASSERT(FIELD_OFFSET(CRTNavMeshObj, m_vecCell) == 0x44);
C_ASSERT(FIELD_OFFSET(CRTNavMeshObj, m_vecGrid) == 0x64);
C_ASSERT(FIELD_OFFSET(CRTNavMeshObj, m_vec74) == 0x74);
C_ASSERT(FIELD_OFFSET(CRTNavMeshObj, m_vecEvent) == 0x84);
C_ASSERT(FIELD_OFFSET(CRTNavMeshObj, m_dwFlags98) == 0x98);
C_ASSERT(sizeof(CRTNavMeshObj) == 0x9C);

// 0xD67DDC: the crossing point of FindEdgeCross (x and z; y from the first cell's plane); also
// read by CRTNavMeshObj::vf02 (chunk 123).
extern Vector3 g_vNavObjEdgeHit;
