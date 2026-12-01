#pragma once

// IEESaveArchive (RTTI .?AVIEESaveArchive@@). Abstract root interface, no base, primary vftable
// 0x00E0FB98 with a single __purecall slot. The object is a bare 4-byte vptr; no data fields proven.
class IEESaveArchive
{
public:
    // 0xCC4050: install the vftable and return this (constructor-like vptr initialization; the
    // constructor/destructor distinction is not recoverable from the nine-byte body).
    IEESaveArchive();

    // Slot 0 is __purecall in the original table (0x00E0FB98): the sole interface entry, prototype
    // unknown. Declared pure so the compiler emits __purecall, matching the original vftable exactly.
    virtual void SaveSlot0() = 0;  // vslot 0
};
