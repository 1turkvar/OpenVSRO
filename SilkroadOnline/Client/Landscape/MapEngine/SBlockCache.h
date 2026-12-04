#pragma once

// SBlockCache: one terrain block (320x320 units, one cell of a region): its height-file data, its
// terrain layers, bounds and place, the links to its region and cell. No vftable, no RTTI of its own;
// the name is the CInstPool's template argument (CInstPool<"MAP001", SBlockCache, 500, 1> at
// SWorld+0x245F, cached by SWorld::m_blockCache "m_BlockCache"). sizeof 3300: the pool's object size
// (the item adds the 12-byte header, rounded up to 8: 3312). Packed like SWorld (Map.cpp builds under
// #pragma pack(1)).
//
// Made by SWorld::CreateBlockCache (0xA35C50), released by SWorld::ReleaseBlockCache (0xA35390).
// Constructor 0xA344C0, ResetForPool 0xA033D0. The terrain methods are F4; the per-cell object
// preparation is an F2 follow-up (declared here, unported).

#include <windows.h>
#include <d3d9.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#include "BSLib/PoolStl.h"   // LVector
#include "SBlockMapData.h"
#include "SBlockDetailEntry.h"
#include "STerrainHeightPlane.h"

class IVBStatic;

struct SLOD;
struct SRegionCache;
struct SRegionCell;

#pragma pack(push, 1)

struct SBlockCache
{
    enum
    {
        kLayerCount     = 4,
        kBlockSize      = 320,      // units per block side
    };

    // 0xA344C0 (index ResetBoundsState): no layers, the bounds empty (min +1e38, max -1e38).
    SBlockCache();
    // 0xA033D0 (index ResetBlockLayerTextures; CInstPool: 1 when the block is handed out, 0 when it
    // goes back): handed out, the layers, the vertex buffer and the layer state are cleared; given
    // back, every layer goes back to SWorld's SLOD pool (its index buffer to the resource manager).
    void ResetForPool(int bAcquire);

    // 0xA232A0 (F4, unported): layer nLayer's textures and buffers released.
    void ReleaseTerrainLayer(int nLayer);
    // 0x9FB500 (F4, unported): the height planes of the block from its vertices.
    void FitTerrainHeightPlanes();
    // 0xA27880 (F4, unported): terrain layer nLayer built.
    void BuildTerrainLayer(int nLayer);
    // 0x9FB280 (F4, unported): the alpha texture of the block (sets bAlphaBuilt).
    void BuildAlphaTexture();
    // 0xA34200 / 0xA34140 / 0xA342B0: once per cell load (SRegionCell::PREPARED_*), the resources of
    // the cell's dungeons / objects / near objects (an object whose model loads here gets the record
    // state 0xFFFF and starts its animation; a placed one is bound to its control first), then their
    // world bounds.
    void PrepareDungeons();
    void PrepareObjects();
    void PrepareNearObjects();
    // 0xA33670 (771 bytes; index UpdateObjectBoundsByMask): the world places and bounds of the cell's
    // dungeons / objects / near objects (byMask 2 / 4 / 8); their dungeon blocks and models are moved
    // there.
    void UpdateObjectBounds(BYTE byMask);

    // The world box as the six floats IFrustum::IntersectsAxisAlignedBox takes (vWorldMin, vWorldMax).
    const float* GetWorldAabb() const { return &vWorldMin.x; }

