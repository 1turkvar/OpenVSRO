#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SFontTextureView: the colour and extent of an embedded CGFontTexture (unported; the 0x68-byte label
// textures of CIGIDObject / CICharactor), the extent read by the inlined getter 0x8B2F20 (+0x4C).
// Typed view; replace with the real CGFontTexture once it is ported.
struct SFontTextureView
{
    BYTE  reserved_00[0x10];
    DWORD dwColor;            // +0x10 the text colour (CGFontTexture::SetAllColorSlots 0x8B2B70 sets it)
    BYTE  reserved_14[0x4C - 0x14];
    short nWidth;             // +0x4C pixels
    short nHeight;            // +0x4E pixels
};
C_ASSERT(offsetof(SFontTextureView, dwColor) == 0x10);
C_ASSERT(offsetof(SFontTextureView, nWidth)  == 0x4C);
C_ASSERT(offsetof(SFontTextureView, nHeight) == 0x4E);
