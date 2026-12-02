#include "CShopData.h"

#include <stdlib.h>   // free
#include <string.h>   // memset

// 0x95EAF0
CShopData::CShopData()
{
    // m_mapTabsByGroup and the 4 LWString members of m_Data are built by the implicit member
    // initializers (the map allocates its tree head node; each LWString sets size 0, capacity 7,
    // buf[0] = L'\0'). Nothing else runs implicitly.
    memset(m_adwUnused, 0, sizeof(m_adwUnused));   // zero +0x10..0x37 (dead block, never read)

    // Original runs a redundant m_mapTabsByGroup.clear() here on the just-constructed empty map;
    // dropped (behaviour identical, no node to free yet).

    // Quirk: the ctor leaves m_Data.nID, nField3C, nField40 and anTabID[] uninitialised; only the
    // strings and the +0x10 block are set. Matched by not touching those members here.
}

// 0x95E950
CShopData::~CShopData()
{
    // Free each group's tab-id list. The list OBJECT was raw-allocated (operator new(0xC) / malloc) by
    // LinkTabs, so its nodes are released by the list destructor and the control block itself by free()
    // -- the original's manual malloc'd-list pattern, kept as-is.
    for (TabsByGroupMap::iterator it = m_mapTabsByGroup.begin(); it != m_mapTabsByGroup.end(); ++it)
    {
        TabIdList* pList = it->second;
        pList->~TabIdList();   // frees the list's pooled head and data nodes
        free(pList);           // frees the raw-allocated list control block
    }
    m_mapTabsByGroup.clear();

    // Implicit after this: ~SShopDataRecord (the 4 ~LWString, helper 0x95E530) and ~TabsByGroupMap
    // (frees the tree head node). The map holds owned lists, not borrowed records, so there is nothing
    // borrowed to leave alone.
}
