#pragma once

// GameGuideRecord.h: SGameGuideRecord, the data part of CGameGuideData (GameGuideData.h). No RTTI;
// name ours. gameguidedata.txt has no header line (7 columns: Service, then the 6 Read walks).
// Member names ours: the ID key; strTitleStrID is looked up in the text table (0x8C9BB0) by
// CIFGGMenu 0x766340 (through GetData 0x977030); Read fills neither string (columns 3 / 6 / 7 are
// read and dropped, see CL-015), so the other one is named after the column it would hold.
// Columns 4 / 5 have no reader in the client. Implicit constructor 0x977AD0 (out-of-line copy
// without caller), destructor inline in CGameGuideData's.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

// SGameGuideRecord (0x44)
struct SGameGuideRecord
{
    DWORD       dwID;               // +00 column 2 (the key)
    BYTE        byColumn4;          // +04 column 4
    DWORD       dwColumn5;          // +08 column 5
    LWString    strColumn6;         // +0C (not read)
    LWString    strTitleStrID;      // +28 (not read)
};

C_ASSERT(FIELD_OFFSET(SGameGuideRecord, dwColumn5) == 0x08);
C_ASSERT(FIELD_OFFSET(SGameGuideRecord, strColumn6) == 0x0C);
C_ASSERT(FIELD_OFFSET(SGameGuideRecord, strTitleStrID) == 0x28);
C_ASSERT(sizeof(SGameGuideRecord) == 0x44);
