#pragma once

// SBlockDetailEntry: one element of a terrain block's 93-byte entry vector (SBlockCache::vecDetail;
// no RTTI, the name is ours). Packed like SWorld. The region shift of SWorld::SetCurrentRegion moves
// its position (0xA14070); SWorld::UpdateWorld (0xA2CF60) fades the entries of the nine nearest blocks
// by their distance from the eye. The producers are F4 / F5.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#include "SMapObjectFade.h"

#pragma pack(push, 1)

struct SBlockDetailEntry
{
    BYTE            ab00[0x30];     // +0x00
    D3DXVECTOR3     vPosition;      // +0x30
    BYTE            ab3C[4];        // +0x3C
    DWORD           dwAlpha;        // +0x40 fade.fAlpha as a byte (SWorld::UpdateWorld, while the fade runs)
    SMapObjectFade  fade;           // +0x44 within 480 of the eye (SWorld::UpdateWorld)
    BYTE            ab51[0xC];      // +0x51
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, vPosition) == 0x30);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, ab3C)      == 0x3C);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, dwAlpha)   == 0x40);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, fade)      == 0x44);
C_ASSERT(FIELD_OFFSET(SBlockDetailEntry, ab51)      == 0x51);
C_ASSERT(sizeof(SBlockDetailEntry) == 93);
