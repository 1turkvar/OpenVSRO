#pragma once

// MallItemMenuListData.h: CMallItemMenuListData, one menu row of mallitemmenulistdata.txt. Obj
// MallItemMenuListData.cpp (0x97FBD0..0x97FDF0). Created and read by the data loader 0x952890
// (GlobalDataManager.cpp, section "ITEMMALL_MENU_LIST": new 0x7C), which files it under the WORD
// Read returns.

#include <windows.h>

#include "client/MallItemMenuListRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CMallItemMenuListData (vftable 0xDE11B8, 1 slot), size 0x7C.
class CMallItemMenuListData
{
public:
    // 0x97FD80
    CMallItemMenuListData();
    // 0x97FBD0 (scalar deleting dtor 0x97FDC0)
    virtual ~CMallItemMenuListData();                                           // 0

    // 0x97FDE0 (no caller)
    SMallItemMenuListRecord* GetData();
    // 0x97FBE0: columns 2..10. Returns the low WORD of the ID.
    WORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SMallItemMenuListRecord m_Data;     // +04
};

C_ASSERT(FIELD_OFFSET(CMallItemMenuListData, m_Data) == 0x04);
C_ASSERT(sizeof(CMallItemMenuListData) == 0x7C);
