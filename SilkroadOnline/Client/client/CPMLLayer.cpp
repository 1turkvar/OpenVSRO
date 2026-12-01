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
