#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SStoredEntry: an element of CCharacterDependentData::m_listStoredEntries (operator new 0x44, the
// entries the server sends in ReadStoredEntries 0x9976A0). Constructor 0x98C720, destructor 0x98B060
// (the two names).
struct SStoredEntry
{
    // 0x98C720
    SStoredEntry() : dwValue1C(0), dwValue3C(0), bChanged(0) {}

    LWString strName;           // +0x00 (SetStoredEntryName)
    DWORD    dwValue1C;         // +0x1C
    LWString strText;           // +0x20
    DWORD    dwValue3C;         // +0x3C
    BYTE     bChanged;          // +0x40 SetStoredEntryName sets it
    BYTE     abyReserved41[3];
};
C_ASSERT(sizeof(SStoredEntry) == 0x44);
C_ASSERT(offsetof(SStoredEntry, dwValue1C) == 0x1C);
C_ASSERT(offsetof(SStoredEntry, strText)   == 0x20);
C_ASSERT(offsetof(SStoredEntry, dwValue3C) == 0x3C);
C_ASSERT(offsetof(SStoredEntry, bChanged)  == 0x40);
