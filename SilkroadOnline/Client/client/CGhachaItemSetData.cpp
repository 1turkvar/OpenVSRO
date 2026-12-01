#include "CGhachaItemSetData.h"

// Teardown helper for the +0x30 sub-object (0x4EAB10, a free function reached __thiscall with
// ECX = &sub-object). Its owning class is unresolved in G89; declared as a __thiscall function
// pointer because VC8 forbids __thiscall on a free function.
extern void (__thiscall* sub_4EAB10)(void* pField30);

// 0x7444B0
CGhachaItemSetData::CGhachaItemSetData()
{
    // vptr installed by the compiler. The original zeroes the sub-object's field34/38/3C first, then
    // the scalar fields; it deliberately does NOT touch m_sub30.field30. Order preserved.
    m_sub30.field34 = 0;
    m_sub30.field38 = 0;
    m_sub30.field3C = 0;
    m_state04 = 0;
    m_result05 = 0;
    m_token08 = 0;
    m_word0C = 0;
    m_dword10 = 0;
    m_dword14 = 0;
}

// 0x743930
CGhachaItemSetData::~CGhachaItemSetData()
{
    // The original resets the vftable, then tail-calls the sub-object teardown on &m_sub30. The
    // helper's return value is discarded by the scalar deleting destructor.
    sub_4EAB10(&m_sub30);
}
