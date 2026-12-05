#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

#include "BSLib/PoolStl.h"   // LList / LMap : the client's pooled (allocator_nonthread) std::list / std::map
#include "EngineCommon/MemPool.h"   // CMemPool

struct __PML_TAG_BASIC;
struct __PML_TAG_COMMAND;
struct SPMLDocument;
class CIFWnd;

// CPMLLayer (RTTI .?AVCPMLLayer@@, vftable 0xDE183C). A PML (markup) layout layer: root class, no base.
// It has exactly ONE virtual - the scalar deleting destructor in slot 0 (0x9B1260) generated from the
// virtual ~CPMLLayer (0x9B0A50). Every other method is a non-virtual, directly-called member. (The
// vtable inventory that reports extra slots is reading past the one-entry table into adjacent .rdata.)
//
// Object extent is at least 0x7C bytes; 0x7C is the reconstructed size candidate (the final container
// ends at +0x70..+0x7B), NOT an allocation-proven size - the allocator body is absent. The field
// offsets below ARE proven and are asserted; the total size is only locked to the reconstruction.
//
// Container remodel (2026-12-02): the four intrusive lists and the two ordered trees are now REAL
// pooled std:: members (LList / LMap over std::allocator_nonthread). Under this toolchain each control
// block is 12 bytes (checked-iterator proxy + head + size), so they land at exactly the offsets the
// original object uses and the library list/tree/iterator thunks are gone. The large, recursive
// (Draw<->DrawTable<->child, ProcessOpening/Closing<->child) and EH-laden members are DECLARED here to
// fix the layout and API but their bodies are deferred to later waves - they cross unported PML
// record-type dependencies.
class CPMLLayer
{
public:
    // 16-byte font/style record: the value stored in each 24-byte font-style list node (payload at +8).
    // The four words form one style record copied whole by a push; no RTTI-exact field names recovered.
    struct SFontStyle
    {
        // 0x9A61D0: Reset. (CIFPML::RebuildLayout fills it from its text board: the font height, the back
        // colour, the text colour and the style word of its CGFontTexture.)
        SFontStyle() { Reset(); }
        // 0x9A5250: {0, 0, 0xFFFFFFFF, 0}. Returns 0.
        int Reset() { word0 = 0; word1 = 0; word2 = 0xFFFFFFFF; word3 = 0; return 0; }

        DWORD word0;   // +0x00
        DWORD word1;   // +0x04
        DWORD word2;   // +0x08
        DWORD word3;   // +0x0C
    };

    // 8-byte spacing/alignment record: the value of each 16-byte spacing list node (payload at +8). The
    // low byte of alignWord carries the line alignment (G20 analysis).
    struct SSpacingStyle
    {
        // 0x9A61C0: Reset.
        SSpacingStyle() { Reset(); }
        // 0x9A5240: the spacing 0 and the alignment byte 0 (the original leaves the other three bytes of
        // alignWord alone).
        void Reset() { word0 = 0; alignWord = 0; }

        DWORD word0;     // +0x00 spacing metric
        DWORD alignWord; // +0x04 low byte = alignment
    };

    // CPMLLayer::_PMLResList (.?AU_PMLResList@CPMLLayer@@): one layout line, pool-allocated from
    // CMemPool<"PML007",_PMLResList,100,1> at 0xEEF010 (sizeof 0x20; New 0x9AEBA0 zeroes the scalars).
    struct _PMLResList
    {
        _PMLResList() : kindAndPosition(0), ascent(0), spacing(0), alignment(0) {}

        DWORD                   kindAndPosition; // +0x00
        DWORD                   ascent;          // +0x04
        DWORD                   spacing;         // +0x08 the line's height/spacing (FinalizeLayout)
        char                    alignment;       // +0x0C 0 = inherit the previous line's
        LVector<BYTE*>::Type    resources;       // +0x10 the line's resource items (first byte = kind)
    };
    C_ASSERT(offsetof(_PMLResList, alignment) == 0x0C);
    C_ASSERT(offsetof(_PMLResList, resources) == 0x10);
    C_ASSERT(sizeof(_PMLResList) == 0x20);

public:
    // 0x9B1150: construct an empty layer (installs the vftable, zeroes the scalars). The six std::
    // container members self-construct empty (each creates its own sentinel/header).
    CPMLLayer();
    // 0x9B0A50 (scalar deleting destructor 0x9B1260, vtable slot 0): drop the owned child layers and the
    // in-progress resources, then the std:: members free their own nodes.
    virtual ~CPMLLayer();

