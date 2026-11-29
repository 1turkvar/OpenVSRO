#pragma once

// MagicOptionData.h: CMagicOptionData, one row of magicoption.txt (a magic option: name,
// attribute, level, probability, parameters and the item groups it applies to). Obj
// MagicOptionData.cpp (0x97AF70..0x97B430; 0x97B280 / 0x97B2F0 / 0x97B370 / 0x97B3C0 / 0x97B3E0 are
// another record's, not this class's). Created and read by the data loader 0x952890
// (GlobalDataManager.cpp, data type 24: new 0x1E4), filed under the ID Read returns; GetData is
// read by CIFScrollManager 0x813F90 and CGInterface 0x814120.

#include <windows.h>

#include "client/MagicOptionRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CMagicOptionData (vftable 0xDE112C, 1 slot), size 0x1E4.
class CMagicOptionData
{
public:
    // 0x97B380
    CMagicOptionData();
    // 0x97B0A0 (scalar deleting dtor 0x97B3A0)
    virtual ~CMagicOptionData();                                                // 0

    // 0x97B3D0
    SMagicOptionRecord* GetData();
    // 0x97B0B0: the 48 columns after the Service column. Returns the ID column.
    int Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SMagicOptionRecord m_Data;  // +04
};

C_ASSERT(sizeof(CMagicOptionData) == 0x1E4);
