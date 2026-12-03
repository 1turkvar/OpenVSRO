#pragma once

#include <windows.h>

struct SCompoundBounds;

// SWorldRegionView: a minimal typed view of the region object the unported SWorld (g_World, 0x1101950)
// returns from its vtable slot 8 (FindRegion). Only the one slot CIObject::Render calls is modelled,
// in the repo's typed-vtable view idiom (the region class itself is not ported). Replace with the real
// region class once SWorld is ported.
struct SWorldRegionView
{
    struct Vtbl
    {
        void* reserved_00_04[5];                                                         // slots 0..4
        // slot 5 (+0x14): nonzero when the world-space box is inside the view (frustum/region test).
        int (__thiscall* IsBoxVisible)(SWorldRegionView* pRegion, const SCompoundBounds* pBox);
    };
    const Vtbl* vfptr;   // +0x00
};
