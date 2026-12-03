#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SEquipSlotView: the item id of an equipment window slot (CIFEquipment::GetEquipSlotObject 0x6AB6E0;
// inlined accessor 0x8BA470). Unported; typed view. No sizeof claim.
struct SEquipSlotView
{
    BYTE  reserved_00[0x34];
    DWORD dwItemId;           // +0x34 0 = empty
};
C_ASSERT(offsetof(SEquipSlotView, dwItemId) == 0x34);
