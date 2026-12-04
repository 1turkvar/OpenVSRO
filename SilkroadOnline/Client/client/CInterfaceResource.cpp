#include "CInterfaceResource.h"

// 0x8B5BA0
CInterfaceResource::CInterfaceResource()
{
    // m_interfacemap and m_strName self-construct (the original's head-node allocation and empty-string
    // stores are those inlined constructors).
    m_nIdBase = 0;
    m_dwNameHash = 0;
}

// 0x8B5AE0
CInterfaceResource::~CInterfaceResource()
{
    // The map's subtree erase + head free and the string's pooled buffer free are the inlined member
    // destructors; the original clears the map first, then frees the string, then the head node.
    m_interfacemap.clear();
}
