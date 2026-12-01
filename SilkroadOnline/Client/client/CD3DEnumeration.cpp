#include "CD3DEnumeration.h"

// 0x00BB2710
CD3DEnumeration::CD3DEnumeration()
{
    m_ownedObjectList = 0;    // +0x08
    m_ownedAuxiliary  = 0;    // +0x2C
    m_width           = 640;  // +0x10
    m_height          = 480;  // +0x14
    m_field18         = 5;     // +0x18
    m_field1C         = 0;     // +0x1C
    m_field20         = 15;    // +0x20
    m_field24         = 0;     // +0x24
    m_flag28          = 0;
    m_flag29          = 1;
    m_flag2A          = 0;
    m_flag2B          = 0;
}

// 0x00BB2C40
CD3DEnumeration::~CD3DEnumeration()
{
    // The vptr reset is the compiler-emitted store at entry. Then each owned object is virtually deleted
    // through its vtable slot 0 (scalar deleting destructor, flag 1), exactly as the original.
    if ( m_ownedObjectList )
    {
        unsigned int index = 0;
        if ( m_ownedObjectList->Count() )
        {
            do
            {
                SOwnedObject* element = (SOwnedObject*)m_ownedObjectList->GetPtr(index);
                if ( element )
                    element->vtbl[0](element, 1);
                ++index;
            }
            while ( index < m_ownedObjectList->Count() );
        }
        // Virtually delete the list itself (its slot 0 scalar deleting destructor, flag 1).
        SOwnedObject* list = (SOwnedObject*)m_ownedObjectList;
        if ( list )
            list->vtbl[0](list, 1);
    }
    if ( m_ownedAuxiliary )
    {
        m_ownedAuxiliary->vtbl[0](m_ownedAuxiliary, 1);
        m_ownedAuxiliary = 0;
    }
}
