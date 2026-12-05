#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString

// SGInterfaceTextRowB: the element of CGInterface's three lists at +0x47C / +0x488 / +0x494 (list
// node 48 bytes: the clear 0x7813E0 frees the narrow string at element +0x04 and then the node).
// Producers not ported yet; only the string is named.
struct SGInterfaceTextRowB
{
    DWORD   dwKey;          // +0x00
    LString strText;        // +0x04
    DWORD   adw20[2];       // +0x20 .. +0x27
};
C_ASSERT(sizeof(SGInterfaceTextRowB) == 0x28);
C_ASSERT(offsetof(SGInterfaceTextRowB, strText) == 0x04);
