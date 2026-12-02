#include "CEEObject.h"

// The static runtime-class descriptor for CEEObject (data at 0x00E0FBC0; its first word points at the
// name string "CEEObject"). It is a separate .rdata object owned by the easy-effect runtime-class
// machinery, not a CEEObject member; declared here so GetRuntimeClass can return its address.
extern char* g_CEEObjectRuntimeClass;   // 0x00E0FBC0 CEEObject runtime-class descriptor

// Installs the vftable only. The binary's standalone constructor body is dead (no callers); this default
// constructor reproduces the vptr store it would have done.
CEEObject::CEEObject()
{
}

// 0xCC4C50
void* CEEObject::GetRuntimeClass()
{
    return &g_CEEObjectRuntimeClass;
}
