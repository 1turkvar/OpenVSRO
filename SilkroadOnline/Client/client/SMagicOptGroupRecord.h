#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LWString

// SMagicOptGroupRecord: one row of refmagicoptgroup.txt (data type 91 of CGlobalDataManager::LoadData:
// operator new(0x70), ctor 0x97B3C0, ParseRecord 0x97AEB0 still unported). Filed in CGlobalDataManager's
// multimap at +0x72C. No vptr, name ours. Destructor 0x97B2F0 (via 0x97B370): the two-string array,
// then the string at +0.
struct SMagicOptGroupRecord
{
    LWString    strCodeName;        // +00
    DWORD       adwValue1C[7];      // +1C
    LWString    astrText38[2];      // +38
};

C_ASSERT(offsetof(SMagicOptGroupRecord, adwValue1C) == 0x1C);
C_ASSERT(offsetof(SMagicOptGroupRecord, astrText38) == 0x38);
C_ASSERT(sizeof(SMagicOptGroupRecord) == 0x70);
