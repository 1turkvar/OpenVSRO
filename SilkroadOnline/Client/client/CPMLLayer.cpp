#include "CPMLLayer.h"
#include "__PML_TAG_COMMAND.h"

// 0x00EEEFB8 (static ctor 0xD75E00, PMLLayer.cpp): the layer pool, "PML006", 100 layers per block.
CMemPool<0x504D4C3030360000ui64, CPMLLayer, 100, 1> g_pmlLayerPool;

// After the container remodel the layer drives its style stacks, the resource-lookup tree and the owned
// child lists through REAL pooled std:: members, so the library list/tree/iterator/sentinel thunks are
// gone. Only two non-STL dependencies remain, both deferred to other waves:
//
//  * the _PMLResList payload allocator and its global pool, used by AppendResourceLine; and
//  * two unresolved class methods the destructor calls on `this` (owner '?' in the index).
//
// client_lib is a .lib with no exe link, so each is kept as an unresolved extern of the exact ABI its
// call site proves and resolves when its owner is ported.

// 0x9AEBA0 CPMLLayer::AllocateResourceLine (index owner lib): allocate and recycle a _PMLResList record
// out of the CMemPool at 0xEEF010. Returns the record (as int); the caller fills and appends it.
extern int (__thiscall* AllocateResourceLine)(void* pPool);
extern BYTE g_pmlResListPool;   // CMemPool<...,CPMLLayer::_PMLResList,100,1> global at 0xEEF010

// 0x9A8560 ResetSubObjectAt44 / 0x9A8570 ResetSubObjectAt56 (index owner '?'): two 8-byte class methods
// the destructor invokes on the layer; their owning class is unresolved, so they stay opaque thiscalls.
extern void (__thiscall* ResetSubObjectAt44)(void* self);
extern void (__thiscall* ResetSubObjectAt56)(void* self);

// 0x9B1150 — construct an empty layer: the vftable store is implicit and the six std:: container members
// self-construct empty, so only the scalar fields are initialized here. The original leaves +0x0E and
// +0x45 untouched, and this does too.
CPMLLayer::CPMLLayer()
{
    m_pWindowContext = 0;
    m_dw08 = 0;
    m_layoutMode = 0;
    m_childFlowFlag = 0;
    m_originX = 0;
    m_originY = 0;
    m_widthLimit = 0;
    m_finalHeight = 0;
    m_measuredWidth = 0;
    m_measuredHeight = 0;
    m_childContext = 0;
    m_buildingTable = 0;
    m_pTableData = 0;
}

// 0x9B0A50 — destroy the layer (the scalar deleting thunk 0x9B1260 is compiler-emitted). Drop the owned
// keyed/separate child layers and the in-progress resources (those own their pointees), then let the
// std:: members free their own nodes as this object is destroyed.
CPMLLayer::~CPMLLayer()
{
    if (!m_keyedChildLayers.empty())
        ClearKeyedLayers();
    if (!m_separateChildList.empty())
        ClearSeparateLayers();
    ClearResources();
    ResetSubObjectAt44(this);
    ResetSubObjectAt56(this);

    // The resource-lookup tree aliases are non-owning; the original re-empties the tree before teardown.
    m_resourceLookup.clear();
    m_childContext = 0;
    // The font/spacing stacks, the line list and both trees release their nodes in the implicit
    // member destructors that run after this body.
}

// 0x9ADF00
int CPMLLayer::GetCurrentResourceLine()
{
    if (m_lineResourceList.empty())
        return 0;
    return (int)m_lineResourceList.back();   // current line is the back record
}

// 0x9AE970
void* CPMLLayer::PushFontStyle(int styleWord0, int styleWord1, int styleWord2, int styleWord3)
{
    SFontStyle style;
    style.word0 = (DWORD)styleWord0;
    style.word1 = (DWORD)styleWord1;
    style.word2 = (DWORD)styleWord2;
    style.word3 = (DWORD)styleWord3;
    m_fontStyles.push_front(style);
    return &m_fontStyles.front();   // pointer to the stored record (node payload at +8)
}

