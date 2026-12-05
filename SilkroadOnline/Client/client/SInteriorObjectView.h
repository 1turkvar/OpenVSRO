#pragma once

#include <windows.h>

// SInteriorObjectView: an interior (dungeon) object of the world's interior manager
// (SInteriorManagerView::GetInteriorObject; unported). Typed-vtable view of the slot CICPlayer calls.
struct SInteriorObjectView
{
    struct Vtbl
    {
        void* reserved_00;                                                     // slot 0
        // slot 1 (+0x04): the index of the object's name in SInteriorManagerView::GetDungeonNames.
        int (__thiscall* GetNameIndex)(SInteriorObjectView* pObject);
        // slot 2 (+0x08): the id of the dungeon the object belongs to.
        int (__thiscall* GetDungeonId)(SInteriorObjectView* pObject);
    };
    const Vtbl* vfptr;   // +0x00
};
