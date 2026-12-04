#pragma once

// SLOD: one terrain layer of a block (SBlockCache::apLayer). No RTTI of its own; the name is the
// CMemPool's template argument (CMemPool<"MAP004", SLOD, 500, 1> at SWorld+0x2573). sizeof 304: the
// pool's object size. Packed like SWorld (Map.cpp builds under #pragma pack(1)).
//
// Built by SBlockCache::BuildTerrainLayer (0xA27880, F4); SBlockCache::ResetForPool (0xA033D0) gives
// it back to the pool (its destructor: the name string) and its index buffer to the resource manager.

#include <windows.h>

#include "BSLib/PoolStl.h"   // LString

#pragma pack(push, 1)

struct SLOD
{
    LString     strName;        // +0x000
    BYTE        ab01C[0x110];   // +0x01C (F4)
    void*       pIndexBuffer;   // +0x12C a static index buffer of the resource manager
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SLOD, ab01C)        == 0x01C);
C_ASSERT(FIELD_OFFSET(SLOD, pIndexBuffer) == 0x12C);
C_ASSERT(sizeof(SLOD) == 304);
