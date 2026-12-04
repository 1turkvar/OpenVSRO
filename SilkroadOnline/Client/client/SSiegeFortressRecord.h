#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof

#include "BSLib/PoolStl.h"          // LString / LWString

// SSiegeFortressRecord: one row of siegefortress.txt (data type 54 of CGlobalDataManager::LoadData:
// operator new(0xB8), ctor 0x750610, ReadRecord 0x750620 still unported). Filed by its ID in
// CGlobalDataManager's map at +0x548; FindMapCategoryIdByName 0x927350 matches strCodeName. No vptr,
// name ours. Destructor 0x750500 (via 0x750600): the five wide strings and the narrow one, so the
// fields between them are plain values.
struct SSiegeFortressRecord
{
    DWORD       dwID;               // +00
    LWString    strCodeName;        // +04
    LWString    strText20;          // +20
    LWString    strText3C;          // +3C
    LWString    strText58;          // +58
    LWString    strText74;          // +74
    DWORD       adwValue90[3];      // +90
    LString     strText9C;          // +9C
};

C_ASSERT(offsetof(SSiegeFortressRecord, strCodeName) == 0x04);
C_ASSERT(offsetof(SSiegeFortressRecord, strText74)   == 0x74);
C_ASSERT(offsetof(SSiegeFortressRecord, strText9C)   == 0x9C);
C_ASSERT(sizeof(SSiegeFortressRecord) == 0xB8);
