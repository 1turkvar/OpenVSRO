#pragma once

// SBlockCache: one terrain block of a region (17x17 height / tile grid, layer textures, object lists).
// Pooled by SWorld (CInstPool<"MAP001", SBlockCache, 500, 1> at SWorld+0x245F, cached by SWorld::m_blockCache).
// sizeof 3300: the pool's object size (a CMemPool item is the object; a CInstPool item adds the 12-byte
// header, rounded up to 8).
// The struct is packed like SWorld (Map.cpp builds under #pragma pack(1)).
//
// F1 keeps only the size; the members are recovered with the functions that use them (F2: the
// region / block loaders). Hints from the Sonnet pass (unconfirmed): +0x06 vertex grid [289], +0xA0B layer pointers [4], +0xA29 block alpha [289], +0xB82 block key, +0xBBB object lists.

#include <windows.h>

#pragma pack(push, 1)

struct SBlockCache
{
    BYTE    m_abUnrecovered[3300];   // +0x0000 members not recovered yet (F2)
};

#pragma pack(pop)

C_ASSERT(sizeof(SBlockCache) == 3300);
