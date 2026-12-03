#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SFontTextureView: the extent of an embedded CGFontTexture (unported; the 0x68-byte label textures
// of CIGIDObject / CICharactor), read by the inlined getter 0x8B2F20 (+0x4C). Typed view; replace
// with the real CGFontTexture once it is ported.
struct SFontTextureView
{
    BYTE  reserved_00[0x4C];
    short nWidth;             // +0x4C pixels
    short nHeight;            // +0x4E pixels
};
C_ASSERT(offsetof(SFontTextureView, nWidth)  == 0x4C);
C_ASSERT(offsetof(SFontTextureView, nHeight) == 0x4E);
