#include "CPMLLayer.h"

// Deferred callees that live in other (unported) batches. CPMLLayer drives its intrusive style stacks
// and the resource-lookup tree through pooled list/tree/iterator helpers whose owning container classes
// are not yet analysed; VC8 forbids __thiscall on a free function, so each __thiscall helper is kept as
// a function pointer of the exact __thiscall type (first parameter is the ECX receiver). They are
// unresolved externs in the FAST client_lib and resolve when their owners land.

// Font-style stack (+0x2C) list operations. The insert copies a 16-byte value from `value`:
extern void* (__thiscall* sub_9A8BD0)(void* list, DWORD* frontNode, void* frontNext, void* value); // push-front node
extern void  (__thiscall* sub_9A98C0)(void* list, int delta);                                       // adjust element count
extern void* (__thiscall* sub_9AD570)(void* list, void* outIter, void* listAlias, void* frontNode);  // erase-front node
extern int   (__thiscall* sub_9AA3A0)(void* list);                                                   // "cannot dereference" fault

// Spacing/alignment stack (+0x38) list operations. The insert copies an 8-byte value:
extern void* (__thiscall* sub_9A8C20)(void* list, DWORD* frontNode, void* frontNext, void* value);
extern void  (__thiscall* sub_9A9960)(void* list, int delta);
extern void* (__thiscall* sub_9AD5D0)(void* list, void* outIter, void* listAlias, void* frontNode);
extern int   (__thiscall* sub_9AA4A0)(void* list);

// Resource-lookup tree (+0x4C) operations:
extern int   (__thiscall* sub_9AD0D0)(void* tree, int outIter, void* keyResourcePair);  // insert (key,resource)
extern void  (__thiscall* sub_9AD190)(void* tree, void* outIterPair, void* key);         // find -> (owner,node)

// Line-resource list (+0x58) operations and its "cannot dereference" fault:
extern int   (__thiscall* sub_9A9BA0)(void* list);
extern void* (__thiscall* sub_9A8CB0)(void* sentinel, void* prevNext, void* value);  // append node
extern int   (__thiscall* sub_9A9B00)(void* sentinel, int delta);                    // adjust element count
extern int   (__thiscall* sub_9AEBA0)(void* pool);                                   // allocate a _PMLResList record
extern BYTE  dword_EEF010;   // CMemPool<...,CPMLLayer::_PMLResList,100,1> global at 0xEEF010

// Checked-iterator mismatch faults in the resource-find path (no argument at the call site):
extern "C" void sub_9A9A80(void);
extern "C" void sub_9A9A00(void);

// --- 24-byte ordered-tree node shared by the resource-lookup and keyed-child trees: links at
//     +0/+4/+8 (left/parent/right), key +0x0C, value +0x10, color +0x14, nil byte +0x15. ---
struct SPmlTreeNode
{
    SPmlTreeNode* pLeft;     // +0x00
    SPmlTreeNode* pParent;   // +0x04
    SPmlTreeNode* pRight;    // +0x08
    DWORD         key;       // +0x0C
    void*         pValue;    // +0x10
    BYTE          color;     // +0x14
    BYTE          isNil;     // +0x15
    BYTE          pad[2];
};
C_ASSERT(offsetof(SPmlTreeNode, key) == 0x0C);
C_ASSERT(offsetof(SPmlTreeNode, isNil) == 0x15);

// Sentinel / tree-header allocators (library; incoming ECX ignored, node returned in EAX). The two
// tree headers come back with color=1/nil=0 and the constructor flags nil and self-links them.
extern "C" void* sub_9A8AD0(void);   // AllocateFontStyleSentinel    (24-byte node)
extern "C" void* sub_9A8AF0(void);   // AllocateSpacingStyleSentinel (16-byte node)
extern "C" void* sub_9A8DB0(void);   // AllocateResourceTreeHeader
extern "C" void* sub_9A8B10(void);   // AllocateResourceLineSentinel (12-byte node)
extern "C" void* sub_9A8DF0(void);   // AllocateChildTreeHeader
extern "C" void* sub_9A8B30(void);   // AllocateSeparateLayerSentinel(12-byte node)

