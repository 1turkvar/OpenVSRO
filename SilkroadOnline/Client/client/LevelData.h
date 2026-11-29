#pragma once

// LevelData.h: CLevelData, one row of leveldata.txt (the experience table). Obj LevelData.cpp
// (0x97AA90..0x97AB80). Created and read by the data loader 0x952890 (GlobalDataManager.cpp, data
// type 8: new 0x38), which files it under the level Read returns; GetData is read by
// CIFSkillPracticeBox 0x7063D0 and 0x937F20.

#include <windows.h>

#include "client/LevelRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CLevelData (vftable 0xDE111C, 1 slot), size 0x38 (the record at +08: __int64 alignment).
class CLevelData
{
public:
    // 0x97AA90
    CLevelData();
    // 0x97AAA0 (scalar deleting dtor 0x97AB60)
    virtual ~CLevelData();                                                      // 0

    // 0x97AB50
    SLevelRecord* GetData();
    // 0x97AAB0: the 9 columns after the Service column (pSeparators unused: numbers only).
    // Returns the level.
    BYTE Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SLevelRecord m_Data;        // +08
};

C_ASSERT(FIELD_OFFSET(CLevelData, m_Data) == 0x08);
C_ASSERT(sizeof(CLevelData) == 0x38);
