#pragma once

// SDecalVertex: one vertex of a decal (SDecalObj2::aVertex; no RTTI, the name is ours). 24 bytes,
// packed like SWorld; the position is the part SWorld::SetCurrentRegion (0xA178B0) moves by the region
// shift, the rest is F6's.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#pragma pack(push, 1)

struct SDecalVertex
{
    D3DXVECTOR3 vPosition;  // +0x00
    BYTE        ab0C[12];   // +0x0C (F6)
};

#pragma pack(pop)

C_ASSERT(sizeof(SDecalVertex) == 24);
