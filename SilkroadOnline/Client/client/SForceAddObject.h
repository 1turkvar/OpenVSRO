#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"      // LWString, LString

// SForceAddObject: one row of force_addobject.txt (data type 61 of CGlobalDataManager::LoadData
// 0x952890: operator new(0x3C), string init 0x8EC740), appended to CGlobalDataManager's list at
// +0x5FC. No vptr; the names after the code name are ours (read order of the columns).
struct SForceAddObject
{
    LWString    strCodeName;    // +00 column 2
    BYTE        byValue1C;      // +1C column 3
    BYTE        byValue1D;      // +1D column 4
    float       fX;             // +20 column 5
    float       fY;             // +24 column 6
    float       fZ;             // +28 column 7
    float       fValue2C;       // +2C column 8
    BYTE        byValue30;      // +30 column 9
    BYTE        byValue31;      // +31 column 10
    DWORD       dwFortressID;   // +34 the id of the fortress named in column 11 (FindMapCategoryIdByName)
    DWORD       dwKey;          // +38 dwFortressID | byValue30 << 24 | byValue31 << 16
};

C_ASSERT(FIELD_OFFSET(SForceAddObject, byValue1C) == 0x1C);
C_ASSERT(FIELD_OFFSET(SForceAddObject, fX) == 0x20);
C_ASSERT(FIELD_OFFSET(SForceAddObject, byValue30) == 0x30);
C_ASSERT(FIELD_OFFSET(SForceAddObject, dwFortressID) == 0x34);
C_ASSERT(sizeof(SForceAddObject) == 0x3C);
