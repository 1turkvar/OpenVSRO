#pragma once

#include <windows.h>

// IIBStaticW (RTTI .?AVIIBStaticW@@, type descriptor 0xED8490, vftable 0xE0AB9C). Abstract index-buffer
// interface, no base. The vftable has six slots, all __purecall (0xB436FD) in the binary: six pure
// virtual operations whose signatures are not recovered yet (the concrete CIBStaticW owner batch will
// establish them). The object is a bare vptr; only +0x00 is proven, so the 4-byte size is the vptr-only
// working hypothesis. The constructor and destructor are non-virtual (no destructor slot in the table).
class IIBStaticW
{
public:
    // 0xBBDDB0: install the IIBStaticW vftable and return this (EAX = this).
    IIBStaticW();
    // 0xBBDDC0: reset the IIBStaticW vftable; no cleanup, no free. Non-virtual, EAX left untouched.
    ~IIBStaticW();

    // Slots 0..5: six pure virtual operations (every table entry is __purecall 0xB436FD). Signatures are
    // unknown; declared pure so the compiler emits __purecall in each slot, matching the binary exactly.
    virtual void PureVirtualOperation0() = 0;   // slot 0
    virtual void PureVirtualOperation1() = 0;   // slot 1
    virtual void PureVirtualOperation2() = 0;   // slot 2
    virtual void PureVirtualOperation3() = 0;   // slot 3
    virtual void PureVirtualOperation4() = 0;   // slot 4
    virtual void PureVirtualOperation5() = 0;   // slot 5
};

C_ASSERT(sizeof(IIBStaticW) == 4);
