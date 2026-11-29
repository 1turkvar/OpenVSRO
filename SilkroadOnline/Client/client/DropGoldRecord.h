#pragma once

// DropGoldRecord.h: SDropGoldRecord, the data part of CDropGoldData (DropGoldData.h). No RTTI;
// name ours. dg.txt (textdata\dg.txt, data type 28) has no header line: 3 columns. Member names
// ours: the level key, then the two gold columns named after the server's _RefDropGold
// (GoldMin / GoldMax; the client file has no Prob column). CIFSkillRemovalBox 0x706FB0 reads
// dwGoldMin of the player's level as the base of the skill / mastery removal cost
// (dwGoldMin / 0.8 * 80 * (level / 10 + 1) per level); dwGoldMax has no reader in the client.

#include <windows.h>

// SDropGoldRecord (0x0C)
struct SDropGoldRecord
{
    BYTE        byLevel;            // +00 column 1 (the key)
    DWORD       dwGoldMin;          // +04 column 2
    DWORD       dwGoldMax;          // +08 column 3
};

C_ASSERT(FIELD_OFFSET(SDropGoldRecord, dwGoldMin) == 0x04);
C_ASSERT(sizeof(SDropGoldRecord) == 0x0C);
