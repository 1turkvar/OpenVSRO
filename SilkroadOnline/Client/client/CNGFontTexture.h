#pragma once

#include <windows.h>
#include <stddef.h>

// CNGFontTexture (RTTI .?AVCNGFontTexture@@, vftable 0x00E17A4C, 1 slot = scalar deleting destructor).
// Root class, no base. A text-layout object: it holds an external font/metrics provider, wrap/spacing
// configuration, five flag masks, cached line dimensions, and an embedded circular doubly-linked glyph
// list. Object extent is at least 0x6C bytes (a DWORD store ends at +0x6B); the exact allocation size
// is not proven by the constructors, so no sizeof is asserted here, only the proven field offsets.
//
// Several compiler-optimized members use non-standard register conventions in the binary (the two
// constructors are __stdcall with the object passed on the stack; InitializeFromProvider is a custom
// ESI=object/ECX=provider body). They are expressed here as ordinary C++ members with the same argument
// count and behaviour; the optimizer's exact register shape is not reproducible in portable C++.

// One node of the embedded glyph list (12 bytes): next, previous, and a glyph payload pointer.
struct SNGListNode
{
    SNGListNode* next;      // +0x00
    SNGListNode* prev;      // +0x04
    void*        payload;   // +0x08  glyph record (its RTTI is not established)
};
C_ASSERT(sizeof(SNGListNode) == 0x0C);

// The embedded list control block at CNGFontTexture +0x44. Iteration runs from sentinel->next to
// sentinel; the sentinel is a self-linked 12-byte node allocated at construction.
struct SNGList
{
    void*        field_00;  // +0x00 (CNGFontTexture +0x44) leading control word, not initialized by ctor
    SNGListNode* sentinel;  // +0x04 (CNGFontTexture +0x48) owned circular-list sentinel
    unsigned     count;     // +0x08 (CNGFontTexture +0x4C) element count
};
C_ASSERT(sizeof(SNGList) == 0x0C);

// Fields a measured glyph payload exposes (only +0x00/+0x08/+0x38 are observed; the rest is opaque).
// Named struct rather than raw offset math; its real class/RTTI is unknown.
struct SNGGlyph
{
    short  width;           // +0x00  signed glyph width
    short  field_02;        // +0x02
    short  field_04;        // +0x04
    short  field_06;        // +0x06
    short  code;            // +0x08  character code (compared to 10 = newline)
    short  field_0A[23];    // +0x0A..+0x37 (0x2E bytes)
    short  advance;         // +0x38  signed advance/spacing
};
C_ASSERT(offsetof(SNGGlyph, code) == 0x08);
C_ASSERT(offsetof(SNGGlyph, advance) == 0x38);

// Two-WORD output of MeasureGlyphLines: final-line width, then cached total height.
struct SNGMeasure
{
    unsigned short lineWidth;   // +0x00
    unsigned short totalHeight; // +0x02
};

class CNGFontTexture
{
public:
    // 0x4759D0: default constructor. Allocates the list sentinel and sets the documented defaults
    // (line count 1, wrap width -1, spacing 5, mode 4, scale 1.0, five config DWORDs -1).
    CNGFontTexture();
    // 0x475AD0: provider constructor. Installs the vptr, allocates the sentinel, then InitializeFromProvider.
    explicit CNGFontTexture(void* provider);
    // 0x475B30: destructor. Recovers font contents, clears the glyph list, frees the sentinel.
    // Virtual: the single vtable slot (0xE17A4C) is its scalar deleting destructor.
    virtual ~CNGFontTexture();

    // 0x475A70 (vslot 0): scalar deleting destructor — runs ~CNGFontTexture, then frees the outer
    // object through the CRT when flags bit 0 is set, and returns the original object.
    void* ScalarDeletingDestructor(unsigned char flags);

    // 0x475BB0: reset defaults, store the provider, then either InitializeFontFlags(5,0) for a non-null
    // provider or clear the five masks for a null one. Returns -1 when the provider is null.
    int InitializeFromProvider(void* provider);

    // 0x475E40: store the wrap-width limit (+0x2C) without recomputing any cached measurement.
    int SetWrapWidth(int width);

    // 0x475DD0: select the colour state 0..3 (normal .. disabled; CNIFButton uses 0 and 3): the
    // current colour (+0x10) becomes the state's colour (+0x14..+0x20), and when the state's flag mask
    // (+0x54..+0x60) differs from the current one (+0x64) it is taken and the text rebuilt.
    void SetState(unsigned char byState);

    // 0x476090: measure the glyph list into {final-line width, total height}; returns the output pointer.
    SNGMeasure* MeasureGlyphLines(SNGMeasure* out);

