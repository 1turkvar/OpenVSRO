#pragma once

// IEasyFxEffect (RTTI .?AUIEasyFxEffect@@ -> a struct). Abstract root interface, no base, primary
// vftable 0x00E0F55C with 13 __purecall slots. The object is a bare 4-byte vptr; no data fields proven.
struct IEasyFxEffect
{
    // 0xCA93A0: install the vftable and return this (compiler-emitted base constructor).
    IEasyFxEffect();

    // Slots 0..12 are all __purecall in the original table (0x00E0F55C): unimplemented interface
    // entries whose prototypes the binary does not reveal. Declared pure (in slot order) so the
    // compiler emits __purecall in each of the 13 slots, matching the original vftable byte-for-byte.
    virtual void PureVirtualSlot00() = 0;
    virtual void PureVirtualSlot01() = 0;
    virtual void PureVirtualSlot02() = 0;
    virtual void PureVirtualSlot03() = 0;
    virtual void PureVirtualSlot04() = 0;
    virtual void PureVirtualSlot05() = 0;
    virtual void PureVirtualSlot06() = 0;
    virtual void PureVirtualSlot07() = 0;
    virtual void PureVirtualSlot08() = 0;
    virtual void PureVirtualSlot09() = 0;
    virtual void PureVirtualSlot10() = 0;
    virtual void PureVirtualSlot11() = 0;
    virtual void PureVirtualSlot12() = 0;
};
