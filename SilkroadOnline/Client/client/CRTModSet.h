#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LList : the client's pooled (allocator_nonthread) std::list

// CRTModSet (RTTI .?AVCRTModSet@@, vftable 0xE0E694). Root class, no base. It owns a circular,
// sentinel-terminated list of render-modifier instances (CRTModMtrl, CRTModTexAni, ...) and two
// 28-byte VC8 narrow strings. The modifier instances live in per-type global CMemPool<...> pools;
// CRTModSet only links/unlinks and drives their creation/release through the free dispatch helpers
// 0xC797F0 (create-by-descriptor) and 0xC7AFE0 (release-by-type), which are foreign and not part of
// this class. G22: 6 real members out of 80 obj-range seeds; the rest are library/foreign/dead.
//
// Object size is the 0x58 candidate: the constructor's last store is a DWORD at +0x54 and the two
// strings end at +0x54, so 0x58 is the natural size. G22 could not prove the exact pool stride, so
// the sizeof assert below is the working hypothesis, not a pool-confirmed size.
class CRTModSet
{
public:
    // 0xC7C770: install vftable, construct the empty modifier list (its control block replaces the
    // original's allocate-sentinel + zero-count), init both strings to the empty small-string state, and
    // zero +0x04/+0x18/+0x54. +0x14 and the string proxy words are deliberately left untouched (the
    // original does not zero-fill them).
    CRTModSet();

    // 0xC7BA00: reinstall vftable, clear owned modifiers, free each string's heap buffer when its
    // capacity is >= 0x10, reset both strings to empty. The list node + sentinel teardown now runs in
    // the implicit m_modifiers destructor. EAX is the last sized-deallocator residue (not normalized).
    virtual ~CRTModSet();   // vftable slot 0 is the scalar deleting destructor 0xC7C350

    // 0xC7B0C0: release every modifier in the list through the type dispatcher, then empty the list.
    // Returns the retained sentinel in the original (incidental; callers ignore it).
    void* ClearModifiers();

    // 0xC7B1E0: find the first modifier whose source record's +4 word equals nSourceId, release it,
    // unlink and free its node, and decrement the count. Returns 1 if one was removed, else 0.
    int RemoveModifierBySourceId(int nSourceId);

    // 0xC7E760: create a modifier from the descriptor, run its virtual initialization slot (+4) with
    // the five arguments (modifier, this, nInitArg0, nInitArg1, descriptor, this->+0x14 context); on
    // failure release it and return 0, on success append a new list node and return the modifier.
    void* CreateAndAttachModifier(int nInitArg0, int nInitArg1, int pDescriptor);

public:
    // Exact byte layout (see G22). The hidden polymorphic vptr occupies +0x00 (the original installs
    // it explicitly; the compiler does the same here), so the first declared member is at +0x04. The
    // two names are the pooled LString (0x1C-byte VC2005 layout); their inlined construct/free/reset is
    // re-inlined by the compiler.
    DWORD  m_dw04;              // +0x04  scalar, zeroed by ctor
    // +0x08  owned modifier list. std::list over std::allocator_nonthread: under _SECURE_SCL=1 its
    // control block is 12 bytes (proxy + head + size), filling +0x08..+0x13 exactly as the original's
    // circular sentinel list (pad / sentinel / count) did. Each node holds a modifier instance pointer
    // (CRTModMtrl*, CRTModTexAni*, ...) at node+8; the node is 8-byte links + the 4-byte value = 12 bytes.
    LList<void*>::Type m_modifiers;
    DWORD  m_dw14Context;       // +0x14  context passed to a modifier's init slot (ctor leaves it untouched)
    DWORD  m_dw18;             // +0x18  scalar, zeroed by ctor
    LString m_str0;             // +0x1C  pooled narrow string (proxy +0x1C, buffer +0x20); proxy untouched by ctor
    LString m_str1;             // +0x38  pooled narrow string (proxy +0x38, buffer +0x3C); proxy untouched by ctor
    DWORD  m_dw54;             // +0x54  scalar, zeroed by ctor
};

C_ASSERT(sizeof(CRTModSet) == 0x58);
C_ASSERT(offsetof(CRTModSet, m_dw04)          == 0x04);
C_ASSERT(offsetof(CRTModSet, m_modifiers)     == 0x08);
C_ASSERT(offsetof(CRTModSet, m_dw14Context)   == 0x14);
C_ASSERT(offsetof(CRTModSet, m_str0)          == 0x1C);
C_ASSERT(offsetof(CRTModSet, m_str1)          == 0x38);
C_ASSERT(offsetof(CRTModSet, m_dw54)          == 0x54);