    // 0x476430: build glyphs from the input text under a temporary wrap width; on a non-empty result,
    // optionally replace the tail with an ellipsis, then rebuild. Returns the first build's result.
    int SetTextWithEllipsis(int inputText, int tempWidth, int unusedArg, int trimPrefix);

    // 0x4775B0: test a flag mask by selector. Selectors 0..4 test the matching mask; selector 5 is the
    // AND of selectors 0..3 only (4 is excluded); any other selector returns false.
    bool HasFlagMask(unsigned char selector, int mask);

    // 0x476350: rebuild the glyph list from a wide text string. Called by the text-board SetText path;
    // its body (text -> glyph build + ellipsis handling) lands in a later wave (unresolved in FAST).
    int SetGlyphText(const wchar_t* text);

    // 0x475C20: tear down the current glyph contents (used by the text-board empty-text path and the
    // destructor). Public so embedding text boards can drive it; body deferred to a later wave.
    void RecoverFontContents();              // 0x475C20

private:
    // Own members reached by the above but not yet analysed (their bodies land in a later wave). Declared
    // so the call sites name the real owner instead of an opaque sub_. Each keeps its binary address.
    int  InitializeFontFlags(int a, int b);  // 0x477430
    int  BuildTextGlyphs(int inputText, int flag); // 0x476580
    void CopyGlyphTextToString();            // 0x477800
    void RebuildText();                      // 0x476170 (original: this in ESI)

public:
    void*          m_provider;      // +0x04 external font/metrics provider; measurement reads [provider+4]
    unsigned char  m_mode;          // +0x08 mode byte, init 4
    unsigned char  m_pad09[3];      // +0x09..0x0B unobserved
    int            m_config0C;      // +0x0C config value, init 0
    int            m_config10;      // +0x10 config value, init -1
    int            m_config14;      // +0x14 config value, init -1
    int            m_config18;      // +0x18 config value, init -1
    int            m_config1C;      // +0x1C config value, init -1
    int            m_config20;      // +0x20 config value, init -1
    int            m_pad24;         // +0x24 unobserved
    int            m_lineCount;     // +0x28 line count, init 1
    unsigned       m_wrapWidth;     // +0x2C wrap-width limit (unsigned compare), init -1
    int            m_lineSpacing;   // +0x30 line spacing (only low WORD consumed), init 5
    int            m_pad34[2];      // +0x34..0x3B unobserved
    float          m_scale;         // +0x3C init 1.0
    int            m_state40;       // +0x40 init 0
    SNGList        m_list;          // +0x44 embedded glyph list control block
    short          m_maxLineWidth;  // +0x50 cached maximum line width (WORD)
    short          m_totalHeight;   // +0x52 cached total height (WORD)
    int            m_flagMask0;     // +0x54
    int            m_flagMask1;     // +0x58
    int            m_flagMask2;     // +0x5C
    int            m_flagMask3;     // +0x60
    int            m_flagMask4;     // +0x64
    int            m_state68;       // +0x68 init 0
};

C_ASSERT(offsetof(CNGFontTexture, m_provider)     == 0x04);
C_ASSERT(offsetof(CNGFontTexture, m_mode)         == 0x08);
C_ASSERT(offsetof(CNGFontTexture, m_config0C)     == 0x0C);
C_ASSERT(offsetof(CNGFontTexture, m_config20)     == 0x20);
C_ASSERT(offsetof(CNGFontTexture, m_lineCount)    == 0x28);
C_ASSERT(offsetof(CNGFontTexture, m_wrapWidth)    == 0x2C);
C_ASSERT(offsetof(CNGFontTexture, m_lineSpacing)  == 0x30);
C_ASSERT(offsetof(CNGFontTexture, m_scale)        == 0x3C);
C_ASSERT(offsetof(CNGFontTexture, m_state40)      == 0x40);
C_ASSERT(offsetof(CNGFontTexture, m_list)         == 0x44);
C_ASSERT(offsetof(CNGFontTexture, m_maxLineWidth) == 0x50);
C_ASSERT(offsetof(CNGFontTexture, m_totalHeight)  == 0x52);
C_ASSERT(offsetof(CNGFontTexture, m_flagMask0)    == 0x54);
C_ASSERT(offsetof(CNGFontTexture, m_flagMask4)    == 0x64);
C_ASSERT(offsetof(CNGFontTexture, m_state68)      == 0x68);

// 0x475870 (colour in EAX; CNGFontTexture::Render and CNIFEdit::Render: the underline and the caret):
// one pre-transformed line (x1, y1) - (x2, y2) at depth fZ in dwColor (the texture factor), untextured
// (stage 0 colour = the factor), through the render-state cache.
void DrawLine(DWORD dwColor, int nX1, int nY1, int nX2, int nY2, float fZ);
