#pragma once

// ActionWndData.h: CActionWndData, one row of actionwnddata.txt (the actions of the action
// window). Obj ActionWndData.cpp (GetData 0x976D70 and the record's constructor / destructor
// 0x976D80 / 0x976DA0 lie before the files.tsv start 0x976E00). Created and read by the data loader
// 0x952890 (GlobalDataManager.cpp, data type 9: new 0x4C), which files it under the ID Read
// returns; CIFAction 0x6A4870 builds its slots from the rows (lookup 0x938090).

#include <windows.h>

#include "client/ActionWndRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CActionWndData (vftable 0xDE10A0, 1 slot), size 0x4C.
class CActionWndData
{
public:
    // 0x976E10
    CActionWndData();
    // 0x976E00 (scalar deleting dtor 0x976E40)
    virtual ~CActionWndData();                                                  // 0

    // 0x976D70
    SActionWndRecord* GetData();
    // 0x976E60: the 7 columns. Returns the ID.
    DWORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SActionWndRecord m_Data;    // +04
};

C_ASSERT(FIELD_OFFSET(CActionWndData, m_Data) == 0x04);
C_ASSERT(sizeof(CActionWndData) == 0x4C);
