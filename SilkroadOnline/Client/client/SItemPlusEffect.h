#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LString

// SItemPlusEffect (no RTTI; name ours): the glow effect of an item at one plus value, the record the
// global-id map (g_globalIdHashMap, 0x0110AF80) returns for (item id, plus) (FindItemVisualEffect
// 0xA93900). CCObjCharacter::ApplyItemVisualEffects hands it to the engine model
// (ICompoundObj::ConfigureGeometryEffect, slot 50): the blocks by address, the bytes and the dword by
// value. Only the fields read there are laid out; the record continues past +0x48 (no sizeof claim).
struct SItemPlusEffect
{
    DWORD   dwUnknown00;     // +0x00
    BYTE    abBlock04[0x08]; // +0x04 passed by address (slot 50 argument 2)
    LString strName0C;       // +0x0C passed by address (argument 3)
    BYTE    byParam28;       // +0x28 argument 4
    BYTE    byParam29;       // +0x29 argument 5
    BYTE    abPad2A[2];      // +0x2A
    BYTE    abBlock2C[0x0C]; // +0x2C passed by address (argument 6)
    BYTE    abBlock38[0x0C]; // +0x38 passed by address (argument 7)
    DWORD   dwParam44;       // +0x44 argument 8
    BYTE    byParam48;       // +0x48 argument 9
};

C_ASSERT(offsetof(SItemPlusEffect, abBlock04) == 0x04);
C_ASSERT(offsetof(SItemPlusEffect, strName0C) == 0x0C);
C_ASSERT(offsetof(SItemPlusEffect, byParam28) == 0x28);
C_ASSERT(offsetof(SItemPlusEffect, abBlock2C) == 0x2C);
C_ASSERT(offsetof(SItemPlusEffect, abBlock38) == 0x38);
C_ASSERT(offsetof(SItemPlusEffect, dwParam44) == 0x44);
C_ASSERT(offsetof(SItemPlusEffect, byParam48) == 0x48);
