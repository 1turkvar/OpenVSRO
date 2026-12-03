#pragma once

#include "CEEObject.h"

// CEFController (RTTI .?AVCEFController@@, vftable 0x00E0F978, 2 slots). Abstract base of the easy-effect
// controller hierarchy (the CEFC* effect controllers derive from it); it adds NO data members over CEEObject
// (vptr only, sizeof 4). It overrides GetRuntimeClass to return its own static runtime-class descriptor and
// declares a virtual destructor; that declaration appends the scalar-deleting-dtor slot at vslot 1
// (CEEObject has GetRuntimeClass at vslot 0 and NO dtor slot, so the dtor lands at vslot 1, matching the
// binary vftable order: slot0 GetRuntimeClass override, slot1 compiler-generated scalar-deleting dtor).
//
// NOT members of this class (listed by address only; ported elsewhere): 0xCA67F0 = CEESourceList::AddSource,
// 0xCBE4F0 = free function ResolveCommandData (foreign). Neither is reproduced here.
class CEFController : public CEEObject
{
public:
    // 0xCBA460: installs the vftable only (empty body).
    CEFController();

    // 0xCB9290 destructor body (empty teardown); the compiler emits the 0xCBA470 scalar-deleting
    // destructor at vslot 1 (new slot) from this declaration.
    virtual ~CEFController();

    // 0xCB9270 (vslot 0): override returning the address of CEFController's static runtime-class descriptor.
    virtual void* GetRuntimeClass();
};

C_ASSERT(sizeof(CEFController) == 4);   // vptr only; no own data member (own members start at +4, none)
