#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString

// SGhachaTreeItem: an item leaf of refgachatreeforclientuidata.txt (data type 67 of
// CGlobalDataManager::LoadData, ReadCategoryHierarchy 0x745100: operator new(0x28)), filed in its
// SGhachaTreeCategory. No vptr, name ours.
struct SGhachaTreeItem
{
    DWORD       dwValue00;          // +00
    DWORD       dwValue04;          // +04
    LWString    strName;            // +08
    BYTE        byValue24;          // +24
    BYTE        _pad25[3];
};

C_ASSERT(offsetof(SGhachaTreeItem, strName)   == 0x08);
C_ASSERT(offsetof(SGhachaTreeItem, byValue24) == 0x24);
C_ASSERT(sizeof(SGhachaTreeItem) == 0x28);
