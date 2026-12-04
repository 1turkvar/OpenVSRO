#pragma once

#include <windows.h>

// CGFontTexture (RTTI .?AVCGFontTexture@@, sizeof 0x68 -- CGame::InitializeGame allocates 0x68 bytes;
// the character labels embed it as a 0x68-byte member). NOT PORTED YET: declarations only, for the
// one owner that creates and deletes it through its own pointer (CGame+0x494). The constructor
// (0x8B4F30) installs the vftable, builds its glyph list (+0x40) and resets the style with the
// default font; vtable slot 0 is the scalar deleting destructor.
class CGFontTexture
{
public:
    // 0x8B4F30
    CGFontTexture();
    // vtable slot 0 (scalar deleting destructor)
    virtual ~CGFontTexture();

private:
    BYTE m_abState[0x64];   // +0x04 .. +0x67 not recovered yet

    CGFontTexture(const CGFontTexture&);              // not defined
    CGFontTexture& operator=(const CGFontTexture&);   // not defined
};
C_ASSERT(sizeof(CGFontTexture) == 0x68);
