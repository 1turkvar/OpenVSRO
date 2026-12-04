#pragma once

// SLOD: one level-of-detail object instance.
// Pooled by SWorld (CMemPool<"MAP004", SLOD, 500, 1> at SWorld+0x2573).
// sizeof 304: the pool's object size (a CMemPool item is the object; a CInstPool item adds the 12-byte
// header, rounded up to 8).
// The struct is packed like SWorld (Map.cpp builds under #pragma pack(1)).
//
// F1 keeps only the size; the members are recovered with the functions that use them (F2: the
// region / block loaders). Hints from the Sonnet pass (unconfirmed): +0x16 WORD id, +0x37 handle, +0x3B resource, +0x3F size.

#include <windows.h>

#pragma pack(push, 1)

struct SLOD
{
    BYTE    m_abUnrecovered[304];   // +0x0000 members not recovered yet (F2)
};

#pragma pack(pop)

C_ASSERT(sizeof(SLOD) == 304);
