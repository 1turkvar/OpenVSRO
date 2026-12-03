#include "CEFController.h"

// The static runtime-class descriptor for CEFController (data at 0x00E0F8AC; its first word points at the
// name string "CEFController"). It is a separate .rdata object owned by the easy-effect runtime-class
// machinery, not a CEFController member; declared here so GetRuntimeClass can return its address. Modeled
// exactly like CEEObject's g_CEEObjectRuntimeClass (0x00E0FBC0).
extern char* g_CEFControllerRuntimeClass;   // 0x00E0F8AC CEFController runtime-class descriptor

// 0xCBA460: installs the vftable only; empty body (no own members, base CEEObject ctor is trivial/dead).
CEFController::CEFController()
{
}

// 0xCB9290: destructor body installs the vftable and performs no teardown; empty (no own members, base
// dtor trivial/dead). The compiler generates the 0xCBA470 scalar-deleting destructor (vslot 1) from this
// declaration: it calls this body and, when flags&1, free(this) (operator delete == CRT free here).
CEFController::~CEFController()
{
}

// 0xCB9270 (vslot 0): override of CEEObject::GetRuntimeClass.
void* CEFController::GetRuntimeClass()
{
    return &g_CEFControllerRuntimeClass;
}
