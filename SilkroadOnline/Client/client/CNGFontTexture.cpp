#include "CNGFontTexture.h"
#include "CRStateMgr.h"                      // g_RStateMgr (0x01112428): DrawLine

// Library / cross-batch helpers this class drives. In the binary they use optimized register
// conventions (e.g. the sentinel allocator takes no receiver; ClearListNodes receives the list in a
// register); they are declared here with ordinary signatures and resolved when their owners land.
extern void* AllocateListSentinel();                          // 0x477B50 allocate a 12-byte self-linked list sentinel (unlocked pool)
extern void  ClearListNodes(SNGList* list);                   // 0x477960 free every list node, reset the sentinel and count
extern void  DeallocatePooledBytes(void* block, unsigned n);  // 0x402AE0 sized deallocate through the shared pool
extern void  RejectEndIterator();                             // 0x477F70 lib:stl list-iterator end diagnostic
extern "C" void __cdecl FreeOuterObject(void* block);         // 0xB42C7C CRT free thunk (j__free)

// 0x4759D0
CNGFontTexture::CNGFontTexture()
{
    m_list.sentinel = (SNGListNode*)AllocateListSentinel();
    m_list.count    = 0;
    m_scale         = 1.0f;
    m_config0C      = 0;
    m_state40       = 0;
    m_maxLineWidth  = 0;
    m_totalHeight   = 0;
    m_provider      = 0;
    m_flagMask4     = 0;
    m_flagMask0     = 0;
    m_flagMask1     = 0;
    m_flagMask2     = 0;
    m_flagMask3     = 0;
    m_state68       = 0;
    m_lineCount     = 1;
    m_wrapWidth     = 0xFFFFFFFF;
    m_lineSpacing   = 5;
    m_mode          = 4;
    m_config10      = -1;
    m_config14      = -1;
    m_config18      = -1;
    m_config1C      = -1;
    m_config20      = -1;
    // +0x24 and +0x34..0x3B are intentionally left untouched, exactly as the original constructor.
}

// 0x475AD0
CNGFontTexture::CNGFontTexture(void* provider)
{
    m_list.sentinel = (SNGListNode*)AllocateListSentinel();
    m_list.count    = 0;
    InitializeFromProvider(provider);
}

// 0x475B30
CNGFontTexture::~CNGFontTexture()
{
    RecoverFontContents();
    ClearListNodes(&m_list);                        // operates on the embedded list at this+0x44
    DeallocatePooledBytes(m_list.sentinel, 12);
    m_list.sentinel = 0;
}

// 0x475A70 (vslot 0)
void* CNGFontTexture::ScalarDeletingDestructor(unsigned char flags)
{
    this->~CNGFontTexture();
    if (flags & 1)
        FreeOuterObject(this);
    return this;                                    // deleting-destructor convention: returns the original object
}

// 0x475BB0
int CNGFontTexture::InitializeFromProvider(void* provider)
{
    int result     = -1;
    m_scale        = 1.0f;
    m_lineCount    = 1;
    m_wrapWidth    = 0xFFFFFFFF;
    m_lineSpacing  = 5;
    m_mode         = 4;
    m_config10     = -1;
    m_config14     = -1;
    m_config18     = -1;
    m_config1C     = -1;
    m_config20     = -1;
    m_config0C     = 0;
    m_state40      = 0;
    m_maxLineWidth = 0;
    m_totalHeight  = 0;
    m_provider     = provider;
    if (provider)
    {
        result = InitializeFontFlags(5, 0);         // non-null provider path delegates the five masks
    }
    else
    {
        m_flagMask4 = 0;
        m_flagMask0 = 0;
        m_flagMask1 = 0;
        m_flagMask2 = 0;
        m_flagMask3 = 0;
    }
    m_state68 = 0;
    return result;
}

// 0x475E40
int CNGFontTexture::SetWrapWidth(int width)
{
    m_wrapWidth = width;                             // no cached measurement is recomputed, as in the original
    return width;
}