    // 0x9A52C0 (body shared with __PML_TABLE_DATA::__TD): the layer's origin. Returns x.
    int   SetOrigin(int x, int y) { m_originX = x; m_originY = y; return x; }
    // 0x9A52E0: {origin x, origin y, width, height}.
    RECT* GetRectangle(RECT* pOut) const
    {
        pOut->left = m_originX; pOut->top = m_originY; pOut->right = m_widthLimit; pOut->bottom = m_finalHeight;
        return pOut;
    }
    // 0x9A5300 (body shared with __PML_TABLE_DATA::__TD): {width, height}.
    SIZE* GetSize(SIZE* pOut) const { pOut->cx = m_widthLimit; pOut->cy = m_finalHeight; return pOut; }

    // ---- Wave-1 members (defined) ------------------------------------------------------------------

    // 0x9ADF00: current (back) line-resource record, or 0 when the line list is empty.
    int GetCurrentResourceLine();
    // 0x9AE970: push a 16-byte font-style value onto the front of the font-style stack; return a pointer
    // to the stored record.
    void* PushFontStyle(int styleWord0, int styleWord1, int styleWord2, int styleWord3);
    // 0x9AE9B0: pointer to the current (front) font-style record, or 0 when the font-style stack is empty.
    int GetCurrentFontStyle();
    // 0x9AE9D0: push an 8-byte spacing/alignment value onto the front of the spacing stack; return a
    // pointer to the stored record.
    void* PushSpacingStyle(int spacingWord0, int spacingWord1);
    // 0x9AEA10: pointer to the current (front) spacing record, or 0 when the spacing stack is empty.
    int GetCurrentSpacingStyle();
    // 0x9AEA30: insert a unique (key,resource) alias into the resource-lookup tree.
    int AddResourceLookup(unsigned int key, unsigned int resource);
    // 0x9AEA60: find the resource aliased under a key in the resource-lookup tree; 0 if absent.
    int FindResource(int key);
    // 0x9AF8D0: finalize width/height from the measured extents (layout mode 3 subtracts the last line
    // spacing), then apply line alignment. Tail-returns ApplyLineAlignment's result.
    void* FinalizeLayout();
    // 0x9AF910: pop the front font-style node; see BUG(CL-0983) for the empty-stack path.
    void* PopFontStyle();
    // 0x9AF940: pop the front spacing node; see BUG(CL-0983) for the empty-stack path.
    void* PopSpacingStyle();
    // 0x9AF0F0: allocate a line-resource record from the _PMLResList pool, fill its kind/position words,
    // inherit the previous line's alignment when none is given, and append it to the line list.
    int AppendResourceLine(int kindAndPosition, int ascentField, int widthField, char alignment);

    // 0x9ACD80 (a free function of the layer's source file; static here): how a command tag places
    // its content: 1 <sml2>, 2 <layer> or a tag with an abs_pos (attribute 11 = its y) - a separate
    // layer, 3 <td>, 0 inline.
    static BYTE ClassifyLayoutTagBlock(const __PML_TAG_COMMAND* pTag);

    // ---- Deferred members (declared only; bodies in later waves) ------------------------------------
    int   CreateImageEntity(int nArg2, int nArg3, int nArg4, int nArg5);   // 0x9A9280
    void  ClearSeparateLayers();                               // 0x9ACC60
    void  ClearKeyedLayers();                                  // 0x9ACE00
    void  Draw(int nScrollY);                                  // 0x9ADA40 (recursive; CIFPML: the scroll position)
    void  DrawTable(int nArg2, int nArg3, int nArg4);                   // 0x9ADC90 (recursive)
    void  AppendTableRow(int nArg2);                              // 0x9ADF20
    void  ComputeTableLayout(int nArg2);                          // 0x9AE050 (EH, ~2.3KB)
    void* ApplyLineAlignment();                                // 0x9AF180
    // 0x9B1280: lay out the tags from *pTag of pDocument in pArea for pOwner with the base text style
    // pText and paragraph style pParagraph (nDepth 0 for the root layer).
    void  Layout(CIFWnd* pOwner, RECT* pArea, SFontStyle* pText, SSpacingStyle* pParagraph, SPMLDocument* pDocument,
                 LList<__PML_TAG_BASIC*>::Type::iterator* pTag, int nDepth);
    void  AppendTextTag(int nArg2, int nArg3);                       // 0x9AF330
    void  AppendImageTag(int nArg2, int nArg3, int nArg4);              // 0x9AF500 (EH)
    void  AttachChildLayer(int nArg2);                            // 0x9AF810
    void  AppendLayerTag(int nArg2, int nArg3);                      // 0x9AFAE0
    void  ClearResources();                                    // 0x9AFF60 (EH, ~1.6KB)
    void  ProcessClosingCommand(int nArg2);                       // 0x9B05D0 (recursive)
    void  BeginTable(int nArg2);                                  // 0x9B07B0
    void  ProcessOpeningCommand(int nArg2);                       // 0x9B0BD0 (recursive, ~1.3KB)
    int   CreateChildLayer(int nArg2, int nArg3);                    // 0x9B1570
    void  AppendTableCell(int nArg2, int nArg3);                     // 0x9B1620

public:
    // --- layout (offsets proven; total 0x7C is the reconstruction candidate, not allocation-proven) --
    void*     m_pWindowContext;    // +0x04 external GUI/window context
    DWORD     m_dw08;              // +0x08 zeroed by ctor; role unresolved
    BYTE      m_layoutMode;        // +0x0C layout/alignment mode (3 => subtract last line spacing)
    BYTE      m_childFlowFlag;     // +0x0D child-layer flow flag
    WORD      m_pad0E;             // +0x0E padding/unresolved
    int       m_originX;           // +0x10 signed horizontal origin
    int       m_originY;           // +0x14 signed vertical origin
    int       m_widthLimit;        // +0x18 layout width limit (INT_MAX => measured width)
    int       m_finalHeight;       // +0x1C final layout height
    int       m_measuredWidth;     // +0x20 measured maximum width
    int       m_measuredHeight;    // +0x24 measured maximum height
    int       m_childContext;      // +0x28 context forwarded into child init

