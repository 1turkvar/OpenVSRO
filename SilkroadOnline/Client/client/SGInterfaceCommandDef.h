#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SGInterfaceCommandDef: the value of CGInterface's command map at +0x668 (LMap<BYTE, this>, node 80
// bytes: key at node +0x0C, value at +0x10; isnil flag at +0x4D). FindCommandBinding 0x787DB0 reads
// the two flag bytes and copies both strings. Filled from config\command.txt (LoadCommandDefinitions
// 0x78BB50).
struct SGInterfaceCommandDef
{
    BYTE     byFlag0;       // +0x00
    BYTE     byFlag1;       // +0x01
    BYTE     abyPad02[2];   // +0x02
    LWString strCommand;    // +0x04
    LWString strArgument;   // +0x20
};
C_ASSERT(sizeof(SGInterfaceCommandDef) == 0x3C);
C_ASSERT(offsetof(SGInterfaceCommandDef, strCommand)  == 0x04);
C_ASSERT(offsetof(SGInterfaceCommandDef, strArgument) == 0x20);
