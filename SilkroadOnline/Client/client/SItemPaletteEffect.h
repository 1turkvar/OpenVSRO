#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LString

// SItemPaletteEffect (no RTTI; name ours): one palette effect of an item model, an element of the
// LVector the global-id map returns for an item id (FindGlobalCharMapValue 0xA93A80; element stride
// 0x4C from the iterator increment 0x9E37A0). TryEquipItemByName hands every element to the engine
// model (ICompoundObj::ConfigurePaletteModifier, slot 51) for a rare item. The two strings and the
// leading block are passed by address; their roles inside the engine are not recovered.
struct SItemPaletteEffect
{
    float   fParam;          // +0x00 passed by value (slot 51 argument 7)
    BYTE    abBlock04[0x0C]; // +0x04 passed by address (argument 5)
    LString strName10;       // +0x10 passed by address (argument 3)
    LString strName2C;       // +0x2C passed by address (argument 4)
    BYTE    byMinPlus;       // +0x48 the plus range the effect applies to (CCObjCharacter::
    BYTE    byMaxPlus;       // +0x49  ApplyItemVisualEffects: byMinPlus <= plus <= byMaxPlus)
    BYTE    abPad4A[2];      // +0x4A
};

C_ASSERT(offsetof(SItemPaletteEffect, abBlock04)   == 0x04);
C_ASSERT(offsetof(SItemPaletteEffect, strName10)   == 0x10);
C_ASSERT(offsetof(SItemPaletteEffect, strName2C)   == 0x2C);
C_ASSERT(offsetof(SItemPaletteEffect, byMinPlus)   == 0x48);
C_ASSERT(offsetof(SItemPaletteEffect, byMaxPlus)   == 0x49);
C_ASSERT(sizeof(SItemPaletteEffect) == 0x4C);