// 0x9AE9B0
int CPMLLayer::GetCurrentFontStyle()
{
    if (m_fontStyles.empty())
        return 0;
    return (int)&m_fontStyles.front();
}

// 0x9AE9D0
void* CPMLLayer::PushSpacingStyle(int spacingWord0, int spacingWord1)
{
    SSpacingStyle spacing;
    spacing.word0 = (DWORD)spacingWord0;
    spacing.alignWord = (DWORD)spacingWord1;
    m_spacingStyles.push_front(spacing);
    return &m_spacingStyles.front();
}

// 0x9AEA10
int CPMLLayer::GetCurrentSpacingStyle()
{
    if (m_spacingStyles.empty())
        return 0;
    return (int)&m_spacingStyles.front();
}

// 0x9AEA30
int CPMLLayer::AddResourceLookup(unsigned int key, unsigned int resource)
{
    // Unique insert: an existing key is left unchanged. Report whether a node was added.
    return m_resourceLookup.insert(std::make_pair(key, resource)).second ? 1 : 0;
}

// 0x9AEA60
int CPMLLayer::FindResource(int key)
{
    LMap<unsigned int, unsigned int>::Type::iterator it = m_resourceLookup.find((unsigned int)key);
    if (it == m_resourceLookup.end())
        return 0;
    return (int)it->second;   // a stored 0 reads back as the not-found 0, as in the original
}

// 0x9AF8D0
void* CPMLLayer::FinalizeLayout()
{
    if (m_widthLimit == 0x7FFFFFFF)
        m_widthLimit = m_measuredWidth;
    bool subtractLastSpacing = (m_layoutMode == 3);
    m_finalHeight = m_measuredHeight;
    if (subtractLastSpacing)
        m_finalHeight -= *(DWORD*)(GetCurrentResourceLine() + 8);   // last line's spacing (_PMLResList+8)
    return ApplyLineAlignment();
}

// 0x9AF910
void* CPMLLayer::PopFontStyle()
{
    // BUG(CL-0983): the original returns an uninitialized value on the empty-stack path (and the erase
    // iterator otherwise); no caller uses the result meaningfully. Kept behaviourally as a plain pop.
    if (!m_fontStyles.empty())
        m_fontStyles.pop_front();
    return 0;
}

// 0x9AF940
void* CPMLLayer::PopSpacingStyle()
{
    // BUG(CL-0983): same empty-stack path as PopFontStyle. Kept as a plain pop.
    if (!m_spacingStyles.empty())
        m_spacingStyles.pop_front();
    return 0;
}

// 0x9AF0F0
int CPMLLayer::AppendResourceLine(int kindAndPosition, int ascentField, int widthField, char alignment)
{
    _PMLResList* currentLine = m_lineResourceList.empty() ? 0 : m_lineResourceList.back();

    // Pool-allocate and fill the line-resource record: kind/position, ascent, width, then alignment.
    char* record = (char*)AllocateResourceLine(&g_pmlResListPool);
    *(DWORD*)(record + 0) = (DWORD)kindAndPosition;
    *(DWORD*)(record + 4) = (DWORD)ascentField;
    *(DWORD*)(record + 8) = (DWORD)widthField;
    if (!currentLine || alignment)
        *(record + 12) = alignment;
    else
        *(record + 12) = *((char*)currentLine + 12);   // inherit the previous line's alignment

    m_lineResourceList.push_back((_PMLResList*)record);
    return (int)m_lineResourceList.size();
}

// 0x9ACD80
BYTE CPMLLayer::ClassifyLayoutTagBlock(const __PML_TAG_COMMAND* pTag)
{
    switch (pTag->m_dwTagId)
    {
    case 2:     // sml2
        return 1;
    case 14:    // layer
        return 2;
    case 12:    // td
        return 3;
    }
    return pTag->m_mapAttrs.find(11) == pTag->m_mapAttrs.end() ? 0 : 2;
}
