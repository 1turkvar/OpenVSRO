#pragma once

// SWorldSlotArray: a counted DWORD array of SWorld (+0x235A; no RTTI, the name is ours). Reset
// (0x9EFB60, SWorld::OnDeviceRestored with the back-buffer width / height) re-allocates it zeroed;
// SWorld::Draw zeroes it after every frame.

#include <windows.h>

struct SWorldSlotArray
{
    // 0x9EFB60: nNewCount slots (operator new, the old array freed), all 0; nNewParam kept.
    void Reset(int nNewCount, int nNewParam);

    int     nCount;     // +0x00
    int     nParam;     // +0x04
    DWORD*  pdwSlots;   // +0x08
};

C_ASSERT(sizeof(SWorldSlotArray) == 12);
