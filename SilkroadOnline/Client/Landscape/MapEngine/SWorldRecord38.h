#pragma once

// SWorldRecord38: the value of SWorld's hash map at +0x261C (destructor 0xA06D50) (no RTTI, the name is ours). 56 bytes from the map's node size (68 bytes:
// list links 8 + key 4 + value). Packed like SWorld. The members are recovered with the functions
// that fill the map (F2).

#include <windows.h>

#pragma pack(push, 1)

struct SWorldRecord38
{
    BYTE    abUnrecovered[56];   // +0x00
};

#pragma pack(pop)

C_ASSERT(sizeof(SWorldRecord38) == 56);
