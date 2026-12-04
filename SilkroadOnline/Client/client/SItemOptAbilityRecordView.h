#pragma once

#include <windows.h>

// SItemOptAbilityRecordView: the record of CGlobalDataManager's map at +0x66C (the item option level
// tables, data type 74 of LoadData: operator new(0x8CC), ctor 0x8C0480, SetSlotPair 0x8BF650). Still
// unported (LoadData skips its rows); only the destructor is declared, for ReleaseAllData. Known
// from the destructor 0x8C05D0: LString +0x00, LList of plain pointers +0x1C, LVector<DWORD> +0x28,
// a strings record +0x38 (the 0x8BFB70 body).
struct SItemOptAbilityRecordView
{
    ~SItemOptAbilityRecordView();       // 0x8C05D0
};
