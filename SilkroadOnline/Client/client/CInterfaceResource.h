#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap / LString

class CIFWnd;

// CInterfaceResource (InterfaceResource.cpp; no vftable, so no RTTI): the layout record a CIFWnd embeds
// at +0x1BC. It maps control ids to the child interface windows created from a layout
// (m_interfacemap, the name in the original's asserts), and carries the layout name with its hash and
// the base id the layout's control ids are offset by. sizeof 0x30: the map (12-byte control block), a
// DWORD, a pooled narrow string (0x1C) and a DWORD fill +0x00..+0x2F, where CIFWnd's next field starts.
//
// Only the constructor (0x8B5BA0) and destructor (0x8B5AE0) are ported here; the layout members
// (SetResourceNameAndHash 0x8B50A0, FindValueByKey 0x8B51F0, ReplaceInterface 0x8B5250,
// CreateControlsFromLayout 0x8B5580, DestroyControlsFromLayout 0x8B59F0) stay with their own port.
class CInterfaceResource
{
public:
    // 0x8B5BA0: empty map (the head node allocation is the inlined map constructor), name hash and
    // id base 0, empty name.
    CInterfaceResource();
    // 0x8B5AE0: the map is cleared and its head freed, the name string freed (the inlined member
    // destructors).
    ~CInterfaceResource();

public:
    LMap<int, CIFWnd*>::Type m_interfacemap;   // +0x00 control id -> child interface window
    DWORD                    m_dwNameHash;     // +0x0C hash of m_strName (SetResourceNameAndHash)
    LString                  m_strName;        // +0x10 layout name
    int                      m_nIdBase;        // +0x2C added to the layout's control ids

private:
    CInterfaceResource(const CInterfaceResource&);            // not defined
    CInterfaceResource& operator=(const CInterfaceResource&); // not defined
};

C_ASSERT(sizeof(CInterfaceResource) == 0x30);
C_ASSERT(offsetof(CInterfaceResource, m_dwNameHash) == 0x0C);
C_ASSERT(offsetof(CInterfaceResource, m_strName)    == 0x10);
C_ASSERT(offsetof(CInterfaceResource, m_nIdBase)    == 0x2C);
