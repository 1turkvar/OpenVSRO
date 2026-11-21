#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"

// Caravan.h: the leaf functions of the caravans of the game (RTTI CQue<Caravan>; the pooled
// entries of the map 0xCC3FC8, std::map<DWORD, Caravan*>, filled by sub_60C5A0). The rest comes
// with later chunks.

// Caravan: only the fields sub_60C5A0 / sub_60BC00 set; the size comes with the pool's
// AllocItemBlock (later chunk).
struct Caravan
{
    DWORD   m_dw00;         // +00
    BYTE    m_bInUse;       // +04 set by Caravan_Alloc
    BYTE    m_pad05[3];     // +05
    DWORD   m_dwKey;        // +08 the key of the map
    DWORD   m_dw0C;         // +0C
    DWORD   m_dw10;         // +10 a time (sub_60BD00: rand() based + 60000)
};

// 0xD15458: the pool (its dynamic initializer comes with a later chunk).
extern CChunkAllocatorST<Caravan> g_CaravanPool;

// sub_60BC00 (sub_60C5A0): an entry of the pool, marked in use.
Caravan* Caravan_Alloc();
