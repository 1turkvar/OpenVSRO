#pragma once

// MasteryData.h: CMasteryData, one row of SkillMasteryData.txt. Obj MasteryData.cpp (0x95F230..;
// GetData sits just before the files.tsv start 0x95F240). Created and read by the data loader
// 0x952890 (GlobalDataManager.cpp).

#include <windows.h>

#include "client/MasteryRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CMasteryData (vftable 0xDDFA80, 1 slot), size 0xA0.
class CMasteryData
{
public:
    // 0x95F250
    CMasteryData();
    // 0x95F240 (scalar deleting dtor 0x95F2B0)
    virtual ~CMasteryData();                                                  // 0

    // 0x95F230
    SMasteryRecord* GetData();
    // 0x95F2D0: the columns after the ones the loader reads first (pLine: the row, pSeparators: the
    // loader's tab set). Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SMasteryRecord m_Data;     // +04
};

C_ASSERT(sizeof(CMasteryData) == 0xA0);
