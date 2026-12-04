#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include "CNGFontCharManager.h"     // SNGFontCharTex (the glyph's atlas slot, shared with SNGFontChar)

// SGFontChar (the element of CMemPool<"GFONT1", SGFontChar, 100, 1>): one rasterised glyph of the older
// font path, handed out (reference counted) by the CGFontCharManager at 0x00EEDD28 and laid out by
// CGFontTexture. Its layout is the one of SNGFontChar (same atlas-slot sub-object at +0x0C, same uv rect,
// same origin); only the fields the ported callers read are named. The struct and its manager are not
// ported yet: CGFontTexture reaches the glyph draws through typed externs.
struct SGFontChar
{
    short          nWidth;     // +0x00 advance width in pixels
    WORD           wPad02;     // +0x02
    DWORD          dwState;    // +0x04
    WORD           wChar;      // +0x08 the character (10 breaks a line)
    WORD           wPad0A;     // +0x0A
    SNGFontCharTex tex;        // +0x0C atlas slot (GetSlotHeight 0xBBDCB0 = the glyph height)
    float          uMin;       // +0x28 uv rect in the atlas page
    float          vMin;       // +0x2C
    float          uMax;       // +0x30
    float          vMax;       // +0x34
    short          nOriginX;   // +0x38 gmptGlyphOrigin.x: added before the glyph
    WORD           wPad3A;     // +0x3A
};
C_ASSERT(offsetof(SGFontChar, wChar)    == 0x08);
C_ASSERT(offsetof(SGFontChar, tex)      == 0x0C);
C_ASSERT(offsetof(SGFontChar, uMin)     == 0x28);
C_ASSERT(offsetof(SGFontChar, nOriginX) == 0x38);
