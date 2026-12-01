#include "CPMLParser.h"
#include "BSLib/PoolAlloc.h"   // CPoolAlloc<false>::Deallocate (the unlocked pool, 0x402AE0)

// List helpers that live in other batches. VC8 forbids __thiscall on a free function, so each
// __thiscall callee is a function pointer of the exact __thiscall type (first parameter is the ECX
// receiver = the list control block). They are unresolved externs in the FAST client_lib.
extern void* (__thiscall* AllocateListHeadNode)(SPMLListCtrl* pList);     // 0x509AF0: allocate the first list head/sentinel node
extern void  (__thiscall* ClearListNodes12)(SPMLListCtrl* pList);        // 0x47E9C0: clear a list, freeing its 12-byte nodes
extern void  (__thiscall* ClearListNodes12B)(SPMLListCtrl* pList);       // 0x9B2740: sibling clear helper (12-byte nodes)
extern void* CreateSecondListSentinel(void);                             // 0x9B3710: create the second list sentinel (no args)

// 0x9B3A30
CPMLParser::CPMLParser()
{
    // vptr installed by the compiler. Original store order preserved. The first factory receives
    // &m_list1 as its receiver and returns the sentinel into m_list1.sentinel.
    m_list1.sentinel = AllocateListHeadNode(&m_list1);
    m_list1.count = 0;
    m_list2.sentinel = CreateSecondListSentinel();
    m_list2.count = 0;
    m_dword1C = 0;
}

// 0x9B2D60
CPMLParser::~CPMLParser()
{
    // Reset the vftable (compiler), then the original clears list1, clears list2 (helper called
    // twice), frees list2's sentinel, clears list1 a second time, and frees list1's sentinel. The
    // redundant repeat clears are preserved exactly.
    m_dword1C = 0;
    ClearListNodes12(&m_list1);
    ClearListNodes12B(&m_list2);
    ClearListNodes12B(&m_list2);
    CPoolAlloc<false>::Deallocate(m_list2.sentinel, 12);
    m_list2.sentinel = 0;
    ClearListNodes12(&m_list1);
    CPoolAlloc<false>::Deallocate(m_list1.sentinel, 12);
    m_list1.sentinel = 0;
}
