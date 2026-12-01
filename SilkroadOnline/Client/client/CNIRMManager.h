#pragma once

#include <windows.h>
#include <stddef.h>

// CNIRMManager (RTTI .?AVCNIRMManager@@, vftable 0xE19148). Root class, no base. sizeof==0x34.
// It owns a VC8 list-backed hash container (embedded at +0x04..+0x2B) whose mapped values are a
// two-more-level nested hash/list of resource records. The exact container template spelling is not
// proven by RTTI (G27), so the embedded container is modelled as its proven raw field extents, not an
// invented specialization. The one virtual slot is the scalar deleting destructor.
class CNIRMManager
{
public:
    // 0x48E850: reset the vptr, tear down every owned resource, then destroy the outer hash container
    // storage. Returns this (the original leaves it in EAX via the container-destroy tail call).
    virtual ~CNIRMManager();                                    // vslot 0 is the scalar deleting thunk 0x48E800

public:
    // 0x48E8B0: free every owned resource record across the three nested container levels and reset
    // each level's list/bucket state. Returns this. (Original passes this on the stack and returns it.)
    void* ClearOwnedResources();

public:
    // +0x00 vptr.
    // +0x04..+0x2B: embedded list-backed hash container (allocator byte +0x04, list prefix +0x08,
    // circular list head +0x0C, element count +0x10, bucket-vector prefix +0x14, begin/end/cap
    // +0x18/+0x1C/+0x20 (8-byte stride), hash controls +0x24/+0x28 (reset to 1)). Raw bytes: no RTTI.
    BYTE   m_container[0x28];        // +0x04
    DWORD  m_dw2C;                   // +0x2C  handle/setting, zero in the inline ctor
    BYTE   m_mode;                   // +0x30  mode flag, inline ctor sets 1
    BYTE   m_pad31[3];               // +0x31  uninterpreted tail
};

C_ASSERT(sizeof(CNIRMManager) == 0x34);
C_ASSERT(offsetof(CNIRMManager, m_container) == 0x04);
C_ASSERT(offsetof(CNIRMManager, m_dw2C)      == 0x2C);
C_ASSERT(offsetof(CNIRMManager, m_mode)      == 0x30);
