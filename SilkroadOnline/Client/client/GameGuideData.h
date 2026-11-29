#pragma once

// GameGuideData.h: CGameGuideData, one row of gameguidedata.txt (the game guide menu). Its code
// lies in the DropGoldData.cpp range of files.tsv (GetData 0x977030, record constructor 0x977AD0,
// destructor 0x977B50 .. scalar 0x977D20; Read 0x978020 at the GameGuideData.cpp anchor). Created
// and read by the data loader 0x952890 (GlobalDataManager.cpp, data type 6: new 0x48, rows with a
// Service column not 0), which files it under the ID Read returns.

#include <windows.h>

#include "client/GameGuideRecord.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CGameGuideData (vftable 0xDE10B0, 1 slot), size 0x48.
class CGameGuideData
{
public:
    // 0x977CF0
    CGameGuideData();
    // 0x977B50 (scalar deleting dtor 0x977D20)
    virtual ~CGameGuideData();                                                  // 0

    // 0x977030 (CIFGGMenu / CIFGGMainSlot / CIFGGSubSlot and 0x9376D0)
    SGameGuideRecord* GetData();
    // 0x978020: columns 2..7 after the Service column. Returns the ID.
    DWORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SGameGuideRecord m_Data;    // +04
};

C_ASSERT(FIELD_OFFSET(CGameGuideData, m_Data) == 0x04);
C_ASSERT(sizeof(CGameGuideData) == 0x48);