// 0x475DD0
void CNGFontTexture::SetState(unsigned char byState)
{
    // m_config10 is the current colour, m_config14..m_config20 the colours of the states 0..3;
    // m_flagMask0..3 their flag masks, m_flagMask4 the current mask.
    int nMask;
    switch ( byState )
    {
    case 0: m_config10 = m_config14; nMask = m_flagMask0; break;
    case 1: m_config10 = m_config18; nMask = m_flagMask1; break;
    case 2: m_config10 = m_config1C; nMask = m_flagMask2; break;
    case 3: m_config10 = m_config20; nMask = m_flagMask3; break;
    default:
        // BUG(CL-2008): an unknown state compares the argument itself with the current mask.
        nMask = byState;
        break;
    }
    if ( m_flagMask4 != nMask )
    {
        m_flagMask4 = nMask;
        RebuildText();
    }
}

// 0x476090
SNGMeasure* CNGFontTexture::MeasureGlyphLines(SNGMeasure* out)
{
    // The provider's metric at +4 is read first, even for an empty list (the original dereferences it
    // unconditionally); provider has no established type, so this one access stays a raw read.
    int providerMetric = *(int*)((char*)m_provider + 4);
    unsigned width     = 0;
    bool emptyList     = (m_list.count == 0);
    m_lineCount        = 1;
    m_maxLineWidth     = 0;
    if (emptyList)
        m_totalHeight = 0;
    else
        m_totalHeight = (short)(providerMetric + (short)m_lineSpacing);

    for (SNGListNode* node = m_list.sentinel->next; node != m_list.sentinel; node = node->next)
    {
        SNGGlyph* glyph = (SNGGlyph*)node->payload;
        if (glyph)
        {
            width += (unsigned)((int)glyph->width + (int)glyph->advance);
            if (width > m_wrapWidth)                 // unsigned wrap-limit comparison, preserved
            {
                short spacing = (short)m_lineSpacing;
                ++m_lineCount;
                width = (unsigned)(int)glyph->width;
                m_totalHeight = (short)(m_totalHeight + providerMetric + spacing);
            }
            if (glyph->code == 10)                   // newline independently starts a line
            {
                short newlineAdvance = (short)(providerMetric + (short)m_lineSpacing);
                ++m_lineCount;
                width = 0;
                m_totalHeight = (short)(m_totalHeight + newlineAdvance);
            }
            int cached = m_maxLineWidth;             // reloaded signed, so >=0x8000 can corrupt the comparison
            if (cached <= (int)width)
                m_maxLineWidth = (short)width;        // only the low WORD is updated
        }
        if (node == m_list.sentinel)
            RejectEndIterator();
    }

    out->lineWidth   = (unsigned short)width;         // final-line width, not the tracked maximum
    out->totalHeight = (unsigned short)m_totalHeight;
    return out;
}

// 0x4775B0
bool CNGFontTexture::HasFlagMask(unsigned char selector, int mask)
{
    switch (selector)
    {
        case 0:  return (mask & m_flagMask0) != 0;
        case 1:  return (mask & m_flagMask1) != 0;
        case 2:  return (mask & m_flagMask2) != 0;
        case 3:  return (mask & m_flagMask3) != 0;
        case 4:  return (mask & m_flagMask4) != 0;
        case 5:  // selector 5 is the AND of selectors 0..3 only; selector 4 is excluded (preserved).
            return HasFlagMask(0, mask) && HasFlagMask(1, mask)
                && HasFlagMask(2, mask) && HasFlagMask(3, mask);
        default: return false;
    }
}

// 0x475C20 RecoverFontContents, 0x476350 SetGlyphText, 0x477430 InitializeFontFlags, 0x476580
// BuildTextGlyphs, 0x477800 CopyGlyphTextToString and 0x476430 SetTextWithEllipsis are deferred to a later wave:
// the first four are own members not yet analysed (no body in G40), and SetTextWithEllipsis hands
// input/output to BuildTextGlyphs/CopyGlyphTextToString through EAX/EBX registers that cannot be
// reproduced byte-exact until those bodies are recovered. They are declared in the header.

// 0x475870
void DrawLine(DWORD dwColor, int nX1, int nY1, int nX2, int nY2, float fZ)
{
    // Two D3DFVF_XYZRHW vertices (rhw 0.1).
    struct SLineVertex
    {
        float x, y, z, rhw;
    };
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
    const SLineVertex aVertices[2] =
    {
        { (float)nX1, (float)nY1, fZ, 0.1f },
        { (float)nX2, (float)nY2, fZ, 0.1f },
    };
    g_RStateMgr.SetFVF(D3DFVF_XYZRHW);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_LINELIST, 1, aVertices, sizeof(SLineVertex));
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
}
