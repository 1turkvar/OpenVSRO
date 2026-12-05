#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LWString

// SVideoOptionEntry: one setting of the graphics page of the option window (CNIFOption, an array of 16
// at +0xBD0, unported), shown by a CNIFVideoOptionSlot as a combo box of its choices. 0x50 bytes.
struct SVideoOptionEntry
{
    DWORD                       dwKind;         // +0x00 0 a single setting (the preset turns custom),
                                                //       1 the preset itself
    BYTE                        by04;           // +0x04 (not read by the slot)
    BYTE                        bySelection;    // +0x05 the chosen entry of vecChoices
    BYTE                        abyReserved06[2];
    LWString                    strName;        // +0x08 the label
    LWString                    strTooltip;     // +0x24
    LVector<LWString>::Type     vecChoices;     // +0x40
};
C_ASSERT(sizeof(SVideoOptionEntry) == 0x50);
C_ASSERT(offsetof(SVideoOptionEntry, bySelection) == 0x05);
C_ASSERT(offsetof(SVideoOptionEntry, strName)     == 0x08);
C_ASSERT(offsetof(SVideoOptionEntry, strTooltip)  == 0x24);
C_ASSERT(offsetof(SVideoOptionEntry, vecChoices)  == 0x40);
