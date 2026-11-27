#pragma once

#include <winsock2.h>
#include <windows.h>

#include <vector>

#include "EngineCommon/EngineMath.h"
#include "NavMesh_new/RTNavEdge.h"              // CRTNavCell, CRTNavCellQuad
#include "NavMesh_new/RTNavEdgeGlobal.h"        // CRTNavEdgeInternal, CRTNavEdgeGlobal
#include "NavMesh_new/RTNavMesh.h"

struct NavPlace;            // NavMesh_new/RegionID.h
struct SNavMoveContext;     // NavMesh_new/RegionManagerBody.h
struct _SDunBlock;          // NavMesh_new/RTNavMeshDungeon.h
class CRTNavMeshTerrain;

// RTNavMeshTerrain.h: the navigation mesh of a field region (CRTNavMeshTerrain, vftable
// 0xB4368C of 6 slots; JMX_Library\NavMesh_new\RTNavMeshTerrain.cpp). A region is 1920 x 1920
// units: 96 x 96 tiles of 20 units (each the index of its cell), a 97 x 97 height map and 6 x 6
// blocks of 320 units with an optional water / floor height. The objects placed in the region
// (map loader instances, sub_9AA330) carry their own object meshes. The constructor 0x99EE40
// (chunk 106) and the destructor 0x99F080 (chunk 92) give the layout below; the loader
// sub_99F370 (chunk 123) fills it.

// ---------------------------------------------------------------------------------------------
// An object placed in a region (the map loader's instance, "pNMI" of the loader's assert; name
// ours). Only the members read so far are typed; the loader sub_99F370 / sub_9AA330 (chunk 123)
// gives the rest.
#pragma pack(push, 2)
struct SNavObjInstance
{
    DWORD               m_dw00;         // +00
    WORD                m_w04;          // +04
    Vector3             m_vPos;         // +06 the position in the region (sub_9A15C0)
    BYTE                m_ab12[0x06];   // +12
    WORD                m_wIDLow;       // +18 the instance ID: low WORD (FindObject)
    BYTE                m_ab1A[0x04];   // +1A
    WORD                m_wIDHigh;      // +1E the instance ID: high WORD
    // The placement of the instance: rows 0 .. 2 rotate the normals of its triangle cells
    // (CRTNavCellTri::GetWorldNormal).
    Matrix44            m_matWorld;     // +20
    // The inverse of m_matWorld (CRTNavMeshTerrain::FindNearestObjectHit).
    Matrix44            m_matInvWorld;  // +60
    // +A0 .. +AF: a vector of 6-byte links (the loader, chunk 123).
    BYTE                m_abA0[0x10];   // +A0
    CRTNavMeshTerrain*  m_pTerrain;     // +B0 the region mesh holding the instance
    CRTNavMesh*         m_pMesh;        // +B4 the object mesh (a dungeon mesh: m_nType 3)
    _SDunBlock*         m_pBlock;       // +B8 the dungeon block of a dungeon mesh
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SNavObjInstance, m_vPos) == 0x06);
C_ASSERT(FIELD_OFFSET(SNavObjInstance, m_wIDLow) == 0x18);
C_ASSERT(FIELD_OFFSET(SNavObjInstance, m_wIDHigh) == 0x1E);
C_ASSERT(FIELD_OFFSET(SNavObjInstance, m_matWorld) == 0x20);
C_ASSERT(FIELD_OFFSET(SNavObjInstance, m_matInvWorld) == 0x60);
C_ASSERT(FIELD_OFFSET(SNavObjInstance, m_pTerrain) == 0xB0);
C_ASSERT(FIELD_OFFSET(SNavObjInstance, m_pMesh) == 0xB4);

// ---------------------------------------------------------------------------------------------
// CRTNavMeshTerrain

class CRTNavMeshTerrain : public CRTNavMesh
{
public:
    enum
    {
        TILE_COUNT      = 96,           // tiles per row (20 units each)
        HEIGHT_COUNT    = 97,           // height samples per row
        BLOCK_COUNT     = 6,            // blocks per row (320 units each)
    };

    // The normals of the tiles (0x38400 bytes, operator new; GetTerrainNormal): a flag per tile
    // (the two normals are computed), then the two triangle normals of every tile.
    struct STileNormals
    {
        BYTE    abDone[TILE_COUNT * TILE_COUNT];            // +00000 cleared on allocation
        Vector3 avNormal[TILE_COUNT * TILE_COUNT][2];       // +02400
    };

    // A tile (8 bytes): the index of its cell in m_vecCell and a value (GetTileValue).
    struct STile
    {
        WORD    wCell;          // +0
        WORD    w02;            // +2
        DWORD   dwValue;        // +4
    };

    // 0x99EE40 (__stdcall; chunk 106).
    CRTNavMeshTerrain();
    // CRTNavMeshTerrain::dtor (0x99F080, chunk 92); slot 0 is the scalar deleting destructor
    // 0x99EF00.
    virtual ~CRTNavMeshTerrain();                                               // 0
    // CRTNavMeshTerrain::vf01 (0x9A1150): the height of the triangle pair of the tile at x / z
    // into pPos->y (the diagonal flips per tile like a checkerboard); a block with flag bit 1
    // raises it to the block height. Always TRUE (no range check).
    virtual BOOL FindHeight(Vector3* pPos);                                     // 1
    // CRTNavMeshTerrain::vf02 (0x9A0710, chunk 123).
    virtual DWORD ResolveMove(int nArg1, int nArg2, NavPlace* pCur, NavPlace* pNew,
                              SNavMoveContext* pCtx);                           // 2
    // CRTNavMeshTerrain::vf03 (0x99FD90, chunk 123).
    virtual void ResolveCell(NavPlace* pPlace);                                 // 3
    // CRTNavMeshTerrain::vf04 (0x9A1BF0, chunk 106).
    virtual int Activate();                                                     // 4

