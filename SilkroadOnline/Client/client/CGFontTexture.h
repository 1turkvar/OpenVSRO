#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString / LWString

struct SNGFont;

// CGFontTexture (RTTI .?AVCGFontTexture@@, sizeof 0x68 -- CGame::InitializeGame allocates 0x68 bytes;
// the character labels embed it as a 0x68-byte member). NOT PORTED YET: declarations only, for the
// one owner that creates, draws (the debug overlay) and deletes it through its own pointer
// (CGame+0x494), and for the list items of CIFListCtrl (SIFListItem::pFont, one heap text per row).
// The constructor (0x8B4F30) installs the vftable, builds its glyph list (+0x40) and resets the style
// with the default font; vtable slot 0 is the scalar deleting destructor.
class CGFontTexture
{
public:
    // 0x8B4F30
    CGFontTexture();
    // 0x8B4FA0: as the default constructor, with the font nFontHandle (a CTextBoard font context).
    explicit CGFontTexture(int nFontHandle);
    // vtable slot 0 (scalar deleting destructor)
    virtual ~CGFontTexture();

    // 0x8B2B50 (inlined accessor): the font of the following layouts. 1.
    char SetFontHandle(int nFontHandle) { m_nFontHandle = nFontHandle; return 1; }
    // 0x8B3AA0: lay out the narrow text strText (converted to wide). 1.
    char SetTextAnsi(const LString& strText);
    // 0x8B48B0: draw the laid-out text with its top-left at (x, y) and the alpha byAlpha.
    void DrawTextAt(int x, int y, BYTE byAlpha);
    // 0x8B3B60: lay out the wide text *pText.
    void SetText(const LWString* pText);
    // 0x8B3C10: the laid-out text into *pOut.
    void GetText(LWString* pOut);
    // 0x8B2B70 (CGFontTexture.cpp): every colour slot (+0x10 .. +0x20) to dwColor.
    void SetAllColorSlots(DWORD dwColor);
    // 0x8B2BA0: colour slot nSlot (0..3 -> +0x14..+0x20, 0 also the default +0x10; 4 default; 5 all).
    void SetColorSlot(int nSlot, DWORD dwColor);
    // 0x8B4400: the colour of state slot nSlot (the index name SetMaskSlot).
    void SetMaskSlot(int nSlot, DWORD dwColor);
    // 0x8B4750: draw with the colours of state nState (0 normal, 1 hover, 2 selected).
    void SelectState(int nState);
    // 0x8B2B90 (inlined accessor)
    void SetOption(int nOption) { m_nOption = nOption; }
    // 0x8B37A0: drop the laid-out glyphs (each released to the glyph cache); the text size 0.
    void ClearGlyphs();
    // 0x8B3EF0: lay out pszText up to the wrap width (m_nMaxWidth): the glyphs of the first line (a
    // break at the last space, else at the last glyph that fits). Returns where the next line starts,
    // NULL when the whole text fitted. bOption: the client setting by12C.
    const wchar_t* LayoutText(const wchar_t* pszText, int bOption);
    // 0x8B2CC0: the extent of the glyph ch in the font style nStyle: the width in the high word, the
    // height in the low word.
    DWORD MeasureGlyph(int nStyle, wchar_t ch);
    // 0x8B3820: the extent {cx, cy} of the first nGlyphs laid-out glyphs (wrapped at m_nMaxWidth, char
    // 10 breaks a line), i.e. the position after them.
    struct SExtent16 { short cx; short cy; };
    SExtent16* MeasureText(SExtent16* pOut, int nGlyphs);
    // 0x8B2C60 (inlined accessor): the wrap width of the following layouts.
    void SetMaxWidth(int nWidth) { m_nMaxWidth = nWidth; }
    // 0x8B2C70 (index name IsDirty): the number of laid-out lines.
    int  GetLineCount() const { return m_nLineCount; }
    // 0x8B3040: the font variant of the current style (CIFEdit::Render takes it off an empty box's
    // height when centring the caret).
    int  GetFontVariant();
    // 0x8B4260: draw the glyphs nFirst..nLast at (x, y) highlighted (the IME conversion target).
    void Render(int x, int y, int nFirst, int nLast);
    // The font record behind m_nFontHandle (a CGFXMainFrame font handle is its SNGFont).
    SNGFont* GetFont() const { return reinterpret_cast<SNGFont*>(m_nFontHandle); }
    // 0x8B2F20 (inlined accessor): the laid-out text size in pixels.
    short GetTextWidth() const  { return m_nTextWidth; }
    short GetTextHeight() const { return m_nTextHeight; }

public:
    int   m_nFontHandle;     // +0x04 CGFXMainFrame::GetFontHandle value
    BYTE  m_ab08[4];         // +0x08
    int   m_nOption;         // +0x0C (CTextBoard::SetFontOption mirrors its +0x94 here)
    DWORD m_dwDefaultColor;  // +0x10 colour of the default slot (SetColorSlot 0 / 4)
    DWORD m_adwColorSlot[4]; // +0x14 colour slots 0..3 (0 normal, 1 hover, 2 selected, 3 disabled)
    BYTE  m_ab24[4];         // +0x24
    int   m_nLineCount;      // +0x28 laid-out lines (GetLineCount)
    int   m_nMaxWidth;       // +0x2C wrap width of LayoutText (SetMaxWidth)
    int   m_nLineSpacing;    // +0x30 pixels between laid-out lines
    BYTE  m_ab34[0x18];      // +0x34 .. +0x4B scale (+0x3C), glyph list (+0x40)
    short m_nTextWidth;      // +0x4C laid-out text width
    short m_nTextHeight;     // +0x4E laid-out text height
    BYTE  m_ab50[0x10];      // +0x50 .. +0x5F not recovered yet
    int   m_nStyle;          // +0x60 font style flags (MeasureGlyph's nStyle)
    BYTE  m_ab64[4];         // +0x64 underline

private:
    CGFontTexture(const CGFontTexture&);              // not defined
    CGFontTexture& operator=(const CGFontTexture&);   // not defined
};
C_ASSERT(sizeof(CGFontTexture) == 0x68);
C_ASSERT(offsetof(CGFontTexture, m_nOption)     == 0x0C);
C_ASSERT(offsetof(CGFontTexture, m_nTextWidth)  == 0x4C);
C_ASSERT(offsetof(CGFontTexture, m_nTextHeight) == 0x4E);
C_ASSERT(offsetof(CGFontTexture, m_dwDefaultColor) == 0x10);
C_ASSERT(offsetof(CGFontTexture, m_adwColorSlot)   == 0x14);
C_ASSERT(offsetof(CGFontTexture, m_nLineCount)     == 0x28);
C_ASSERT(offsetof(CGFontTexture, m_nMaxWidth)      == 0x2C);
C_ASSERT(offsetof(CGFontTexture, m_nLineSpacing)   == 0x30);
C_ASSERT(offsetof(CGFontTexture, m_nStyle)         == 0x60);
