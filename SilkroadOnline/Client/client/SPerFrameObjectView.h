#pragma once

#include <windows.h>

// SPerFrameObjectView: typed-vtable view of the two engine singletons the outer (login / lobby) screens
// drive by hand every frame -- the entity manager (pointer at 0x0110F7D8, CEntityManager, unported) and
// the object at 0x0110F810 (the terrain / region manager, unported). Both take slot 9 as their per-frame
// update; the entity manager also takes slot 10 as its render. No sizeof claim.
struct SPerFrameObjectView
{
    struct Vtbl
    {
        void* reserved_00_08[9];                                                   // slots 0..8
        // slot 9 (+0x24): per-frame update.
        void (__thiscall* Update)(SPerFrameObjectView* pObject);
        // slot 10 (+0x28): render (entity manager).
        int  (__thiscall* Render)(SPerFrameObjectView* pObject);
    };
    const Vtbl* vfptr;   // +0x00
};
