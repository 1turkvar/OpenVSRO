#include "CObjChild.h"
#include <stddef.h>

// Deferred callees. CObjChild drives its embedded node and its +0x14 list through helpers that live in
// other batches; VC8 forbids __thiscall on a free function, so each __thiscall callee is kept as a
// function pointer of the exact __thiscall type (first parameter is the ECX receiver). These are
// unresolved externs in the FAST client_lib (a .lib with no exe link), resolved when their owners land.

extern void* sub_5CED50();                                  // allocate the self-linked list sentinel; EAX = head
extern void  (__thiscall* sub_571540)(void* pList);         // clear the list nodes (ECX = the +0x14 list)
extern void  (__thiscall* sub_B924B0)(void* pNode);         // unlink the embedded node (ECX = this+4)
extern void* (__thiscall* sub_5D24C0)(void* pDestList, void* pSrcList); // copy-construct the +0x14 list
extern void* sub_402AE0(void* pBlock, unsigned int nBytes); // sized deallocate; EAX = deallocator residue
extern void  sub_B96130(void* p);                           // MemCacheFree (BSLib pooled operator delete)
extern void  sub_5722B0();                                  // checked-iterator diagnostic (error path)
extern void  sub_572860();                                  // checked-iterator diagnostic (error path)

// Metadata globals returned by the accessors. Their real type/owner are unresolved (G31); declared as
// externs so CObjChild asserts no false ownership. 0x0110F824 sits 12 bytes after 0x0110F818, but the
// two are not proven to be a single record.
extern BYTE  g_dword_110F818;   // 0x0110F818
extern DWORD g_dword_110F824;   // 0x0110F824
extern BYTE  g_unk_E08E2C;      // 0x00E08E2C

// 0xB92C90
CObjChild::CObjChild()
{
    // The CObj base ctor runs first (installs the CObj vptr); the compiler then installs the CObjChild
    // vptr, matching the original's single vftable store. The original writes no field at +0x04/+0x08/
    // +0x10 nor the +0x14 control word; they are left uninitialized here too (exact).
    m_pListHead = sub_5CED50();
    m_nListCount = 0;
    m_dw0C = 0;
}

// 0xB92B80
CObjChild::~CObjChild()
{
    // The compiler installs the CObjChild vptr at entry and the CObj vptr on the way out (base dtor).
    // EAX in the original is the sized-deallocator residue; a direct destructor call discards it.
    if (m_nListCount != 0)
    {
        sub_571540((char*)this + 0x14);
        sub_B924B0((char*)this + 4);
    }
    sub_571540((char*)this + 0x14);   // unconditional second clear (exact; the original calls it twice)
    sub_402AE0(m_pListHead, 0x1C);
    m_pListHead = 0;
}

// 0x5D2890
CObjChild::CObjChild(const CObjChild& src)
{
    // BUG-adjacent (preserved, not assigned an id): the four dwords +0x04..+0x10 are shallow-copied,
    // so the copy shares the source's intrusive link/head-cell state without rebinding it. If the copy
    // is later unlinked, the original chain can be mutated. G31 cannot prove a reachable fault without
    // the copy-use contract, so no CL id is allocated; the aliasing itself is reproduced faithfully.
    m_nodePrev  = src.m_nodePrev;
    m_nodeNext  = src.m_nodeNext;
    m_dw0C      = src.m_dw0C;
    m_pHeadCell = src.m_pHeadCell;
    sub_5D24C0((char*)this + 0x14, (char*)&src + 0x14);
}

// 0x5D2910 (slot 0)
void* CObjChild::GetClassMetadataAddress()
{
    return &g_dword_110F818;
}

// 0x5D2920 (slot 1)
int CObjChild::GetClassMetadataValue()
{
    return (int)g_dword_110F824;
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

    // Mirrors the original walk of the +0x14 list. pEnd is the sentinel head read from +0x18; pNode
    // starts at the same head and advances by its next link each turn. The original's `cmp ecx,ecx`
    // (always equal) makes one asm branch dead, so it is not reproduced; the live branches are.
    void* pNode = m_pListHead;
    for (;;)
    {
        void* pEnd = m_pListHead;        // edx = [ecx+4] (the +0x18 sentinel), reloaded each turn
        pNode = *(void**)pNode;          // eax = [eax]
        if (pNode == pEnd)
            return 0;                    // reached the sentinel: no match
        if (pNode == m_pListHead)        // checked-iterator fault path (debug diagnostics)
        {
            // BUG(CL-0980): the diagnostic helpers do not advance pNode or alter the result, so a
            // malformed list that keeps re-entering this path spins without terminating. Preserved.
            sub_572860();
            sub_5722B0();
        }
        if (*(void**)((char*)pNode + 8) != pKey)
            continue;                    // key mismatch: keep walking
        *((unsigned char*)pNode + 0x18) &= 0xFD;  // match: clear bit 1
        return 1;
    }
}

// 0x5D2930 (slot 2): scalar deleting destructor. The compiler emits this thunk from the virtual
// ~CObjChild; it is documented here for the address map. It calls ~CObjChild, frees this via
// MemCacheFree (0xB96130) when flags bit 0 is set, and returns the original this.
