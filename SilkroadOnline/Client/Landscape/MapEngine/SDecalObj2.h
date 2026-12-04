#pragma once

// SDecalObj2: one decal (a projected shadow / mark on the terrain) of SWorld. No RTTI of its own; the
// name is the CMemPool's template argument (CMemPool<"MAP005", SDecalObj2, 500, 1> at SWorld+0x25C7);
// the decals in use are on SWorld::m_listDecals. sizeof 7768: the pool's object size. Packed like
// SWorld (Map.cpp builds under #pragma pack(1)); the destructor is trivial (the pool only checks and
// poisons the object).
//
// Known from the F2 .. F4 functions: SWorld::SetCurrentRegion (0xA178B0) moves the vertices by the
// region shift, SWorld::UpdateWorld (0xA2CF60) counts nTimeLeft down, SWorld::ResetWorldCaches
// (0xA26A30) gives the texture name to the texture cache's release and the decal back to the pool,
// SWorld::RenderTerrainPasses (0xA1FDB0) draws it (fading in over nFadeIn, out over the last 1020 ms).
// The producers are F6's.

#include <windows.h>
#include <d3d9.h>
#include "BSLib/PoolStl.h"   // LString
#include "SDecalVertex.h"

#pragma pack(push, 1)

struct SDecalObj2
{
    enum
    {
        kMaxVertices    = 256,
        kMaxIndices     = 768,
        kFadeOutTime    = 1020,     // ms: the alpha falls with nTimeLeft below it
    };

    const LString*      pstrTexture;            // +0x0000 the texture name (SWorld::m_pfnReleaseTexture)
    IDirect3DTexture9*  pTexture;               // +0x0004 the texture of the name
    DWORD               nFadeIn;                // +0x0008 ms: the alpha rises over the first nFadeIn of nLifeTime (0: none)
    int                 nTimeLeft;              // +0x000C ms; SWorld::UpdateWorld counts it down and frees the decal at 0
    int                 nLifeTime;              // +0x0010 ms: nTimeLeft at the start
    BYTE                ab0014[0x18];           // +0x0014 (F6)
    D3DCOLOR            dwColor;                // +0x002C the texture factor (its alpha the full alpha)
    BYTE                ab0030[0x1C];           // +0x0030 (F6)
    BOOL                bLit;                   // +0x004C the colour is the environment's ambient light (alpha kept)
    SDecalVertex        aVertex[kMaxVertices];  // +0x0050
    WORD                awIndex[kMaxIndices];   // +0x1850 triangle list
    UINT                nTriangleCount;         // +0x1E50 (0: not drawn)
    UINT                nVertexCount;           // +0x1E54
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SDecalObj2, pTexture)       == 0x0004);
C_ASSERT(FIELD_OFFSET(SDecalObj2, nFadeIn)        == 0x0008);
C_ASSERT(FIELD_OFFSET(SDecalObj2, nTimeLeft)      == 0x000C);
C_ASSERT(FIELD_OFFSET(SDecalObj2, nLifeTime)      == 0x0010);
C_ASSERT(FIELD_OFFSET(SDecalObj2, ab0014)         == 0x0014);
C_ASSERT(FIELD_OFFSET(SDecalObj2, dwColor)        == 0x002C);
C_ASSERT(FIELD_OFFSET(SDecalObj2, ab0030)         == 0x0030);
C_ASSERT(FIELD_OFFSET(SDecalObj2, bLit)           == 0x004C);
C_ASSERT(FIELD_OFFSET(SDecalObj2, aVertex)        == 0x0050);
C_ASSERT(FIELD_OFFSET(SDecalObj2, awIndex)        == 0x1850);
C_ASSERT(FIELD_OFFSET(SDecalObj2, nTriangleCount) == 0x1E50);
C_ASSERT(FIELD_OFFSET(SDecalObj2, nVertexCount)   == 0x1E54);
C_ASSERT(sizeof(SDecalObj2) == 7768);
