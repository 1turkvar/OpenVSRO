#pragma once

#include <windows.h>

// SItemOptLevelRecordView: the record of CGlobalDataManager's map at +0x678 (data type 74 of LoadData:
// operator new(0x3C), ctor 0x8C0570). Still unported (LoadData skips its rows); only the destructor
// is declared, for ReleaseAllData. Known from the destructor 0x8C0420: LVector<DWORD> +0x00, a vector
// of 0x24-byte entries +0x10 (element destructor 0x8BFDA0), LWString +0x20.
struct SItemOptLevelRecordView
{
    ~SItemOptLevelRecordView();         // 0x8C0420
};
