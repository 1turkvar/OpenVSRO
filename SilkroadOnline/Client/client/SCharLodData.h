#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SCharLodData: the record CICharactor holds at +0x728 (unported, type not yet named), viewed only for
// the two fields CIObject::Render's LOD pick reads. No sizeof claim (used only through a pointer).
struct SCharLodData
{
    BYTE  reserved_00[0x08];   // +0x00 .. +0x07
    float fHeight;             // +0x08  model height; CICharactor::GetScaledHeight multiplies it by the scale
    BYTE  reserved_0C[0x2D];   // +0x0C .. +0x38
    BYTE  byFlags;             // +0x39  bit 2 (0x04): always full detail (LOD 0)
};
C_ASSERT(offsetof(SCharLodData, fHeight) == 0x08);
C_ASSERT(offsetof(SCharLodData, byFlags) == 0x39);