// 0x9B1150 — construct an empty layer: install the vftable, allocate and self-link the two style-stack
// sentinels, the two ordered-tree headers and the two owned-list sentinels, then zero every scalar.
// (EH rollback funclets on allocation failure are compiler support and are not reconstructed here.)
CPMLLayer::CPMLLayer()
{
    // vftable store is implicit.
    m_fontStyleStack.sentinel    = (DWORD*)sub_9A8AD0();  m_fontStyleStack.count    = 0;
    m_spacingStyleStack.sentinel = (DWORD*)sub_9A8AF0();  m_spacingStyleStack.count = 0;

    SPmlTreeNode* pResHeader = (SPmlTreeNode*)sub_9A8DB0();
    pResHeader->isNil = 1;
    pResHeader->pParent = pResHeader;
    pResHeader->pLeft   = pResHeader;
    pResHeader->pRight  = pResHeader;
    m_resourceLookup.sentinel = (DWORD*)pResHeader;  m_resourceLookup.count = 0;

    m_lineResourceList.sentinel = (DWORD*)sub_9A8B10();  m_lineResourceList.count = 0;

    SPmlTreeNode* pChildHeader = (SPmlTreeNode*)sub_9A8DF0();
    pChildHeader->isNil = 1;
    pChildHeader->pParent = pChildHeader;
    pChildHeader->pLeft   = pChildHeader;
    pChildHeader->pRight  = pChildHeader;
    m_keyedChildLayers.sentinel = (DWORD*)pChildHeader;  m_keyedChildLayers.count = 0;

    m_separateChildList.sentinel = (DWORD*)sub_9A8B30();  m_separateChildList.count = 0;

    m_pWindowContext = 0;
    m_dw08 = 0;
    m_layoutMode = 0;
    m_childFlowFlag = 0;
    m_measuredWidth = 0;
    m_measuredHeight = 0;
    m_childContext = 0;
    m_buildingTable = 0;
    m_pTableData = 0;
    m_originX = 0;
    m_originY = 0;
    m_widthLimit = 0;
    m_finalHeight = 0;
}

// Sized pooled free, and the container/tree teardown helpers the destructor drives (library; __thiscall
// receiver first). The 6-argument tree erasers take the checked-iterator output plus the (owner,node)
// endpoint pairs exactly as the original pushes them.
extern void* sub_402AE0(void* block, unsigned int bytes);                          // 0x402AE0 sized free
extern void (__thiscall* sub_9A8560)(void* self);                                  // clear embedded font-style storage
extern void (__thiscall* sub_9A8570)(void* self);                                  // clear embedded spacing storage
extern void (__thiscall* sub_9A7D60)(void* tree, void* root);                      // destroy resource subtree
extern void (__thiscall* sub_9A7000)(void* list);                                  // free separate-layer nodes
extern void (__thiscall* sub_9A6FC0)(void* list);                                  // free line-resource nodes
extern void (__thiscall* sub_9A6F80)(void* list);                                  // free spacing-style nodes
extern void (__thiscall* sub_9A6F40)(void* list);                                  // free font-style nodes
extern void (__thiscall* sub_9AD670)(void* tree, void* outIter, void* treeA, void* first, void* treeB, void* last);
extern void (__thiscall* sub_9AED10)(void* tree, void* outIter, void* treeA, void* first, void* treeB, void* last);

