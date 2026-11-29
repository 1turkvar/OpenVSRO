#pragma once

// MessageTipData.h: CMessageTipData, one row of messagetipdata.txt. Obj MessageTipData.cpp
// (0x97B430..0x97B600). Created and read by the loader 0x936BF0 (GlobalDataManager.cpp, data type
// 22, called from CPSOuterInterface 0x844CD0): the file is read with the NARROW CStringProcess (an
// ANSI text file; the shared BSLib one, SRO_CLIENT form) and a row is taken when its Service
// column is not 0; the row is filed under the ID Read returns (0x813D70).

#include <windows.h>

#include "client/MessageTipRecord.h"

class CStringProcess;
struct STRING_SEPARATORS;

// CMessageTipData (vftable 0xDE1134, 1 slot), size 0x2C.
class CMessageTipData
{
public:
    // 0x97B5B0
    CMessageTipData();
    // 0x97B430 (scalar deleting dtor 0x97B5D0). eax: 0 (the xor that empties the string).
    virtual ~CMessageTipData();                                                 // 0

    // 0x97B5F0 (one ICF-folded "return this + 4" body; its caller 0x938000 is another record's)
    SMessageTipRecord* GetData();
    // 0x97B470: columns 2..7 (the text key converted to wide, MultiToLWString). Returns the ID.
    DWORD Read(CStringProcess* pLine, STRING_SEPARATORS* pSeparators);

public:
    SMessageTipRecord m_Data;   // +04
};

C_ASSERT(FIELD_OFFSET(CMessageTipData, m_Data) == 0x04);
C_ASSERT(sizeof(CMessageTipData) == 0x2C);
