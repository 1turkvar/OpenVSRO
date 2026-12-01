#pragma once

#include <windows.h>
#include <stddef.h>

// IVertexBuffer (RTTI .?AVIVertexBuffer@@, vftable 0xE0C1DC). Vertex-buffer interface, no base. The
// vftable has 5 slots: 0 = (virtual) scalar deleting destructor, 1 = an empty reserved virtual, 2 =
// InitializeDescriptor, 3..4 = pure virtual operations. The object is 0x18 bytes: the vptr plus five
// dwords the constructor zero-fills; InitializeDescriptor fills three of them. Field meanings beyond
// their fill order are unproven, so they carry offset-based names.
class IVertexBuffer
{
public:
    // 0xC02090: install the vftable and zero the five dwords; return this.
    IVertexBuffer();
    // slot 0: scalar deleting destructor (0xC027D0); ordinary destructor body 0xC02640 resets the vptr
    // only (no field cleanup, no free).
    virtual ~IVertexBuffer();
    // slot 1: empty reserved virtual (nullsub 0xC020B0, bare ret). Preserves EAX.
    virtual void ReservedSlot1();
    // slot 2 (0xC020C0): store a descriptor. Reads *pSource into m_field14, keeps strideOrKind in
    // m_field10, reads *pSecondary into m_field04; the fourth argument is accepted but unused. Returns 1.
    virtual int InitializeDescriptor(const int* pSource, int strideOrKind, const int* pSecondary, int unused);
    // slots 3..4: pure virtual operations (__purecall 0xB436FD); signatures unknown.
    virtual void PureVirtualOperation3() = 0;   // slot 3
    virtual void PureVirtualOperation4() = 0;   // slot 4

public:
    int m_field04;   // +0x04  set from *pSecondary by InitializeDescriptor
    int m_field08;   // +0x08  zeroed by ctor; unused in these seeds
    int m_field0C;   // +0x0C  zeroed by ctor; unused in these seeds
    int m_field10;   // +0x10  strideOrKind
    int m_field14;   // +0x14  set from *pSource by InitializeDescriptor
};

C_ASSERT(sizeof(IVertexBuffer) == 0x18);
C_ASSERT(offsetof(IVertexBuffer, m_field04) == 0x04);
C_ASSERT(offsetof(IVertexBuffer, m_field08) == 0x08);
C_ASSERT(offsetof(IVertexBuffer, m_field0C) == 0x0C);
C_ASSERT(offsetof(IVertexBuffer, m_field10) == 0x10);
C_ASSERT(offsetof(IVertexBuffer, m_field14) == 0x14);
