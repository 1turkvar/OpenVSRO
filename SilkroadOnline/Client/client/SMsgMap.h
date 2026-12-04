#pragma once

#include <stddef.h>   // offsetof
#include "SMsgMapEntry.h"

// SMsgMap: a CObjChild-family message map (8 bytes), the object CObjChild slot 3
// (GetSharedDispatchMetadata) returns: the base class's map and the class's own entry table
// (e.g. CIFWnd 0xD9E6CC = {CObjChild's map 0xE08E2C, entries 0xEB6A68}).
// CObjChild::DispatchMessageToHandlers (0xB92790) searches the own entries first, then the base
// maps. Struct and member names are ours.
struct SMsgMap
{
    const SMsgMap*      pBaseMap;   // +0x00 NULL for the root map
    const SMsgMapEntry* pEntries;   // +0x04 ends with an entry whose nSig is 0
};

C_ASSERT(sizeof(SMsgMap) == 8);
C_ASSERT(offsetof(SMsgMap, pEntries) == 4);
