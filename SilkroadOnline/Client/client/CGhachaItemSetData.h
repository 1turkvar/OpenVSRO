#pragma once

#include <windows.h>
#include <stddef.h>

// CGhachaItemSetData (RTTI .?AVCGhachaItemSetData@@, vftable 0x00DB479C, 1 slot = scalar deleting
// destructor 0x744090). Polymorphic root, no base. Object size 0x40 (the loader allocates 0x40
// before the constructor). The 0x10-byte sub-object at +0x30 is a separately-managed value that the
// destructor tears down through a helper (0x4EAB10); its exact type is not established by G89, so it
// is modelled as four named words. The constructor zeroes only field34/field38/field3C of it, not
// field30 — preserved exactly.
struct SGhachaField30
{
    DWORD field30;   // +0x30  not zeroed by the constructor
    DWORD field34;   // +0x34
    DWORD field38;   // +0x38
    DWORD field3C;   // +0x3C
};

class CGhachaItemSetData
{
public:
    // 0x7444B0: install the vftable and zero the scalar fields + field34/38/3C of the +0x30 sub-object.
    CGhachaItemSetData();
    // 0x743930: reset the vftable, then tail-call the +0x30 sub-object teardown helper.
    virtual ~CGhachaItemSetData();

public:
    BYTE   m_state04;    // +0x04  byte state, zeroed by ctor
    BYTE   m_result05;   // +0x05  byte result/category, zeroed by ctor
    // +0x06..+0x07 padding
    DWORD  m_token08;    // +0x08  integer-token value, zeroed by ctor
    WORD   m_word0C;     // +0x0C  zeroed by ctor
    // +0x0E..+0x0F padding
    DWORD  m_dword10;    // +0x10  zeroed by ctor
    DWORD  m_dword14;    // +0x14  zeroed by ctor
    // +0x18..+0x2F  not initialized by the constructor
    BYTE   m_gap18[0x18];
    SGhachaField30 m_sub30;  // +0x30  torn down by the destructor helper
};

C_ASSERT(sizeof(CGhachaItemSetData) == 0x40);
C_ASSERT(offsetof(CGhachaItemSetData, m_state04)  == 0x04);
C_ASSERT(offsetof(CGhachaItemSetData, m_result05) == 0x05);
C_ASSERT(offsetof(CGhachaItemSetData, m_token08)  == 0x08);
C_ASSERT(offsetof(CGhachaItemSetData, m_word0C)   == 0x0C);
C_ASSERT(offsetof(CGhachaItemSetData, m_dword10)  == 0x10);
C_ASSERT(offsetof(CGhachaItemSetData, m_dword14)  == 0x14);
C_ASSERT(offsetof(CGhachaItemSetData, m_sub30)    == 0x30);