    SBlockMapData           mapData;            // +0x000 read raw from the region's height file
    SLOD*                   apLayer[kLayerCount]; // +0xA0F the terrain layers (SWorld::m_lodObjectPool)
    IVBStatic*              pVertexBuffer;      // +0xA1F a static vertex buffer of the resource manager (24-byte vertices, 17x17)
    BYTE                    byLayer;            // +0xA23 the current layer (index in apLayer; SWorld::CollectVisibleWorldBlocks by distance)
    BYTE                    byPrevLayer;        // +0xA24 the layer of the last visibility pass
    BYTE                    abEdgeLayer[4];     // +0xA25 per side (x-1, z+1, x+1, z-1) the layer the edge vertices were stitched for (ResetForPool 0)
    BYTE                    abA29[0x125];       // +0xA29 (F4)
    D3DXVECTOR3             vLocalMin;          // +0xB4E (0, fHeightMin, 0)
    D3DXVECTOR3             vLocalMax;          // +0xB5A (320, max(fHeightMax, water), 320)
    D3DXVECTOR3             vWorldMin;          // +0xB66 vPosition + vLocalMin
    D3DXVECTOR3             vWorldMax;          // +0xB72 vPosition + vLocalMax
    DWORD                   dwKey;              // +0xB7E the cache key: block x << 8 | block z << 20
    DWORD                   dwCellKey;          // +0xB82 the same layout for the cell in the region (x % 6, z % 6)
    D3DXVECTOR3             vPosition;          // +0xB86 the corner, relative to the current region
    STerrainHeightPlane     heightPlane;        // +0xB92 FitTerrainHeightPlanes (F4)
    BYTE                    bHorizonTested;     // +0xBA2 SWorld::CollectVisibleWorldBlocks: the horizon quads were drawn
    BYTE                    byBA3;              // +0xBA3
    BYTE                    bAlphaBuilt;        // +0xBA4 BuildAlphaTexture ran
    WORD                    wRegionId;          // +0xBA5 the region (a reference in SWorld::m_regionCache)
    SRegionCache*           pRegion;            // +0xBA7
    LVector<SBlockDetailEntry>::Type vecDetail; // +0xBAB (F4 / F5)
    SRegionCell*            pCell;              // +0xBBB pRegion's cell of the block
    IDirect3DTexture9*      pAlphaTexture;      // +0xBBF BuildAlphaTexture
    BYTE                    abBC3[0x121];       // +0xBC3 (F4)
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SBlockCache, apLayer)       == 0xA0F);
C_ASSERT(FIELD_OFFSET(SBlockCache, pVertexBuffer) == 0xA1F);
C_ASSERT(FIELD_OFFSET(SBlockCache, byLayer)       == 0xA23);
C_ASSERT(FIELD_OFFSET(SBlockCache, byPrevLayer)   == 0xA24);
C_ASSERT(FIELD_OFFSET(SBlockCache, abEdgeLayer)   == 0xA25);
C_ASSERT(FIELD_OFFSET(SBlockCache, abA29)         == 0xA29);
C_ASSERT(FIELD_OFFSET(SBlockCache, vLocalMin)     == 0xB4E);
C_ASSERT(FIELD_OFFSET(SBlockCache, vLocalMax)     == 0xB5A);
C_ASSERT(FIELD_OFFSET(SBlockCache, vWorldMin)     == 0xB66);
C_ASSERT(FIELD_OFFSET(SBlockCache, vWorldMax)     == 0xB72);
C_ASSERT(FIELD_OFFSET(SBlockCache, dwKey)         == 0xB7E);
C_ASSERT(FIELD_OFFSET(SBlockCache, dwCellKey)     == 0xB82);
C_ASSERT(FIELD_OFFSET(SBlockCache, vPosition)     == 0xB86);
C_ASSERT(FIELD_OFFSET(SBlockCache, heightPlane)   == 0xB92);
C_ASSERT(FIELD_OFFSET(SBlockCache, bHorizonTested) == 0xBA2);
C_ASSERT(FIELD_OFFSET(SBlockCache, bAlphaBuilt)   == 0xBA4);
C_ASSERT(FIELD_OFFSET(SBlockCache, wRegionId)     == 0xBA5);
C_ASSERT(FIELD_OFFSET(SBlockCache, pRegion)       == 0xBA7);
C_ASSERT(FIELD_OFFSET(SBlockCache, vecDetail)     == 0xBAB);
C_ASSERT(FIELD_OFFSET(SBlockCache, pCell)         == 0xBBB);
C_ASSERT(FIELD_OFFSET(SBlockCache, pAlphaTexture) == 0xBBF);
C_ASSERT(FIELD_OFFSET(SBlockCache, abBC3)         == 0xBC3);
C_ASSERT(sizeof(SBlockCache) == 3300);