    // sub_99F280 (terrain in eax, kind in ecx): LinkCells (slot 7) of every internal edge
    // (kind 1) or global edge (kind 0). eax: the address of the walked vector; this for
    // another kind.
    void* LinkEdges(int nKind);
    // sub_99F320 (terrain in eax; CRegionManagerBody::OnVisitMeshA): every cell drops its edges
    // that are not internal (CRTNavCellQuad::RemoveNonInternalEdges). eax: the address of the
    // cell vector (the caller passes it on; nobody reads it).
    void* RemoveNonInternalCellEdges();
    // sub_99F820 (terrain in eax, position in edi): the value of the tile at x / z (no range
    // check; the indexes are computed with the divisor -20 as in the binary).
    DWORD GetTileValue(const Vector3* pPos);
    // sub_99F860 (terrain in edi, place pushed; CRTNavCellQuad slot 4): the normal of the
    // terrain triangle of the tile at the place's x / z (computed once per tile from the height
    // map; the second triangle when the fraction of z is below the fraction of x); the up
    // vector (0, 1, 0) on a block whose flag bit 1 is set and whose height equals the place's y.
    Vector3* GetTerrainNormal(const NavPlace* pPlace);
    // sub_99FF00 (terrain in ebx, position in esi): the cell of the tile when x and z lie in
    // 0 .. 1920 (FindHeight sets pPos->y first; asserted "if(FindHeight(vPos) == FALSE)"); NULL
    // outside. The cell index is a checked index of m_vecCell.
    CRTNavCellQuad* FindCell(Vector3* pPos);
    // j_STL_vector_Xran_312_2 (0x9C0F90, mesh in eax, index in di; CRTNavEdgeGlobal::LinkCells):
    // the cell of the index (a checked index: out of range throws std::out_of_range).
    CRTNavCellQuad* GetCell(WORD wIndex);                                   // 0x9C0F90
    // sub_99FBB0 (terrain in eax, ID in edi): the object instance of the ID (high WORD +1E,
    // low WORD +18), NULL without one.
    SNavObjInstance* FindObject(DWORD dwID);
    // sub_9A1310 (terrain in eax, pTo in ebx, pFrom in edi): for every object instance, the
    // segment pFrom -> pTo (region coordinates) in the instance's space against the triangle
    // cells of its object mesh (a dungeon mesh: its block's object mesh); a hit nearer to
    // pFrom than *pfDist sets *pfDist, pOut->dw00 (the cell) and pOut->pos (back in region
    // coordinates). TRUE when a hit was taken.
    BOOL FindNearestObjectHit(const Vector3* pTo, const Vector3* pFrom, NavPlace* pOut,
                              float* pfDist);

public:
    std::vector<SNavObjInstance*>       m_vecObject;        // +14 the instances of the region
    std::vector<CRTNavEdgeInternal>     m_vecEdgeInternal;  // +24 (LinkEdges kind 1)
    std::vector<CRTNavEdgeGlobal>       m_vecEdgeGlobal;    // +34 (LinkEdges kind 0)
    DWORD                               m_dw44;             // +44
    std::vector<CRTNavCellQuad>         m_vecCell;          // +48
    STile                               m_aTile[TILE_COUNT * TILE_COUNT];   // +58
    DWORD                               m_dw12058;          // +12058
    float                               m_afHeight[HEIGHT_COUNT * HEIGHT_COUNT]; // +1205C
    // +1B320 .. +1B35F: not read by the ported code yet (the loader, chunk 123).
    BYTE                                m_ab1B320[0x40];    // +1B320
    BYTE                                m_abBlockFlag[BLOCK_COUNT * BLOCK_COUNT];  // +1B360
    float                               m_afBlockHeight[BLOCK_COUNT * BLOCK_COUNT]; // +1B384
    STileNormals*                       m_pTileNormals;     // +1B414 GetTerrainNormal; freed by the destructor
};

C_ASSERT(FIELD_OFFSET(CRTNavMeshTerrain, m_vecObject) == 0x14);
C_ASSERT(FIELD_OFFSET(CRTNavMeshTerrain, m_vecEdgeInternal) == 0x24);
C_ASSERT(FIELD_OFFSET(CRTNavMeshTerrain, m_vecEdgeGlobal) == 0x34);
C_ASSERT(FIELD_OFFSET(CRTNavMeshTerrain, m_vecCell) == 0x48);
C_ASSERT(FIELD_OFFSET(CRTNavMeshTerrain, m_aTile) == 0x58);
C_ASSERT(FIELD_OFFSET(CRTNavMeshTerrain, m_afHeight) == 0x1205C);
C_ASSERT(FIELD_OFFSET(CRTNavMeshTerrain, m_abBlockFlag) == 0x1B360);
C_ASSERT(FIELD_OFFSET(CRTNavMeshTerrain, m_afBlockHeight) == 0x1B384);
C_ASSERT(FIELD_OFFSET(CRTNavMeshTerrain, m_pTileNormals) == 0x1B414);
C_ASSERT(sizeof(CRTNavMeshTerrain) == 0x1B418);
