#pragma once

// SBlockMapData: one terrain block as the region height file "<z>\<x>.m" stores it (no RTTI, the name
// is ours). 2575 bytes, packed: SWorld::CreateBlockCache (0xA35C50) reads it raw into the head of the
// SBlockCache, from file offset 12 + 2575 * (cell z * 6 + cell x).

#include <windows.h>

#include "SMapVertex.h"

#pragma pack(push, 1)

struct SBlockMapData
{
    enum
    {
        kVerticesPerSide    = 17,
        kTilesPerSide       = 16,
        WATER_NONE          = 0xFF,     // byWaterType when the region's object group is enabled
    };

    BYTE        abHeader[4];                                    // +0x000
    WORD        wEnvironmentId;                                 // +0x004 the environment.ifo record (SWorld::UpdateEnvironment)
    SMapVertex  aVertex[kVerticesPerSide * kVerticesPerSide];   // +0x006
    BYTE        byWaterType;                                    // +0x7ED
    BYTE        byWaterFlag;                                    // +0x7EE 0 / 0xFF: no water
    float       fWaterHeight;                                   // +0x7EF
    WORD        awTile[kTilesPerSide * kTilesPerSide];          // +0x7F3
    float       fHeightMax;                                     // +0x9F3
    float       fHeightMin;                                     // +0x9F7
    BYTE        abReserved[20];                                 // +0x9FB
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SBlockMapData, wEnvironmentId) == 0x004);
C_ASSERT(FIELD_OFFSET(SBlockMapData, aVertex)      == 0x006);
C_ASSERT(FIELD_OFFSET(SBlockMapData, byWaterType)  == 0x7ED);
C_ASSERT(FIELD_OFFSET(SBlockMapData, byWaterFlag)  == 0x7EE);
C_ASSERT(FIELD_OFFSET(SBlockMapData, fWaterHeight) == 0x7EF);
C_ASSERT(FIELD_OFFSET(SBlockMapData, awTile)       == 0x7F3);
C_ASSERT(FIELD_OFFSET(SBlockMapData, fHeightMax)   == 0x9F3);
C_ASSERT(FIELD_OFFSET(SBlockMapData, fHeightMin)   == 0x9F7);
C_ASSERT(FIELD_OFFSET(SBlockMapData, abReserved)   == 0x9FB);
C_ASSERT(sizeof(SBlockMapData) == 2575);
