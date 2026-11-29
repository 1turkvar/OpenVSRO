#pragma once

// LevelRecord.h: SLevelRecord, the data part of CLevelData (LevelData.h). No RTTI; name ours,
// member names after the server's _RefLevel columns (leveldata.txt has no header line: 9 columns,
// the server's order). The client keeps GUST_Mob_Exp (column 6) behind the three JobExp columns
// (the server record has it before them). No constructor / destructor body.

#include <windows.h>

// SLevelRecord (0x30, 8-aligned by the __int64)
struct SLevelRecord
{
    BYTE        byLvl;              // +00 Lvl
    __int64     nExp_C;             // +08 Exp_C (experience to the next level)
    int         nExp_M;             // +10 Exp_M
    int         nCost_M;            // +14 Cost_M
    int         nCost_ST;           // +18 Cost_ST
    int         nJobExp_Trader;     // +1C JobExp_Trader
    int         nJobExp_Robber;     // +20 JobExp_Robber
    int         nJobExp_Hunter;     // +24 JobExp_Hunter
    int         nGUST_Mob_Exp;      // +28 GUST_Mob_Exp
};

C_ASSERT(FIELD_OFFSET(SLevelRecord, nExp_C) == 0x08);
C_ASSERT(FIELD_OFFSET(SLevelRecord, nGUST_Mob_Exp) == 0x28);
C_ASSERT(sizeof(SLevelRecord) == 0x30);
