#pragma once

// SDecalObj2: one decal object of a block.
// Pooled by SWorld (CMemPool<"MAP005", SDecalObj2, 500, 1> at SWorld+0x25C7).
// sizeof 7768: the pool's object size (a CMemPool item is the object; a CInstPool item adds the 12-byte
// header, rounded up to 8).
// The struct is packed like SWorld (Map.cpp builds under #pragma pack(1)).
//
// F1 keeps only the size; the members are recovered with the functions that use them (F2: the
// region / block loaders). Hints from the Sonnet pass (unconfirmed): none.

#include <windows.h>

#pragma pack(push, 1)

struct SDecalObj2
{
    BYTE    m_abUnrecovered[7768];   // +0x0000 members not recovered yet (F2)
};

#pragma pack(pop)

C_ASSERT(sizeof(SDecalObj2) == 7768);
