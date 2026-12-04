#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof

class CObj;

// Runtime-class record of the client's object/GUI class registry (rtti.cpp; the CRuntimeClass analogue).
// One static record per registered class (CGWndBase 0x0110F630, CGWnd 0x0110F94C, CProcess 0x0110FA70,
// ...); an object's vtable slot 0 (GetClassMetadataAddress) returns its class's record. The records
// are built by the registration code (record ctor 0xB9C9C0, not ported) and are only read here.
// Fields with no proven reader in the ported code keep neutral names.
struct SGWndRuntimeClass
{
    const char*        pszName;           // +0x00 class name (registry key)
    const char*        pszName2;          // +0x04 second name string (printed by CGWnd::CreateWnd's
                                          //       parentless-window assert)
    DWORD              _reserved08;       // +0x08
    SGWndRuntimeClass* pParent;           // +0x0C base-class record (NULL at the root)
    DWORD              _reserved10;       // +0x10
    int                nTypeId;           // +0x14 registry type id
    CObj*  (__cdecl*   pfnCreateObject)();             // +0x18 factory: allocate + construct
    void   (__cdecl*   pfnDestroyObject)(CObj* pObj);  // +0x1C factory: deleting destructor

    // 0xB94B40: true when pClass or one of its ancestors (the +0x0C chain) is pBase. A NULL pClass
    // is never derived.
    static bool IsDerivedFrom(const SGWndRuntimeClass* pClass, const SGWndRuntimeClass* pBase);

    // 0xB94B60 (inline thunk): IsDerivedFrom starting at the PARENT record, i.e. pBase is a strict
    // ancestor of this class. Every IsKindOf of the client goes through this form, so an object of
    // exactly class X is NOT "kind of X" (only of X's bases) -- see CGWnd::ScheduleWindowDelete.
    bool IsBaseDerivedFrom(const SGWndRuntimeClass* pBase) const
    {
        return IsDerivedFrom(pParent, pBase);
    }
};

C_ASSERT(offsetof(SGWndRuntimeClass, pszName)          == 0x00);
C_ASSERT(offsetof(SGWndRuntimeClass, pszName2)         == 0x04);
C_ASSERT(offsetof(SGWndRuntimeClass, pParent)          == 0x0C);
C_ASSERT(offsetof(SGWndRuntimeClass, nTypeId)          == 0x14);
C_ASSERT(offsetof(SGWndRuntimeClass, pfnCreateObject)  == 0x18);
C_ASSERT(offsetof(SGWndRuntimeClass, pfnDestroyObject) == 0x1C);
