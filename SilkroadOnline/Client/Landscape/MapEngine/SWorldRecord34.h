#pragma once

// SWorldRecord34: the value of the SNamedHashMap at SWorld+0x2644 (destructor 0xA17830) (no RTTI, the name is ours). 52 bytes from the map's node size (64 bytes:
// list links 8 + key 4 + value). Packed like SWorld. The members are recovered with the functions
// that fill the map (F2).

#include <windows.h>

#pragma pack(push, 1)

struct SWorldRecord34
{
    BYTE    abUnrecovered[52];   // +0x00
};

#pragma pack(pop)

C_ASSERT(sizeof(SWorldRecord34) == 52);
