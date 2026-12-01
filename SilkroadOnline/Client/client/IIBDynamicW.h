#pragma once

// IIBDynamicW (RTTI .?AVIIBDynamicW@@). Abstract root interface, no base, primary vftable 0x00E0AB88
// with 4 __purecall slots. The object is a bare 4-byte vptr; no data fields proven. The constructor
// and destructor are non-virtual (they do not occupy vtable slots; both only (re)install the vptr).
class IIBDynamicW
{
public:
    // 0xBBDD90: install the vftable and return this.
    IIBDynamicW();
    // 0xBBDDA0: re-install the vftable (non-virtual destructor; no field cleanup, no free).
    ~IIBDynamicW();

    // Slots 0..3 are all __purecall in the original table (0x00E0AB88): unimplemented interface
    // entries, prototypes unknown. Declared pure so the compiler emits __purecall in each slot,
    // matching the original vftable byte-for-byte.
    virtual void PureVirtualSlot0() = 0;
    virtual void PureVirtualSlot1() = 0;
    virtual void PureVirtualSlot2() = 0;
    virtual void PureVirtualSlot3() = 0;
};