    // +0x2C font-style stack: front = current style. Pooled std::list, 24-byte nodes (16-byte value).
    LList<SFontStyle>::Type    m_fontStyles;
    // +0x38 spacing/alignment stack: front = current. Pooled std::list, 16-byte nodes (8-byte value).
    LList<SSpacingStyle>::Type m_spacingStyles;

    BYTE      m_buildingTable;     // +0x44 building-table flag
    BYTE      m_pad45[3];          // +0x45 padding/unresolved
    void*     m_pTableData;        // +0x48 owned in-progress __PML_TABLE_DATA*

    // +0x4C resource lookup: unsigned-key ordered tree of resource aliases (non-owning). Pooled
    // std::map, 24-byte nodes (key +0x0C, resource +0x10, colour +0x14, nil +0x15).
    LMap<unsigned int, unsigned int>::Type m_resourceLookup;
    // +0x58 owned line-resource list: current line is the back element. Pooled std::list, 12-byte nodes.
    LList<_PMLResList*>::Type               m_lineResourceList;
    // +0x64 owned keyed child-layer tree. Pooled std::map, 24-byte nodes, value CPMLLayer*.
    LMap<unsigned int, CPMLLayer*>::Type    m_keyedChildLayers;
    // +0x70 owned separate child-layer list. Pooled std::list, 12-byte nodes, value CPMLLayer*.
    LList<CPMLLayer*>::Type                  m_separateChildList;
};

C_ASSERT(offsetof(CPMLLayer, m_pWindowContext)    == 0x04);
C_ASSERT(offsetof(CPMLLayer, m_dw08)              == 0x08);
C_ASSERT(offsetof(CPMLLayer, m_layoutMode)        == 0x0C);
C_ASSERT(offsetof(CPMLLayer, m_childFlowFlag)     == 0x0D);
C_ASSERT(offsetof(CPMLLayer, m_originX)           == 0x10);
C_ASSERT(offsetof(CPMLLayer, m_originY)           == 0x14);
C_ASSERT(offsetof(CPMLLayer, m_widthLimit)        == 0x18);
C_ASSERT(offsetof(CPMLLayer, m_finalHeight)       == 0x1C);
C_ASSERT(offsetof(CPMLLayer, m_measuredWidth)     == 0x20);
C_ASSERT(offsetof(CPMLLayer, m_measuredHeight)    == 0x24);
C_ASSERT(offsetof(CPMLLayer, m_childContext)      == 0x28);
C_ASSERT(offsetof(CPMLLayer, m_fontStyles)        == 0x2C);
C_ASSERT(offsetof(CPMLLayer, m_spacingStyles)     == 0x38);
C_ASSERT(offsetof(CPMLLayer, m_buildingTable)     == 0x44);
C_ASSERT(offsetof(CPMLLayer, m_pTableData)        == 0x48);
C_ASSERT(offsetof(CPMLLayer, m_resourceLookup)    == 0x4C);
C_ASSERT(offsetof(CPMLLayer, m_lineResourceList)  == 0x58);
C_ASSERT(offsetof(CPMLLayer, m_keyedChildLayers)  == 0x64);
C_ASSERT(offsetof(CPMLLayer, m_separateChildList) == 0x70);
// 0x7C is the reconstructed size candidate (md: not allocation-proven); it locks this layout only.
C_ASSERT(sizeof(CPMLLayer) == 0x7C);   // also the object size of its pool (0xEEEFB8)

// 0x00EEEFB8 (static ctor 0xD75E00): the layer pool, "PML006" (defined in CPMLLayer.cpp).
extern CMemPool<0x504D4C3030360000ui64, CPMLLayer, 100, 1> g_pmlLayerPool;
