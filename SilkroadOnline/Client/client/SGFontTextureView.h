#pragma once

#include <windows.h>   // DWORD, BYTE
#include <stddef.h>    // offsetof

// SGFontTextureView: read view of the embedded CGFontTexture (0x68 bytes, unported) that CTextBoard
// keeps at +0x0C. CGFontTexture's own constructor / destructor / setters are reached through typed
// externs (CGFontTexture_Construct, _SetAllColorSlots 0x8B2B70, _SetColorSlot 0x8B2BA0, _DrawText
// 0x8B48B0, ...); this view only names the fields the ported windows read. It is never constructed:
// CTextBoard::FontTextureView() casts its raw storage.
struct SGFontTextureView
{
    BYTE  _opaque00[0x10];   // +0x00 vptr, font handle, option (+0x0C, CTextBoard::SetFontOption)
    DWORD dwColorDefault;    // +0x10 colour of the default slot (SetColorSlot 0 / 4)
    DWORD adwColorSlot[4];   // +0x14 colour slots 0..3 (SetAllColorSlots writes +0x10..+0x20)
    BYTE  _opaque24[0x1C];   // +0x24 layout (max width +0x2C, line spacing +0x30, scale +0x3C)
    BYTE  _glyphList[8];     // +0x40 LList<CGFontChar*> of the laid-out glyphs (proxy, head) ...
    DWORD nGlyphCount;       // +0x48 ... and its size: non-zero when there is text to draw
    short nTextWidth;        // +0x4C laid-out text width in pixels
    short nTextHeight;       // +0x4E laid-out text height in pixels
    BYTE  _opaque50[0x18];   // +0x50 flags (+0x60), underline (+0x64)
};

C_ASSERT(sizeof(SGFontTextureView) == 0x68);
C_ASSERT(offsetof(SGFontTextureView, dwColorDefault) == 0x10);
C_ASSERT(offsetof(SGFontTextureView, nGlyphCount)    == 0x48);
C_ASSERT(offsetof(SGFontTextureView, nTextWidth)     == 0x4C);
C_ASSERT(offsetof(SGFontTextureView, nTextHeight)    == 0x4E);
