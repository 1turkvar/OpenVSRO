#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SGameOptionEntry: one switch of the game options page of the option window (CNIFOption, an array of
// 27 at +0x1760, unported), shown by a CNIFGameOptionSlot. 0x24 bytes.
struct SGameOptionEntry
{
    BYTE     bChecked;          // +0x00 the switch
    BYTE     bEnabled;          // +0x01 it may be changed
    BYTE     abyReserved02[2];
    DWORD    dwOptionId;        // +0x04 (9 / 10 and 14 / 15 are linked, CNIFOption 0x5FCF40)
    LWString strName;           // +0x08 the label
};
C_ASSERT(sizeof(SGameOptionEntry) == 0x24);
C_ASSERT(offsetof(SGameOptionEntry, dwOptionId) == 0x04);
C_ASSERT(offsetof(SGameOptionEntry, strName)    == 0x08);
