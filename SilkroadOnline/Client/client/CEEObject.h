#pragma once

#include <windows.h>

// CEEObject (RTTI .?AVCEEObject@@, vftable 0x00E0F970, 1 slot). Root class, no base, vptr only. It is
// the base of the easy-effect object hierarchy; its single virtual returns a pointer to a static
// runtime-class descriptor (whose name string is "CEEObject"). The standalone constructor in the binary
// is dead (no callers); a default constructor installs the vftable, which is all it did.
class CEEObject
{
public:
    CEEObject();

    // 0xCC4C50 (vslot 0): return the address of this class's static runtime-class descriptor.
    virtual void* GetRuntimeClass();
};

C_ASSERT(sizeof(CEEObject) == 4);   // vptr only; no data member is accessed by any body
