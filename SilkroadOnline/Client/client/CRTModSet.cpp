#include "CRTModSet.h"

// The modifier list is now a real pooled LList<void*> member (see CRTModSet.h), so the original's
// intrusive-list sentinel-allocate (0xC7C0B0) / clear (0xC799F0) / node-allocate (0xC7C0D0) /
// size-bump (0xC7D3D0) thunks and the checked-iterator guards (_invalid_parameter_noinfo) are gone; the
// list manages its own nodes. The remaining callees are the free modifier create/release helpers and
// the sized deallocator used for the hand-managed strings (all `free` in the coverage index).
extern int   CreateModifierForDescriptor(int nKind, int nDescriptor); // 0xC797F0; EAX = modifier or 0
extern int   ReleaseModifierByType(void* pModifier);                  // 0xC7AFE0; release by +0x18 type tag
extern void* CPoolAlloc_Deallocate(void* pBlock, unsigned int nBytes); // 0x402AE0 CPoolAlloc::Deallocate; EAX = residue

// 0xC7C770
CRTModSet::CRTModSet()
{
    // The vftable store at +0x00 is the compiler-installed vptr. m_modifiers self-constructs empty (its
    // control block replaces the original's sentinel allocate + zero count). The original also leaves
    // +0x14 and both string proxy words (+0x1C/+0x38) untouched; they are not zero-filled here either.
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
        CPoolAlloc_Deallocate(*(void**)m_str1_buf, m_str1_cap + 1);
    m_str1_cap = 15;
    m_str1_len = 0;
    m_str1_buf[0] = 0;
    if (m_str0_cap >= 0x10)
        CPoolAlloc_Deallocate(*(void**)m_str0_buf, m_str0_cap + 1);
    m_str0_cap = 15;
    m_str0_len = 0;
    m_str0_buf[0] = 0;
    // ClearModifiers already emptied the list; the sentinel/node teardown runs in the implicit
    // m_modifiers destructor after this body (the original's detach-all + sentinel free).
}

// 0xC7B0C0
void* CRTModSet::ClearModifiers()
{
    // Release every modifier instance the list owns through the type dispatcher, then empty the list
    // (node teardown is std::list's). The original's detach-and-free second pass and its checked-iterator
    // guards collapse into clear().
    for (LList<void*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
        ReleaseModifierByType(*it);
    m_modifiers.clear();
    return 0;   // original returned the retained sentinel in EAX; callers ignore it
}

// 0xC7B1E0
int CRTModSet::RemoveModifierBySourceId(int nSourceId)
{
    // Find the first modifier whose source record's +4 word equals nSourceId, release it and drop its
    // node. The nested source dereference is unchecked in the original; a null modifier/source record
    // crashes here. Preserved for fidelity. The checked-iterator guards collapse into std::list.
    for (LList<void*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
    {
        DWORD modifier = (DWORD)*it;
        if (*(DWORD*)(*(DWORD*)(modifier + 4) + 4) != (DWORD)nSourceId)
            continue;
        ReleaseModifierByType(*it);
        m_modifiers.erase(it);   // unlink + free the node, decrement the size
        return 1;
    }
    return 0;
}

// 0xC7E760
void* CRTModSet::CreateAndAttachModifier(int nInitArg0, int nInitArg1, int pDescriptor)
{
    int modifier = CreateModifierForDescriptor(*(DWORD*)(pDescriptor + 4), pDescriptor);
    void* pModifier = (void*)modifier;
    if (!modifier)
        return 0;

    // Modifier virtual initialization slot (+4), thiscall:
    // (modifier, this, nInitArg0, nInitArg1, descriptor, context).
    typedef int (__thiscall* FnInit)(void*, CRTModSet*, int, int, int, DWORD);
    FnInit pfnInit = (FnInit)(*(DWORD*)(*(DWORD*)modifier + 4));
    if (!pfnInit(pModifier, this, nInitArg0, nInitArg1, pDescriptor, m_dw14Context))
    {
        ReleaseModifierByType(pModifier);
        return 0;
    }

    // BUG(CL-0979): the node append below runs with no local cleanup handler. If it throws, the modifier
    // just created and initialized above is leaked (a false init return releases it, but an allocation
    // exception here does not). Preserved for fidelity. push_back links the node at the tail, exactly
    // where the original inserted it before the sentinel.
    m_modifiers.push_back(pModifier);
    return pModifier;
}
