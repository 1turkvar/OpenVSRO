#pragma once

// SRegionCache: one loaded region (6x6 blocks, its map objects, the light map).
// Pooled by SWorld (CInstPool<"MAP002", SRegionCache, 50, 1> at SWorld+0x24BB, cached by SWorld::m_regionCache).
// sizeof 11139: the pool's object size (a CMemPool item is the object; a CInstPool item adds the 12-byte
// header, rounded up to 8).
// The struct is packed like SWorld (Map.cpp builds under #pragma pack(1)).
//
// F1 keeps the size and the light map; the other members are recovered with the functions that use them (F2: the
// region / block loaders). Hints from the Sonnet pass (unconfirmed): +0x73 BYTE light map read by SWorld::GetRegionLightFactor (96 per row), +0x2476 prepared flag, +0x2483 LList<SIsBig*>, +0x249F cells [36].

#include <windows.h>

#pragma pack(push, 1)

struct SRegionCache
{
    BYTE    m_ab0000[0x73];           // +0x0000 not recovered yet (F2)
    BYTE    m_abLightMap[96 * 96];    // +0x0073 light per 20x20 cell (SWorld::GetRegionLightFactor: / 384)
    BYTE    m_ab2473[0x710];          // +0x2473 not recovered yet (F2)
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SRegionCache, m_abLightMap) == 0x73);
C_ASSERT(FIELD_OFFSET(SRegionCache, m_ab2473)     == 0x2473);
C_ASSERT(sizeof(SRegionCache) == 11139);
