#pragma once

#include <windows.h>

// SSiegeItemForgeEntry: one forge entry of a siegefortressitemforge.txt record (data type 58 of
// CGlobalDataManager::LoadData: operator new(0x18), plain values; freed with free by
// SSiegeItemForgeRecord::ClearEntries). No vptr, name ours; the column meaning waits for the data
// type 58 reader.
struct SSiegeItemForgeEntry
{
    DWORD   adwValue[6];    // +00
};

C_ASSERT(sizeof(SSiegeItemForgeEntry) == 0x18);