// 0x9B0A50 — destroy the layer (the scalar deleting thunk 0x9B1260 is compiler-emitted). Tears down the
// keyed/separate child layers and the in-progress resources, destroys the resource and keyed trees and
// the four owned sentinels, then frees them.
CPMLLayer::~CPMLLayer()
{
    // vftable restore is implicit.
    if (m_keyedChildLayers.count)
        ClearKeyedLayers();
    if (m_separateChildList.count)
        ClearSeparateLayers();
    ClearResources();
    sub_9A8560(this);
    sub_9A8570(this);

    // Resource-lookup tree: recursively destroy the value subtree, then re-empty the header.
    SPmlTreeNode* pResSentinel = (SPmlTreeNode*)m_resourceLookup.sentinel;
    sub_9A7D60(&m_resourceLookup, pResSentinel->pParent);
    pResSentinel->pParent = pResSentinel;
    m_resourceLookup.count = 0;
    pResSentinel->pLeft = pResSentinel;
    pResSentinel->pRight = pResSentinel;
    m_childContext = 0;

    // Separate child-layer list: free its 12-byte nodes and sentinel.
    sub_9A7000(&m_separateChildList);
    sub_402AE0(m_separateChildList.sentinel, 12);
    m_separateChildList.sentinel = 0;

    // Keyed child-layer tree: erase every node, then free the 24-byte header.
    SPmlTreeNode* pKeyedSentinel = (SPmlTreeNode*)m_keyedChildLayers.sentinel;
    BYTE keyedIter[12];
    sub_9AD670(&m_keyedChildLayers, keyedIter, &m_keyedChildLayers, pKeyedSentinel->pLeft,
               &m_keyedChildLayers, pKeyedSentinel);
    sub_402AE0(m_keyedChildLayers.sentinel, 24);
    m_keyedChildLayers.sentinel = 0;
    m_keyedChildLayers.count = 0;

    // Line-resource list: free its 12-byte nodes and sentinel.
    sub_9A6FC0(&m_lineResourceList);
    sub_402AE0(m_lineResourceList.sentinel, 12);
    m_lineResourceList.sentinel = 0;

    // Resource-lookup tree header: erase (now empty), then free the 24-byte header.
    SPmlTreeNode* pResSentinel2 = (SPmlTreeNode*)m_resourceLookup.sentinel;
    BYTE resIter[12];
    sub_9AED10(&m_resourceLookup, resIter, &m_resourceLookup, pResSentinel2->pLeft,
               &m_resourceLookup, pResSentinel2);
    sub_402AE0(m_resourceLookup.sentinel, 24);
    m_resourceLookup.sentinel = 0;
    m_resourceLookup.count = 0;

    // Spacing-style stack: free its 16-byte nodes and sentinel.
    sub_9A6F80(&m_spacingStyleStack);
    sub_402AE0(m_spacingStyleStack.sentinel, 16);
    m_spacingStyleStack.sentinel = 0;

    // Font-style stack: free its 24-byte nodes and sentinel.
    sub_9A6F40(&m_fontStyleStack);
    sub_402AE0(m_fontStyleStack.sentinel, 24);
    m_fontStyleStack.sentinel = 0;
}

// 0x9ADF00
int CPMLLayer::GetCurrentResourceLine()
{
    if (!m_lineResourceList.count)
        return 0;
    DWORD* back = (DWORD*)m_lineResourceList.sentinel[1];   // sentinel->prev = back node
    if (back == (DWORD*)m_lineResourceList.sentinel)
        return sub_9A9BA0(this);                            // empty-but-nonzero-count fault (tail)
    return (int)back[2];                                    // node value at +8
}

// 0x9AE970
void* CPMLLayer::PushFontStyle(int styleWord0, int styleWord1, int styleWord2, int styleWord3)
{
    DWORD* sentinel = m_fontStyleStack.sentinel;
    DWORD* front = (DWORD*)sentinel[0];
    DWORD* node = (DWORD*)sub_9A8BD0(&m_fontStyleStack, front, (void*)front[1], &styleWord0);
    sub_9A98C0(&m_fontStyleStack, 1);
    front[1] = (DWORD)node;
    DWORD* value = (DWORD*)node[1];
    value[0] = (DWORD)node;
    return value;
}

// 0x9AE9B0
int CPMLLayer::GetCurrentFontStyle()
{
    if (!m_fontStyleStack.count)
        return 0;
    DWORD* node = (DWORD*)*m_fontStyleStack.sentinel;
    if (node == (DWORD*)m_fontStyleStack.sentinel)
        return sub_9AA3A0(this);
    return (int)node + 8;
}

// 0x9AE9D0
void* CPMLLayer::PushSpacingStyle(int spacingWord0, int spacingWord1)
{
    DWORD* sentinel = m_spacingStyleStack.sentinel;
    DWORD* front = (DWORD*)sentinel[0];
    DWORD* node = (DWORD*)sub_9A8C20(&m_spacingStyleStack, front, (void*)front[1], &spacingWord0);
    sub_9A9960(&m_spacingStyleStack, 1);
    front[1] = (DWORD)node;
    DWORD* value = (DWORD*)node[1];
    value[0] = (DWORD)node;
    return value;
}

