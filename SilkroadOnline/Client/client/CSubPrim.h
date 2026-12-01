#pragma once

#include <windows.h>
#include <stddef.h>

// CSubPrim (RTTI .?AVCSubPrim@@, vftable 0xE0AE40, 4 slots). Abstract polymorphic root, no base.
// Base of CPrimMtrl / CPrimNode (their own batches). Minimum proven extent 0x0C; exact sizeof is
// unproven (no allocation seen), so only the proven field offsets are asserted.
class CSubPrim
{
public:
    // 0xBC4960: install the vftable, zero +0x08, then store 0x0001FFFF at +0x04. Returns this.
    CSubPrim();

    // 0xBC4980 (slot 0 scalar deleting destructor 0xBC4F10): the ordinary destructor only reinstalls
    // the vftable; it leaves both scalar fields unchanged. The compiler-emitted scalar deleting thunk
    // frees this through j__free (0xB42C7C) when its flags bit 0 is set and returns the original this.
    virtual ~CSubPrim();

    // slots 1,2 (0xB436FD __purecall): two distinct abstract virtuals; original signatures unknown.
    virtual void SubPrimVFunc1() = 0;
    virtual void SubPrimVFunc2() = 0;

    // slot 3 (0xBC4950): a bare `ret` no-op; leaves EAX untouched. Source signature unresolved.
    virtual void OnNoOp();

public:
    int m_field04;  // +0x04  initialized to 0x0001FFFF; meaning/signedness unresolved
    int m_field08;  // +0x08  initialized to 0; integer-vs-pointer unresolved
};

C_ASSERT(offsetof(CSubPrim, m_field04) == 0x04);
C_ASSERT(offsetof(CSubPrim, m_field08) == 0x08);
