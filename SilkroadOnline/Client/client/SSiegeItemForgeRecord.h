#pragma once

#include <windows.h>
#include <stddef.h>                         // offsetof

#include "BSLib/PoolStl.h"                  // LVector / LMap
#include "client/SSiegeItemForgeEntry.h"

// SSiegeItemForgeRecord: one fortress's record of siegefortressitemforge.txt (data type 58 of
// CGlobalDataManager::LoadData: operator new(0x2C), ctor 0x752CF0). Filed in CGlobalDataManager's
// map at +0x59C. No vptr, name ours. Destructor 0x752B50 (index DestroyTableContainers): ClearEntries,
// then the containers.
struct SSiegeItemForgeRecord
{
    LVector<DWORD>::Type                        vecValue00;     // +00
    LVector<DWORD>::Type                        vecValue10;     // +10
    LMap<DWORD, SSiegeItemForgeEntry*>::Type    mapEntries;     // +20 owned entries

    ~SSiegeItemForgeRecord()
    {
        ClearEntries();
    }

    // 0x752800: free every entry, empty the map.
    void ClearEntries()
    {
        for (LMap<DWORD, SSiegeItemForgeEntry*>::Type::iterator it = mapEntries.begin();
             it != mapEntries.end(); ++it)
            delete it->second;
        mapEntries.clear();
    }
};

C_ASSERT(offsetof(SSiegeItemForgeRecord, vecValue10) == 0x10);
C_ASSERT(offsetof(SSiegeItemForgeRecord, mapEntries) == 0x20);
C_ASSERT(sizeof(SSiegeItemForgeRecord) == 0x2C);
