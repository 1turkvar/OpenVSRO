#pragma once

// SWorldRecord1C: the value of SWorld's hash map at +0x7B38 (constructor 0xA16370, destructor 0xA05380) (no RTTI, the name is ours). 28 bytes from the map's node size (40 bytes:
// list links 8 + key 4 + value). Packed like SWorld. The members are recovered with the functions
// that fill the map (F3).

#include <windows.h>

#pragma pack(push, 1)

struct SWorldRecord1C
{
    BYTE    abUnrecovered[28];   // +0x00
};

#pragma pack(pop)

C_ASSERT(sizeof(SWorldRecord1C) == 28);
