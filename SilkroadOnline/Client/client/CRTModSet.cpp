#include "CRTModSet.h"

// Deferred callees. CRTModSet drives its modifier instances and list nodes through helpers that live
// in other batches; VC8 forbids __thiscall on a free function, so each __thiscall callee is kept as a
// function pointer of the exact __thiscall type (first parameter is the ECX receiver). They are
// unresolved externs in the FAST client_lib (a .lib with no exe link), resolved when their owners land.

// __thiscall receivers (the list operations pass this+8, the embedded 12-byte list head, as ECX):
extern void* (__thiscall* sub_C7C0B0)(void* pListHead);                              // allocate the self-linked sentinel
extern void* (__thiscall* sub_C799F0)(void* pListHead);                              // detach+free all nodes, keep sentinel
extern void* (__thiscall* sub_C7C0D0)(void* pListHead, void* pNext, void* pPrev, void* pValue); // allocate a 12-byte node
extern void  (__thiscall* sub_C7D3D0)(void* pListHead, int one);                     // list grow-check / size bump

// __cdecl free helpers (caller cleanup):
extern int   sub_C797F0(int nKind, int nDescriptor);   // create a modifier from a descriptor; EAX = modifier or 0
extern int   sub_C7AFE0(void* pModifier);              // release a modifier by its +0x18 type discriminator
extern void* sub_402AE0(void* pBlock, unsigned int nBytes); // sized deallocate; EAX = deallocator residue

extern "C" void __cdecl _invalid_parameter_noinfo(void);

// 0xC7C770
CRTModSet::CRTModSet()
{
    // The vftable store at +0x00 is the compiler-installed vptr. The original also leaves +0x08, +0x14
    // and both string proxy words (+0x1C/+0x38) untouched; they are not zero-filled here either.
    m_pListSentinel = (DWORD*)sub_C7C0B0((char*)this + 8);
    m_nListCount = 0;
    m_str0_len = 0;
    m_str0_cap = 15;
    m_str0_buf[0] = 0;
    m_str1_len = 0;
    m_str1_cap = 15;
    m_str1_buf[0] = 0;
    m_dw18 = 0;
    m_dw04 = 0;
    m_dw54 = 0;
}

// 0xC7BA00
CRTModSet::~CRTModSet()
{
    // The vftable reinstall at entry is the compiler-emitted vptr reset. EAX in the original is the
    // last sized-deallocator residue; a direct destructor call discards it (the scalar deleting thunk
    // sets EAX=this), so it is not reproduced.
    ClearModifiers();
    if (m_str1_cap >= 0x10)
        sub_402AE0(*(void**)m_str1_buf, m_str1_cap + 1);
    m_str1_cap = 15;
    m_str1_len = 0;
    m_str1_buf[0] = 0;
    if (m_str0_cap >= 0x10)
        sub_402AE0(*(void**)m_str0_buf, m_str0_cap + 1);
    m_str0_cap = 15;
    m_str0_len = 0;
    m_str0_buf[0] = 0;
    sub_C799F0((char*)this + 8);
    sub_402AE0(m_pListSentinel, 12);
    m_pListSentinel = 0;
}

// 0xC7B0C0
void* CRTModSet::ClearModifiers()
{
    DWORD* pSentinel = m_pListSentinel;

    // First pass: destroy every modifier instance the list points to, sentinel excluded.
    for (DWORD* pNode = (DWORD*)*pSentinel; pNode != pSentinel; pNode = (DWORD*)*pNode)
    {
        sub_C7AFE0((void*)pNode[2]);
        if (pNode == pSentinel)
            _invalid_parameter_noinfo();
    }

    // Detach the whole chain by re-linking the sentinel to itself, then walk the detached chain.
    DWORD* pNode = (DWORD*)*pSentinel;
    *pSentinel = (DWORD)pSentinel;
    pSentinel[1] = (DWORD)pSentinel;
    bool bEmpty = (pNode == pSentinel);
    m_nListCount = 0;
    if (!bEmpty)
    {
        DWORD* pNext;
        do
        {
            pNext = (DWORD*)*pNode;
            sub_402AE0(pNode, 12);
            pNode = pNext;
        }
        while (pNext != pSentinel);
    }
    return pNode;
}

// 0xC7B1E0
int CRTModSet::RemoveModifierBySourceId(int nSourceId)
{
    DWORD* pNode = (DWORD*)*m_pListSentinel;
    DWORD* pSentinel = m_pListSentinel;
    while (1)
    {
        if (pNode == pSentinel)
            return 0;
        // The nested source dereference is unchecked in the original; a null modifier/source record
        // crashes here. Preserved for fidelity.
        if (*(DWORD*)(*(DWORD*)(pNode[2] + 4) + 4) == (DWORD)nSourceId)
            break;
        if (pNode == pSentinel)
            _invalid_parameter_noinfo();
        pNode = (DWORD*)*pNode;
    }
    if (pNode == pSentinel)
        _invalid_parameter_noinfo();
    sub_C7AFE0((void*)pNode[2]);
    if (pNode != pSentinel || (_invalid_parameter_noinfo(), pNode != pSentinel))
    {
        *(DWORD*)pNode[1] = *pNode;
        *(DWORD*)(*pNode + 4) = pNode[1];
        sub_402AE0(pNode, 12);
        m_nListCount = m_nListCount - 1;
    }
    return 1;
}

// 0xC7E760
void* CRTModSet::CreateAndAttachModifier(int nInitArg0, int nInitArg1, int pDescriptor)
{
    int modifier = sub_C797F0(*(DWORD*)(pDescriptor + 4), pDescriptor);
    void* pModifier = (void*)modifier;
    // The list node copies its value from this slot; the original reuses the descriptor stack slot
    // for it, so the node value is written only after the modifier pointer lands here.
    int nNodeValue = modifier;
    if (!modifier)
        return 0;

    // Modifier virtual initialization slot (+4), thiscall:
    // (modifier, this, nInitArg0, nInitArg1, descriptor, context).
    typedef int (__thiscall* FnInit)(void*, CRTModSet*, int, int, int, DWORD);
    FnInit pfnInit = (FnInit)(*(DWORD*)(*(DWORD*)modifier + 4));
    if (!pfnInit(pModifier, this, nInitArg0, nInitArg1, pDescriptor, m_dw14Context))
    {
        sub_C7AFE0(pModifier);
        return 0;
    }

    DWORD* pSentinel = m_pListSentinel;
    // BUG(CL-0979): the list-node allocation below runs with no local cleanup handler. If it throws,
    // the modifier just created and initialized above is leaked (a false init return releases it, but
    // an allocation exception here does not). Preserved for fidelity.
    DWORD* pNode = (DWORD*)sub_C7C0D0((char*)this + 8, pSentinel, (void*)pSentinel[1], &nNodeValue);
    sub_C7D3D0((char*)this + 8, 1);
    pSentinel[1] = (DWORD)pNode;
    *(DWORD*)pNode[1] = (DWORD)pNode;
    return pModifier;
}
