#pragma once

#include <windows.h>

// SGInterfaceRecord1C: a 0x1C-byte plain record of CGInterface: the element of the list at +0x4DC
// (list node 36 bytes, cleared by 0x53FE40 without element destructors) and the value of the hash
// map at +0x674 (list node 40 bytes: DWORD key + this). Producers (OnTimer, the binding loader) are
// not ported yet; the fields are unnamed.
struct SGInterfaceRecord1C
{
    DWORD adw[7];           // +0x00 .. +0x1B
};
C_ASSERT(sizeof(SGInterfaceRecord1C) == 0x1C);
