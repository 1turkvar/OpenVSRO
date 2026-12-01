#pragma once

#include <windows.h>
#include <stddef.h>
#include "../../../JMX_Library/gfx/gfxmainframe/ArrayList.h"

// CD3DEnumeration (RTTI .?AVCD3DEnumeration@@, vftable 0x00E0A1E0, 1 slot). Polymorphic root, no base.
// The Direct3D adapter/device enumerator: it owns a CArrayList of polymorphic device-combo objects and
// one auxiliary polymorphic object, plus fixed default mode values (640x480, ...). The one vtable slot
// is the scalar deleting destructor; the ordinary destructor virtually deletes each owned object.
class CD3DEnumeration
{
public:
    // A polymorphic owned object, deleted through its own vtable slot 0 (scalar deleting destructor,
    // flag 1). Its concrete type is not recovered, so only the vtable prefix is modelled.
    struct SOwnedObject
    {
        void* (__thiscall** vtbl)(SOwnedObject*, char);   // +0x00: vtable; slot 0 = scalar deleting dtor
    };

    // 0x00BB2710: install the vftable, clear both owned pointers, and set the default mode values.
    CD3DEnumeration();

    // 0x00BB2C40 is the non-deleting destructor (deletes the owned objects); vtable slot 0 (0x00BB2D60)
    // is the compiler-emitted scalar deleting destructor thunk.
    virtual ~CD3DEnumeration();

public:
    int           m_field04;              // +0x04: untouched by the constructor
    CArrayList*   m_ownedObjectList;      // +0x08: owned list of device-combo objects
    int           m_field0C;              // +0x0C: untouched by the constructor
    int           m_width;                // +0x10: default 640
    int           m_height;               // +0x14: default 480
    int           m_field18;              // +0x18: default 5
    int           m_field1C;              // +0x1C: default 0
    int           m_field20;              // +0x20: default 15
    int           m_field24;              // +0x24: default 0
    unsigned char m_flag28;               // +0x28: default 0
    unsigned char m_flag29;               // +0x29: default 1
    unsigned char m_flag2A;               // +0x2A: default 0
    unsigned char m_flag2B;               // +0x2B: default 0
    SOwnedObject* m_ownedAuxiliary;       // +0x2C: one more owned polymorphic object
};

C_ASSERT(offsetof(CD3DEnumeration, m_ownedObjectList) == 0x08);
C_ASSERT(offsetof(CD3DEnumeration, m_width)           == 0x10);
C_ASSERT(offsetof(CD3DEnumeration, m_height)          == 0x14);
C_ASSERT(offsetof(CD3DEnumeration, m_field18)         == 0x18);
C_ASSERT(offsetof(CD3DEnumeration, m_field20)         == 0x20);
C_ASSERT(offsetof(CD3DEnumeration, m_flag28)          == 0x28);
C_ASSERT(offsetof(CD3DEnumeration, m_ownedAuxiliary)  == 0x2C);
C_ASSERT(sizeof(CD3DEnumeration) == 0x30);
