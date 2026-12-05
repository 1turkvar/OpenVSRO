#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString

// SGInterfaceTextRowA: the element of CGInterface's three lists at +0x458 / +0x464 / +0x470 (list
// node 52 bytes: the clear 0x781380 frees the narrow string at element +0x04 and then the node).
// Producers not ported yet; only the string is named.
struct SGInterfaceTextRowA
{
    DWORD   dwKey;          // +0x00
    LString strText;        // +0x04
    DWORD   adw20[3];       // +0x20 .. +0x2B
};
C_ASSERT(sizeof(SGInterfaceTextRowA) == 0x2C);
C_ASSERT(offsetof(SGInterfaceTextRowA, strText) == 0x04);
