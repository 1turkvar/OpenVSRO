#pragma once

// STerrainHeightPlane: the height plane fitted to a terrain block (SBlockCache +0xB92; no RTTI, the
// name is ours). 16 bytes, packed like SWorld: written by SBlockCache::FitTerrainHeightPlanes (0x9FB500,
// F4); SWorld::CollectVisibleWorldBlocks (0xA2B370) builds the block's horizon quads from it: the top
// corner (min x, min z) at fHeightBase + fHeightTop, falling fSlopeX * 320 along x and fSlopeZ * 320
// along z. The field names follow those uses (refine with F4).

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#pragma pack(push, 1)

struct STerrainHeightPlane
{
    // 0x9FAD30 (222 bytes, F4, unported; index BuildSlopedTerrainQuad): the four corners (x, height, z)
    // of the plane over the box (fMinX, fMinZ) .. (fMaxX, fMaxZ) (nMode 1 subtracts the slope, 2 adds
    // it).
    void BuildSlopedTerrainQuad(D3DXVECTOR3* pavCorner, float fMinX, float fMinZ, float fMaxX, float fMaxZ,
                                int nMode);

    float   fSlopeX;        // +0x00
    float   fSlopeZ;        // +0x04
    float   fHeightTop;     // +0x08
    float   fHeightBase;    // +0x0C
};

#pragma pack(pop)

C_ASSERT(sizeof(STerrainHeightPlane) == 16);
