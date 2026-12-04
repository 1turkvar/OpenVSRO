#pragma once

#include <windows.h>
#include <stddef.h>                     // offsetof

#include "BSLib/PoolStl.h"              // LWString / LMap
#include "client/SGhachaTreeItem.h"

// SGhachaTreeCategory: a category node of refgachatreeforclientuidata.txt (data type 67 of
// CGlobalDataManager::LoadData, ReadCategoryHierarchy 0x745100: operator new(0x30)). The tree is a
// map of categories (CGlobalDataManager::m_pGhachaTree, +0x520). No vptr, name ours. Destructor
// 0x744F90 (index DestroyEntry): the item map, then the name; the items themselves are freed by
// CGlobalDataManager::ReleaseAllData (DestroyGhachaTree 0x7453A0) first.
struct SGhachaTreeCategory
{
    DWORD                                   dwValue00;      // +00
    DWORD                                   dwValue04;      // +04
    LWString                                strName;        // +08
    LMap<DWORD, SGhachaTreeItem*>::Type     mapItems;       // +24
};

C_ASSERT(offsetof(SGhachaTreeCategory, strName)  == 0x08);
C_ASSERT(offsetof(SGhachaTreeCategory, mapItems) == 0x24);
C_ASSERT(sizeof(SGhachaTreeCategory) == 0x30);
