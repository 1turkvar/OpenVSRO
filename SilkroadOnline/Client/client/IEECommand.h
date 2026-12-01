#pragma once

#include <windows.h>

// IEECommand (RTTI .?AVIEECommand@@, vftable 0x00E0ED00, 5 slots). Root interface, no base, vptr only.
// All five slots are trivial: three argument-discarding stubs (each a bare `retn 4`) and two that
// return 0. Concrete easy-effect command classes derive from it. The standalone constructor in the
// binary is dead (no callers); a default constructor installs the vftable, which is all it did.
class IEECommand
{
public:
    IEECommand();

    // 0xC8FC60 (vslot 0): discard one argument. `retn 4`.
    virtual void DiscardArgument0(int);
    // 0xC8FC70 (vslot 1): discard one argument. `retn 4`.
    virtual void DiscardArgument1(int);
    // 0xC8FC80 (vslot 2): return 0. `xor eax,eax; retn`.
    virtual int ReturnZeroPrimary();
    // 0xC8FC90 (vslot 3): return 0. `xor eax,eax; retn`.
    virtual int ReturnZeroSecondary();
    // 0xC8FCA0 (vslot 4): discard one argument. `retn 4`.
    virtual void DiscardArgument4(int);
};

C_ASSERT(sizeof(IEECommand) == 4);   // vptr only; no data member is accessed by any body
