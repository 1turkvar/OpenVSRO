#pragma once

// SIsBig: one large map object instance.
// Pooled by SWorld (CInstPool<"MAP003", SIsBig, 500, 1> at SWorld+0x2517).
// sizeof 219: the pool's object size (a CMemPool item is the object; a CInstPool item adds the 12-byte
// header, rounded up to 8).
// The struct is packed like SWorld (Map.cpp builds under #pragma pack(1)).
//
// F1 keeps only the size; the members are recovered with the functions that use them (F2: the
// region / block loaders). Hints from the Sonnet pass (unconfirmed): +0x10 WORD slot, +0x12 float scale, +0x2F resource, +0x3B float[6] bounds, +0x53 resource id.

#include <windows.h>

#pragma pack(push, 1)

struct SIsBig
{
    BYTE    m_abUnrecovered[219];   // +0x0000 members not recovered yet (F2)
};

#pragma pack(pop)

C_ASSERT(sizeof(SIsBig) == 219);
