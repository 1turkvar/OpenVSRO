#include "CGhachaItemSetData.h"

// Teardown helper for the +0x30 sub-object (0x4EAB10, lib:stl std::vector destroy reached __thiscall
// with ECX = &sub-object). The vector's element type is not established by G89, so m_sub30 stays the
// typed SGhachaField30 struct in the header rather than an invented LVector<T>. VC8 forbids __thiscall
// on a free function, so the helper is a __thiscall function pointer.
extern void (__thiscall* DestroyVector28)(void* pField30);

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
    DestroyVector28(&m_sub30);
}
