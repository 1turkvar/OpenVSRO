#pragma once

// SLOD: one terrain layer of a block (SBlockCache::apLayer). No RTTI of its own; the name is the
// CMemPool's template argument (CMemPool<"MAP004", SLOD, 500, 1> at SWorld+0x2573). sizeof 304: the
// pool's object size. Packed like SWorld (Map.cpp builds under #pragma pack(1)); the destructor is
// trivial (the pool only checks and poisons the object).
//
// Built by SBlockCache::BuildTerrainLayer (0xA27880, F4); SBlockCache::ResetForPool (0xA033D0) gives
// it back to the pool and its index buffer to the resource manager.

#include <windows.h>

#pragma pack(push, 1)

struct SLOD
{
    BYTE        ab000[0x12C];   // +0x000 (F4)
    void*       pIndexBuffer;   // +0x12C a static index buffer of the resource manager
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SLOD, pIndexBuffer) == 0x12C);
C_ASSERT(sizeof(SLOD) == 304);
