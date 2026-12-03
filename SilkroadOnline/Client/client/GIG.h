#pragma once

#include <windows.h>          // RECT, BOOL
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString (the client's pooled std::string)

class CGWnd;

// Runtime-class registry record (foreign; produced by the host's class-registration macros and by the
// plug-in DLL). Only the two fields GIG dereferences are named: the class name used for the registry
// lookup, and the parent link that LinkRuntimeClassParent re-points onto the host-side ancestor. The
// factory (+0x18) and the registry-node value (+0x24) are touched only inside the free CGWnd factory
// (sub_BA20B0), which takes the record opaquely, so they are not modelled here.
struct SGWndRuntimeClass
{
    const char*    pszName;     // +0x00 class name (registry key)
    DWORD          _reserved04; // +0x04
    DWORD          _reserved08; // +0x08
    SGWndRuntimeClass* pParent;     // +0x0C parent record
};
C_ASSERT(offsetof(SGWndRuntimeClass, pszName) == 0x00);
C_ASSERT(offsetof(SGWndRuntimeClass, pParent) == 0x0C);

// GIGInterface (RTTI .?AUGIGInterface@@, vftable 0xDD4044). Pure abstract facade handed to the GIGame
// plug-in DLL so it can create and destroy host GUI windows (the CGWnd family). The original vftable is
// six __purecall entries and the struct carries no data: sizeof 4 (vptr only). Its stand-alone ctor
// (0x849670) is dead (no callers; the only instance is the GIG below). The six pure virtuals reproduce
// the pure-call vftable exactly; derived GIG overrides all six in this slot order.
struct GIGInterface
{
    // slot 0: look a class name up in the host runtime-class registry (record or NULL).
    virtual SGWndRuntimeClass* FindRuntimeClass(const LString* pName) = 0;
    // slot 1: re-parent a plug-in record onto the host's equally named ancestor.
    virtual void LinkRuntimeClassParent(SGWndRuntimeClass* pRecord) = 0;
    // slot 2: create a window from a class name given as a narrow C string.
    virtual CGWnd* CreateObjectByCharName(CGWnd* pParent, const char* pszClass, RECT* pRect, int nStyle) = 0;
    // slot 3: create a window from a class name given as a pooled string.
    virtual CGWnd* CreateObjectByStringName(CGWnd* pParent, const LString* pName, RECT* pRect, int nStyle) = 0;
    // slot 4: create a window directly from a runtime-class record (links the parent first).
    virtual CGWnd* CreateObject(CGWnd* pParent, SGWndRuntimeClass* pRecord, RECT* pRect, int nStyle) = 0;
    // slot 5: destroy / queue-close a window.
    virtual BOOL DestroyObject(CGWnd* pWnd) = 0;
};
C_ASSERT(sizeof(GIGInterface) == 4);

// GIG (RTTI .?AUGIG@@, vftable 0xDD4184). The host-side implementation of GIGInterface: a stateless
// facade (no own data, sizeof 4). The sole instance g_GIG at 0xEC2644 is pre-initialised in .data, so
// the real ctor (0x849830) has no callers. All six overrides ignore `this` except CreateObject (slot 4,
// which calls the slot-1 override virtually).
struct GIG : public GIGInterface
{
    // 0x849830: dead ctor (vptr store only; the static instance is data-initialised).
    GIG();

    // 0x849840 (slot 0): return FindRuntimeClass of the registry (sub_B9B6A0), or NULL.
    virtual SGWndRuntimeClass* FindRuntimeClass(const LString* pName);
    // 0x849950 (slot 1): climb pRecord's parent chain, resolve each ancestor name in the host registry,
    // and set pRecord->pParent to the first host record found.
    virtual void LinkRuntimeClassParent(SGWndRuntimeClass* pRecord);
    // 0x849A20 (slot 2).
    virtual CGWnd* CreateObjectByCharName(CGWnd* pParent, const char* pszClass, RECT* pRect, int nStyle);
    // 0x849880 (slot 3).
    virtual CGWnd* CreateObjectByStringName(CGWnd* pParent, const LString* pName, RECT* pRect, int nStyle);
    // 0x849850 (slot 4).
    virtual CGWnd* CreateObject(CGWnd* pParent, SGWndRuntimeClass* pRecord, RECT* pRect, int nStyle);
    // 0x8498B0 (slot 5).
    virtual BOOL DestroyObject(CGWnd* pWnd);
};
C_ASSERT(sizeof(GIG) == 4);

// The single host-side instance passed to the plug-in DLL's CreateObject export.
extern GIG g_GIG;   // 0xEC2644 (vftable 0xDD4184, data-initialised)
