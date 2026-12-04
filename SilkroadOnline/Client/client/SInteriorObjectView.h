#pragma once

#include <windows.h>

// SInteriorObjectView: an interior (dungeon) object of the world's interior manager
// (SInteriorManagerView::GetInteriorObject; unported). Typed-vtable view of the slot CICPlayer calls.
struct SInteriorObjectView
{
    struct Vtbl
    {
        void* reserved_00_01[2];                                               // slots 0..1
        // slot 2 (+0x08): the id of the dungeon the object belongs to.
        int (__thiscall* GetDungeonId)(SInteriorObjectView* pObject);
    };
    const Vtbl* vfptr;   // +0x00
};
