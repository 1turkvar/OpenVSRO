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
    LWString  strText40;           // +0x40
    LWString  strText5C;           // +0x5C
    LWString  strText78;           // +0x78
};

C_ASSERT(offsetof(SStructNameRecordView, strNameKey) == 0x24);
C_ASSERT(offsetof(SStructNameRecordView, strText78) == 0x78);
C_ASSERT(sizeof(SStructNameRecordView) == 0x94);   // data type 55's operator new; destructor 0x8EC200
