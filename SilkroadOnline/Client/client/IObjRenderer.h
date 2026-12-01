#pragma once

#include <windows.h>

// IObjRenderer (RTTI .?AVIObjRenderer@@, type descriptor 0xED8FCC, vftable 0xE0D8A4). Abstract object
// renderer interface, no base. The vftable has 36 slots: slot 0 is the (virtual) scalar deleting
// destructor, slots 1..35 are pure virtual operations (every entry is __purecall 0xB436FD) whose
// signatures are not recovered yet (the concrete CObjRenderer / CObjRendererVS owners establish them).
// The object is a bare vptr; only +0x00 is proven, so 4 bytes is the vptr-only working hypothesis.
class IObjRenderer
{
public:
    // 0xC40FD0: install the IObjRenderer vftable. Dead in the binary (no callers); provided so the
    // interface is constructible by derived classes — the compiler emits the same vptr install.
    IObjRenderer();
    // slot 0: scalar deleting destructor (0xC41380); the ordinary destructor body is 0xC41370 and only
    // restores the vptr (no cleanup). Virtual so slot 0 holds the deleting-destructor thunk.
    virtual ~IObjRenderer();

    // Slots 1..35: 35 pure virtual operations (each table entry is __purecall 0xB436FD). Signatures
    // unknown; pure so the compiler emits __purecall in each slot, matching the binary.
    virtual void PureVirtualOperation01() = 0; virtual void PureVirtualOperation02() = 0;
    virtual void PureVirtualOperation03() = 0; virtual void PureVirtualOperation04() = 0;
    virtual void PureVirtualOperation05() = 0; virtual void PureVirtualOperation06() = 0;
    virtual void PureVirtualOperation07() = 0; virtual void PureVirtualOperation08() = 0;
    virtual void PureVirtualOperation09() = 0; virtual void PureVirtualOperation10() = 0;
    virtual void PureVirtualOperation11() = 0; virtual void PureVirtualOperation12() = 0;
    virtual void PureVirtualOperation13() = 0; virtual void PureVirtualOperation14() = 0;
    virtual void PureVirtualOperation15() = 0; virtual void PureVirtualOperation16() = 0;
    virtual void PureVirtualOperation17() = 0; virtual void PureVirtualOperation18() = 0;
    virtual void PureVirtualOperation19() = 0; virtual void PureVirtualOperation20() = 0;
    virtual void PureVirtualOperation21() = 0; virtual void PureVirtualOperation22() = 0;
    virtual void PureVirtualOperation23() = 0; virtual void PureVirtualOperation24() = 0;
    virtual void PureVirtualOperation25() = 0; virtual void PureVirtualOperation26() = 0;
    virtual void PureVirtualOperation27() = 0; virtual void PureVirtualOperation28() = 0;
    virtual void PureVirtualOperation29() = 0; virtual void PureVirtualOperation30() = 0;
    virtual void PureVirtualOperation31() = 0; virtual void PureVirtualOperation32() = 0;
    virtual void PureVirtualOperation33() = 0; virtual void PureVirtualOperation34() = 0;
    virtual void PureVirtualOperation35() = 0;
};

C_ASSERT(sizeof(IObjRenderer) == 4);
