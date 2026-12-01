#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// CPMLLayer (RTTI .?AVCPMLLayer@@, vftable 0xDE183C). A PML (markup) layout layer: root class, no base.
// It has exactly ONE virtual - the scalar deleting destructor in slot 0 (0x9B1260) generated from the
// virtual ~CPMLLayer (0x9B0A50). Every other method is a non-virtual, directly-called member. (The
// vtable inventory that reports extra slots is reading past the one-entry table into adjacent .rdata.)
//
// Object extent is at least 0x7C bytes; 0x7C is the reconstructed size candidate (the final container
// ends at +0x70..+0x7B), NOT an allocation-proven size - the allocator body is absent. The field
// offsets below ARE proven and are asserted; the total size is only locked to the reconstruction.
//
// Wave 1 defines the small, self-contained style/resource-stack members. The large, recursive
// (Draw<->DrawTable<->child, ProcessOpening/Closing<->child) and EH-laden members (ctor, dtor,
// ComputeTableLayout, ClearResources, the tag/table builders) are DECLARED here to fix the layout and
// API but their bodies are deferred to later waves - they cross unported container/iterator/pool
// helper classes and need compiler unwind funclets.
class CPMLLayer
{
public:
    // 12-byte container header shared by the layer's intrusive lists and ordered trees. The first word
    // is auxiliary container/allocator storage (not a vptr); the constructor does not initialize every
    // such word. Node/value shapes differ per container and are documented at each field below.
    struct Container
    {
        DWORD  aux;        // +0x00 auxiliary container/debug/allocator word
        DWORD* sentinel;   // +0x04 sentinel node pointer
        DWORD  count;      // +0x08 element count
    };

public:
    // 0x9B1150: construct an empty layer (installs the vftable, zeroes scalars, self-links the
    // containers). EH-laden - body deferred to a later wave.
    CPMLLayer();
    // 0x9B0A50 (scalar deleting destructor 0x9B1260, vtable slot 0): tears down every owned container
    // and the in-progress table. EH-laden - body deferred.
    virtual ~CPMLLayer();

    // ---- Wave-1 members (defined) ------------------------------------------------------------------

    // 0x9ADF00: current (back) line-resource node value, or 0 when the line list is empty.
    int GetCurrentResourceLine();
    // 0x9AE970: push a 16-byte font-style value onto the front of the font-style stack; return the node
    // value slot. The four words form one style record copied by the list insert.
    void* PushFontStyle(int styleWord0, int styleWord1, int styleWord2, int styleWord3);
    // 0x9AE9B0: current (front) font-style value pointer, or 0 when the font-style stack is empty.
    int GetCurrentFontStyle();
    // 0x9AE9D0: push an 8-byte spacing/alignment value onto the front of the spacing stack; return the
    // node value slot.
    void* PushSpacingStyle(int spacingWord0, int spacingWord1);
    // 0x9AEA10: current (front) spacing value pointer, or 0 when the spacing stack is empty.
    int GetCurrentSpacingStyle();
    // 0x9AEA30: insert a (key,resource) alias into the resource-lookup tree.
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

    // ---- Deferred members (declared only; bodies in later waves) ------------------------------------
    int   CreateImageEntity(int a2, int a3, int a4, int a5);   // 0x9A9280
    void  ClearSeparateLayers();                               // 0x9ACC60
    void  ClearKeyedLayers();                                  // 0x9ACE00
    void  Draw(int a2, int a3);                                // 0x9ADA40 (recursive)
    void  DrawTable(int a2, int a3, int a4);                   // 0x9ADC90 (recursive)
    void  AppendTableRow(int a2);                              // 0x9ADF20
    void  ComputeTableLayout(int a2);                          // 0x9AE050 (EH, ~2.3KB)
    void* ApplyLineAlignment();                                // 0x9AF180
    void  AppendTextTag(int a2, int a3);                       // 0x9AF330
    void  AppendImageTag(int a2, int a3, int a4);              // 0x9AF500 (EH)
    void  AttachChildLayer(int a2);                            // 0x9AF810
    void  AppendLayerTag(int a2, int a3);                      // 0x9AFAE0
    void  ClearResources();                                    // 0x9AFF60 (EH, ~1.6KB)
    void  ProcessClosingCommand(int a2);                       // 0x9B05D0 (recursive)
    void  BeginTable(int a2);                                  // 0x9B07B0
    void  ProcessOpeningCommand(int a2);                       // 0x9B0BD0 (recursive, ~1.3KB)
    int   CreateChildLayer(int a2, int a3);                    // 0x9B1570
    void  AppendTableCell(int a2, int a3);                     // 0x9B1620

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
    Container m_fontStyleStack;    // +0x2C list: 24-byte nodes, 16-byte value at +8 (front = current)
    Container m_spacingStyleStack; // +0x38 list: 16-byte nodes, 8-byte value at +8
    BYTE      m_buildingTable;     // +0x44 building-table flag
    BYTE      m_pad45[3];          // +0x45 padding/unresolved
    void*     m_pTableData;        // +0x48 owned in-progress __PML_TABLE_DATA*
    Container m_resourceLookup;    // +0x4C ordered tree: 24-byte nodes, key +0xC, resource +0x10
    Container m_lineResourceList;  // +0x58 owned list: 12-byte nodes, _PMLResList* value at +8
    Container m_keyedChildLayers;  // +0x64 owned tree: value CPMLLayer*
    Container m_separateChildList; // +0x70 owned list: 12-byte nodes, CPMLLayer* value at +8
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
C_ASSERT(offsetof(CPMLLayer, m_fontStyleStack)    == 0x2C);
C_ASSERT(offsetof(CPMLLayer, m_spacingStyleStack) == 0x38);
C_ASSERT(offsetof(CPMLLayer, m_buildingTable)     == 0x44);
C_ASSERT(offsetof(CPMLLayer, m_pTableData)        == 0x48);
C_ASSERT(offsetof(CPMLLayer, m_resourceLookup)    == 0x4C);
C_ASSERT(offsetof(CPMLLayer, m_lineResourceList)  == 0x58);
C_ASSERT(offsetof(CPMLLayer, m_keyedChildLayers)  == 0x64);
C_ASSERT(offsetof(CPMLLayer, m_separateChildList) == 0x70);
// 0x7C is the reconstructed size candidate (md: not allocation-proven); it locks this layout only.
C_ASSERT(sizeof(CPMLLayer) == 0x7C);
