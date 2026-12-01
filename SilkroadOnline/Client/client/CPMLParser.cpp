#include "CPMLParser.h"

// List helpers that live in other batches. VC8 forbids __thiscall on a free function, so each
// __thiscall callee is a function pointer of the exact __thiscall type (first parameter is the ECX
// receiver = the list control block). They are unresolved externs in the FAST client_lib.
extern void* (__thiscall* sub_509AF0)(SPMLListCtrl* pList);   // 0x509AF0: create the first list sentinel
extern void  (__thiscall* sub_47E9C0)(SPMLListCtrl* pList);   // 0x47E9C0: clear a list (release its nodes)
extern void  (__thiscall* sub_9B2740)(SPMLListCtrl* pList);   // 0x9B2740: list clear helper
extern void* sub_9B3710(void);                                // 0x9B3710: create the second list sentinel (no args)
extern void* sub_402AE0(void* pBlock, unsigned int nBytes);   // 0x402AE0: CPoolAlloc::Deallocate (sized pool free)

// 0x9B3A30
CPMLParser::CPMLParser()
{
    // vptr installed by the compiler. Original store order preserved. The first factory receives
    // &m_list1 as its receiver and returns the sentinel into m_list1.sentinel.
    m_list1.sentinel = sub_509AF0(&m_list1);
    m_list1.count = 0;
    m_list2.sentinel = sub_9B3710();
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
    sub_47E9C0(&m_list1);
    sub_9B2740(&m_list2);
    sub_9B2740(&m_list2);
    sub_402AE0(m_list2.sentinel, 12);
    m_list2.sentinel = 0;
    sub_47E9C0(&m_list1);
    sub_402AE0(m_list1.sentinel, 12);
    m_list1.sentinel = 0;
}
