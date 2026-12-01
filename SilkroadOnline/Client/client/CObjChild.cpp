#include "CObjChild.h"
#include <stddef.h>

// The +0x14 entry list is now a real pooled LList<SLibraryEntry> member (see CObjChild.h), so the
// original's intrusive-list allocate-head (0x5CED50) / clear (0x571540) / copy (0x5D24C0) thunks and the
// checked-iterator diagnostics (0x5722B0 / 0x572860) are gone; the list manages its own nodes. The one
// remaining cross-batch callee is the embedded-node unlink. VC8 forbids __thiscall on a free function,
// so it is kept as a function pointer of the exact __thiscall type (the ECX receiver is the first
// parameter). It is an unresolved extern in the FAST client_lib (a .lib with no exe link) and resolves
// when CGWnd lands.
extern void (__thiscall* CGWnd_UnlinkFromGlobalList)(void* pNode);   // 0xB924B0 (ECX = this+4)

// Metadata globals returned by the accessors. Their real type/owner are unresolved (G31); declared as
// externs so CObjChild asserts no false ownership. 0x0110F824 sits 12 bytes after 0x0110F818, but the
// two are not proven to be a single record.
extern BYTE  g_objChildClassMeta;   // 0x0110F818  class metadata record (slot 0 returns its address)
extern DWORD g_objChildMetaValue;   // 0x0110F824  metadata scalar (slot 1 returns its value)
extern BYTE  g_unk_E08E2C;          // 0x00E08E2C

// 0xB92C90
CObjChild::CObjChild()
{
    // The CObj base ctor runs first (installs the CObj vptr); the compiler then installs the CObjChild
    // vptr, matching the original's single vftable store. m_children self-constructs empty (its control
    // block replaces the original's allocate-head + zero-count). +0x04/+0x08/+0x10 stay uninitialized
    // (exact).
    m_dw0C = 0;
}

// 0xB92B80
CObjChild::~CObjChild()
{
    // The compiler installs the CObjChild vptr at entry and the CObj vptr on the way out (base dtor).
    // Original: when the list is non-empty, clear it and unlink the embedded intrusive node; then an
    // unconditional second clear and a sentinel free. The list teardown (both clears + sentinel free)
    // now lives in the implicit m_children destructor that runs after this body; only the conditional
    // embedded-node unlink stays explicit.
    if (!m_children.empty())
        CGWnd_UnlinkFromGlobalList((char*)this + 4);
}

// 0x5D2890
CObjChild::CObjChild(const CObjChild& src)
    : m_children(src.m_children)   // 0x5D24C0: deep copy-construct the +0x14 entry list
{
    // BUG-adjacent (preserved, not assigned an id): the four dwords +0x04..+0x10 are shallow-copied,
    // so the copy shares the source's intrusive link/head-cell state without rebinding it. If the copy
    // is later unlinked, the original chain can be mutated. G31 cannot prove a reachable fault without
    // the copy-use contract, so no CL id is allocated; the aliasing itself is reproduced faithfully.
    m_nodePrev  = src.m_nodePrev;
    m_nodeNext  = src.m_nodeNext;
    m_dw0C      = src.m_dw0C;
    m_pHeadCell = src.m_pHeadCell;
}

// 0x5D2910 (slot 0)
void* CObjChild::GetClassMetadataAddress()
{
    return &g_objChildClassMeta;
}

// 0x5D2920 (slot 1)
int CObjChild::GetClassMetadataValue()
{
    return (int)g_objChildMetaValue;
}

// 0xB924F0 (slot 3)
void* CObjChild::GetSharedDispatchMetadata()
{
    return &g_unk_E08E2C;
}

// 0x46FDA0 (slot 4)
int CObjChild::ReturnMinusOneForArgument(void* /*arg*/)
{
    return -1;
}

// 0x46FD90 (slot 5, non-SEED)
void CObjChild::IgnoreArgument(void* /*arg*/)
{
}

// 0x46FD80 (slot 6)
int CObjChild::ReturnZeroForArgument(void* /*arg*/)
{
    return 0;
}

// 0xB93290
int CObjChild::DisableFirstMatchingEntry(void* pKey)
{
    if (!pKey)
        return 0;

    // Walk the entry list for the first value whose pKey matches, then clear bit 1 of its byFlags.
    // The original's checked-iterator fault path (BUG(CL-0980): a non-advancing diagnostic that could
    // spin on a malformed list) is subsumed by std::list iteration and no longer reachable.
    for (LList<SLibraryEntry>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it)
    {
        if (it->pKey != pKey)
            continue;                    // key mismatch: keep walking
        it->byFlags &= 0xFD;             // match: clear bit 1
        return 1;
    }
    return 0;                            // reached the end: no match
}

// 0x5D2930 (slot 2): scalar deleting destructor. The compiler emits this thunk from the virtual
// ~CObjChild; it is documented here for the address map. It calls ~CObjChild, frees this via
// MemCacheFree (0xB96130) when flags bit 0 is set, and returns the original this.
