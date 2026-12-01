#pragma once

// ED_Action (RTTI .?AUED_Action@@ -> a struct). Abstract root interface, no base, primary vftable
// 0x00D81E5C with 2 pure-virtual slots. The object is a bare 4-byte vptr; no data fields are proven.
// Named as a struct to match the AU (struct) RTTI mangling, as the original declares it.
struct ED_Action
{
    // 0x4EE100: install the vftable and return this (the compiler-emitted base constructor; the body
    // is dead as a standalone under the no-callers rule, but derived types call it).
    ED_Action();

    // Slots 0 and 1 are both __purecall in the original table (0x00D81E5C): unimplemented interface
    // entries whose prototypes the binary does not reveal. Declared pure so the compiler emits
    // __purecall in each slot, matching the original vftable byte-for-byte.
    virtual void PureVirtualSlot0() = 0;  // vslot 0
    virtual void PureVirtualSlot1() = 0;  // vslot 1
};
