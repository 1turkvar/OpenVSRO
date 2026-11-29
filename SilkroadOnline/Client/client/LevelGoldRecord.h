#pragma once

// LevelGoldRecord.h: SLevelGoldRecord, the data part of CLevelGoldData (LevelGoldData.h). No
// RTTI; name ours. levelgold.txt (data type 32) has no header line: 3 columns. Member names ours
// from the readers: the level key; dwGold is read by CIFSpecialtyDeal 0x74E230 / 0x74FCE0 (the
// trade goods price: 348 * value / (dwGold * 10 / 8)); the third column has no reader in the
// client (named after its column).

#include <windows.h>

// SLevelGoldRecord (0x0C)
struct SLevelGoldRecord
{
    BYTE        byLevel;            // +00 column 1 (the key)
    DWORD       dwGold;             // +04 column 2
    DWORD       dwColumn3;          // +08 column 3 (no reader)
};

C_ASSERT(FIELD_OFFSET(SLevelGoldRecord, dwGold) == 0x04);
C_ASSERT(sizeof(SLevelGoldRecord) == 0x0C);