// 0x9AEA10
int CPMLLayer::GetCurrentSpacingStyle()
{
    if (!m_spacingStyleStack.count)
        return 0;
    DWORD* node = (DWORD*)*m_spacingStyleStack.sentinel;
    if (node == (DWORD*)m_spacingStyleStack.sentinel)
        return sub_9AA4A0(this);
    return (int)node + 8;
}

// 0x9AEA30
int CPMLLayer::AddResourceLookup(unsigned int key, unsigned int resource)
{
    unsigned int keyResourcePair[2];
    BYTE iterScratch[12];
    keyResourcePair[0] = key;
    keyResourcePair[1] = resource;
    return sub_9AD0D0(&m_resourceLookup, (int)iterScratch, keyResourcePair);
}

// 0x9AEA60
int CPMLLayer::FindResource(int key)
{
    DWORD* iter[2];   // [0] = owning container, [1] = found node; both written by the tree find
    sub_9AD190(&m_resourceLookup, iter, &key);
    if (!iter[0] || iter[0] != (DWORD*)&m_resourceLookup)
        sub_9A9A80();
    if (iter[1] == (DWORD*)m_resourceLookup.sentinel)
        return 0;
    if (iter[1] == (DWORD*)((DWORD*)iter[0])[1])
        sub_9A9A00();
    int resource = (int)((DWORD*)iter[1])[4];   // node+0x10
    if (!resource)
        return 0;
    return resource;
}

// 0x9AF8D0
void* CPMLLayer::FinalizeLayout()
{
    if (m_widthLimit == 0x7FFFFFFF)
        m_widthLimit = m_measuredWidth;
    bool subtractLastSpacing = (m_layoutMode == 3);
    m_finalHeight = m_measuredHeight;
    if (subtractLastSpacing)
        m_finalHeight -= *(DWORD*)(GetCurrentResourceLine() + 8);
    return ApplyLineAlignment();
}

// 0x9AF910
void* CPMLLayer::PopFontStyle()
{
    void* result;   // BUG(CL-0983): on the empty-stack path this is returned uninitialized (the branch
                    // below never runs), so the caller receives a garbage pointer. Preserved for fidelity.
    int iterScratch;
    if (m_fontStyleStack.count)
        return sub_9AD570(&m_fontStyleStack, &iterScratch, &m_fontStyleStack,
                          (void*)*(DWORD*)m_fontStyleStack.sentinel);
    return result;
}

// 0x9AF940
void* CPMLLayer::PopSpacingStyle()
{
    void* result;   // BUG(CL-0983): same uninitialized-return on the empty-stack path. Preserved.
    int iterScratch;
    if (m_spacingStyleStack.count)
        return sub_9AD5D0(&m_spacingStyleStack, &iterScratch, &m_spacingStyleStack,
                          (void*)*(DWORD*)m_spacingStyleStack.sentinel);
    return result;
}

// 0x9AF0F0
int CPMLLayer::AppendResourceLine(int kindAndPosition, int ascentField, int widthField, char alignment)
{
    int currentLine = 0;
    if (m_lineResourceList.count)
    {
        DWORD* back = (DWORD*)m_lineResourceList.sentinel[1];
        if (back == (DWORD*)m_lineResourceList.sentinel)
            sub_9A9BA0(this);
        currentLine = (int)back[2];   // back node value at +8
    }

    int record = sub_9AEBA0(&dword_EEF010);
    *(DWORD*)record = kindAndPosition;
    *(DWORD*)(record + 4) = ascentField;
    *(DWORD*)(record + 8) = widthField;
    int nodeValueCell = record;       // the list node copies its value from this slot
    if (!currentLine || alignment)
        *(BYTE*)(record + 12) = alignment;
    else
        *(BYTE*)(record + 12) = *(BYTE*)(currentLine + 12);   // inherit the previous line's alignment

    DWORD* sentinel = m_lineResourceList.sentinel;
    DWORD* node = (DWORD*)sub_9A8CB0(sentinel, (void*)sentinel[1], &nodeValueCell);
    int result = sub_9A9B00(sentinel, 1);
    sentinel[1] = (DWORD)node;
    *(DWORD*)node[1] = (DWORD)node;
    return result;
}
