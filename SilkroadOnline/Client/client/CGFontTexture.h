#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"   // LString

// CGFontTexture (RTTI .?AVCGFontTexture@@, sizeof 0x68 -- CGame::InitializeGame allocates 0x68 bytes;
// the character labels embed it as a 0x68-byte member). NOT PORTED YET: declarations only, for the
// one owner that creates, draws (the debug overlay) and deletes it through its own pointer
// (CGame+0x494). The constructor
// (0x8B4F30) installs the vftable, builds its glyph list (+0x40) and resets the style with the
// default font; vtable slot 0 is the scalar deleting destructor.
class CGFontTexture
{
public:
    // 0x8B4F30
    CGFontTexture();
    // vtable slot 0 (scalar deleting destructor)
    virtual ~CGFontTexture();

    // 0x8B2B50 (inlined accessor): the font of the following layouts. 1.
    char SetFontHandle(int nFontHandle) { m_nFontHandle = nFontHandle; return 1; }
    // 0x8B3AA0: lay out the narrow text strText (converted to wide). 1.
    char SetTextAnsi(const LString& strText);
    // 0x8B48B0: draw the laid-out text with its top-left at (x, y) and the alpha byAlpha.
    void DrawTextAt(int x, int y, BYTE byAlpha);

private:
    int  m_nFontHandle;     // +0x04 CGFXMainFrame::GetFontHandle value
    BYTE m_abState[0x60];   // +0x08 .. +0x67 not recovered yet

    CGFontTexture(const CGFontTexture&);              // not defined
    CGFontTexture& operator=(const CGFontTexture&);   // not defined
};
C_ASSERT(sizeof(CGFontTexture) == 0x68);
