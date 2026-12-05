#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SLetter: a letter of the in-game mail box, as the letter list rows read it (CNIFLetterSlot::SetLetter
// 0x5C13D0). The record is owned by the unported CNIFLetter window; only the fields up to +0x40 are
// known from the readers, so this is a prefix of the record (its full size is not known yet).
struct SLetter
{
    LWString strTitle;              // +0x00
    BYTE     abyUnknown1C[0x20];    // +0x1C (not read by the rows)
    DWORD    dwPackedTime;          // +0x3C year - 2000 (bits 0..5), month (6..9), day (10..14),
                                    //       hour (15..19), minute (20..25)
    BYTE     byReadState;           // +0x40 0 unread, 1 read
};

C_ASSERT(offsetof(SLetter, dwPackedTime) == 0x3C);
C_ASSERT(offsetof(SLetter, byReadState)  == 0x40);
