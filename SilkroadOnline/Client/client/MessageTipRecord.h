#pragma once

// MessageTipRecord.h: SMessageTipRecord, the data part of CMessageTipData (MessageTipData.h). No
// RTTI; name ours. messagetipdata.txt has no header line (7 columns: Service, then the 6 read
// here). Member names ours: the ID key, the text key (column 7, through SetRefDataString like the
// npcchat.txt msg_strid columns); columns 3..6 have no reader in the client yet (the record map is
// filled by 0x813D70 and read by the unported interface code): named after their columns.
// Implicit constructor / destructor inline in CMessageTipData's.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

// SMessageTipRecord (0x28)
struct SMessageTipRecord
{
    DWORD       dwID;               // +00 column 2 (the key)
    BYTE        byColumn3;          // +04 column 3
    BYTE        byColumn4;          // +05 column 4
    BYTE        byColumn5;          // +06 column 5
    DWORD       dwColumn6;          // +08 column 6
    LWString    strTextStrID;       // +0C column 7 (text table key)
};

C_ASSERT(FIELD_OFFSET(SMessageTipRecord, dwColumn6) == 0x08);
C_ASSERT(FIELD_OFFSET(SMessageTipRecord, strTextStrID) == 0x0C);
C_ASSERT(sizeof(SMessageTipRecord) == 0x28);
