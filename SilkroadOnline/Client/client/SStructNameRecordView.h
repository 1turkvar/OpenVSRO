#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString

// SStructNameRecordView: a minimal view of the record CGlobalDataManager::FindRecordAt1412 (0x938A10)
// returns for a structure id (unported record type, map at +0x584). Only the name-table key that
// CICATStruct's debug line resolves is named; no sizeof claim.
struct SStructNameRecordView
{
    BYTE      reserved_00[0x24];   // +0x00 .. +0x23
    LWString  strNameKey;          // +0x24 key into the name text table
};

C_ASSERT(offsetof(SStructNameRecordView, strNameKey) == 0x24);
