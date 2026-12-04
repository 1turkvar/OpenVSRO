#pragma once

// SBlockDetailEntry: one element of a terrain block's 93-byte entry vector (SBlockCache::vecDetail;
// no RTTI, the name is ours). Packed like SWorld. Only the position is known from the F2 functions:
// the region shift of SWorld::SetCurrentRegion moves it (0xA14070); the producers are F4 / F5.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#pragma pack(push, 1)

struct SBlockDetailEntry
{
    BYTE        ab00[0x30];     // +0x00
    D3DXVECTOR3 vPosition;      // +0x30
    BYTE        ab3C[0x21];     // +0x3C
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, vPosition) == 0x30);
C_ASSERT(sizeof(SBlockDetailEntry) == 93);
