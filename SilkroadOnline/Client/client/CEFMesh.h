#pragma once

#include <windows.h>
#include <stddef.h>

// CEFMesh (RTTI .?AVCEFMesh@@, vftable 0x00E0F664, 1 slot = scalar deleting destructor 0xCAF790).
// Polymorphic root, no base. Object size 0x14 (the caller at 0xCB1D9D allocates 0x14 before the
// constructor). It owns two separately heap-allocated buffers at +0x04 and +0x0C which the
// destructor frees through the CRT free thunk; the two 16-bit counts at +0x08 and +0x10 describe
// them. The exact buffer element types are not established by G88, so the pointers are void*.
class CEFMesh
{
public:
    // 0xCAF680: install the vftable and zero both buffer pointers and both counts.
    CEFMesh();
    // 0xCAF6A0: reset the vftable, then free the +0x04 buffer and the +0x0C buffer if non-null
    // (scalar deleting destructor at vtable slot 0 is 0xCAF790).
    virtual ~CEFMesh();

public:
    void*  m_pBuffer04;   // +0x04  heap buffer, freed in the destructor
    WORD   m_count08;     // +0x08  count for the +0x04 buffer
    // +0x0A..+0x0B padding
    void*  m_pBuffer0C;   // +0x0C  heap buffer, freed in the destructor
    WORD   m_count10;     // +0x10  count for the +0x0C buffer
    // +0x12..+0x13 padding
};

C_ASSERT(sizeof(CEFMesh) == 0x14);
C_ASSERT(offsetof(CEFMesh, m_pBuffer04) == 0x04);
C_ASSERT(offsetof(CEFMesh, m_count08)   == 0x08);
C_ASSERT(offsetof(CEFMesh, m_pBuffer0C) == 0x0C);
C_ASSERT(offsetof(CEFMesh, m_count10)   == 0x10);
