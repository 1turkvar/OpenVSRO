#pragma once

// SModelNameEntry: one entry of SWorld's object name table (the vector at SWorld+0x272D; no RTTI,
// the name is ours). SWorld::RegisterWorldObject (0xA284D0) appends a name it does not find
// (case-insensitively) and files the placement under the entry's index. 32 bytes (element destroy
// loop 0xA05510: the string at +0).

#include <windows.h>

#include "BSLib/PoolStl.h"   // LString

struct SModelNameEntry
{
    LString     strName;    // +0x00 the object's code name
    DWORD       dwValue;    // +0x1C 0 when RegisterWorldObject adds it
};

C_ASSERT(sizeof(SModelNameEntry) == 0x20);
