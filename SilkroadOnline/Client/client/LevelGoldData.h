#pragma once

// LevelGoldData.h: CLevelGoldData, one row of levelgold.txt. Obj LevelGoldData.cpp
// (0x97AB80..0x97AC20). Created and read by the data loader 0x952890 (GlobalDataManager.cpp, data
// type 32: new 0x10), which files it under the level Read returns (map at CGlobalDataManager
// +0x524, lookup with the data 0x938310 for CIFSpecialtyDeal).

#include <windows.h>

#include "client/LevelGoldRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CLevelGoldData (vftable 0xDE1124, 1 slot), size 0x10.
class CLevelGoldData
{
public:
    // 0x97AB80
    CLevelGoldData();
    // 0x97AB90 (scalar deleting dtor 0x97ABF0)
    virtual ~CLevelGoldData();                                                  // 0

    // 0x97ABE0
    SLevelGoldRecord* GetData();
    // 0x97ABA0: the 3 columns (pSeparators unused). Returns the level (mov al).
    BYTE Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SLevelGoldRecord m_Data;    // +04
};

C_ASSERT(FIELD_OFFSET(CLevelGoldData, m_Data) == 0x04);
C_ASSERT(sizeof(CLevelGoldData) == 0x10);
