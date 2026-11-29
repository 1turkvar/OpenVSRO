#pragma once

// DropGoldData.h: CDropGoldData, one row of dg.txt. Obj DropGoldData.cpp (0x976FA0..0x977030).
// Created and read by the data loader 0x952890 (GlobalDataManager.cpp, data type 28: new 0x10),
// which files it under the level Read returns (map at CGlobalDataManager +0x47C, lookup 0x937610;
// the data through 0x937670 for CIFSkillRemovalBox).

#include <windows.h>

#include "client/DropGoldRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CDropGoldData (vftable 0xDE10A8, 1 slot), size 0x10.
class CDropGoldData
{
public:
    // 0x976FA0
    CDropGoldData();
    // 0x976FB0 (scalar deleting dtor 0x977010)
    virtual ~CDropGoldData();                                                   // 0

    // 0x977000 (one ICF-folded "return this + 4" body)
    SDropGoldRecord* GetData();
    // 0x976FC0: the 3 columns (pSeparators unused: numbers only). Returns the level, zero-extended
    // (movzx eax; the loader keeps the low byte).
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SDropGoldRecord m_Data;     // +04
};

C_ASSERT(FIELD_OFFSET(CDropGoldData, m_Data) == 0x04);
C_ASSERT(sizeof(CDropGoldData) == 0x10);
