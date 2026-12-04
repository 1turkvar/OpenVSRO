#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"      // LWString, LString

// SRefSetItemGroup: one row of refsetitemgroup.txt (data type 81 of CGlobalDataManager::LoadData
// 0x952890: operator new(0xA8), string init 0x8EC860), filed by id in the hash at +0x6DC. No vptr;
// names after the id are ours (read order of the columns).
struct SRefSetItemGroup
{
    enum { BONUS_COUNT = 11 };

    DWORD       dwID;           // +00 column 2
    LWString    str04;          // +04 column 3
    LWString    str20;          // +20 column 4
    LWString    strSetName;     // +3C column 5 (CSOItem::GetSetItemName)
    LWString    str58;          // +58 column 6
    BYTE        byValue74;      // +74 column 7
    // +78 columns 8..18: the refmagicoptgroup.txt group of the bonus with n pieces equipped at
    // [n - 1] (0: none; CSOItem::UpdateSetBonus walks down from the equipped count).
    DWORD       adwBonusGroupId[BONUS_COUNT];
    DWORD       dwValueA4;      // +A4 0 (set by the loader)
};

C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, strSetName) == 0x3C);
C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, str58) == 0x58);
C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, byValue74) == 0x74);
C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, adwBonusGroupId) == 0x78);
C_ASSERT(FIELD_OFFSET(SRefSetItemGroup, dwValueA4) == 0xA4);
C_ASSERT(sizeof(SRefSetItemGroup) == 0xA8);
