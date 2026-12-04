#pragma once

#include <windows.h>

// SPerFrameObjectView: typed-vtable view of the two engine singletons the outer (login / lobby) screens
// drive by hand every frame -- the entity manager (pointer at 0x0110F7D8, CEntityManager, unported) and
// the object at 0x0110F810 (CGWorld, the terrain / region loader, unported). Both take slot 9 as their per-frame
// update; the entity manager also takes slot 10 as its render. No sizeof claim.
struct SPerFrameObjectView
{
    struct Vtbl
    {
        void* reserved_00_01[2];                                                   // slots 0..1
        // slot 2 (+0x08): scalar deleting destructor (CPSQuit deletes the world with flags 1).
        void* (__thiscall* DeletingDestructor)(SPerFrameObjectView* pObject, unsigned int nFlags);
        void* reserved_03_06[4];                                                   // slots 3..6
        // slot 7 (+0x1C): CGWorld 0xAA1020 returns 1 without reading its argument (CGame::LoadGameData
        // passes 0; the entity manager's slot 7 is CEntityManager::ResetEntityMaps).
        char (__thiscall* ReturnTrue)(SPerFrameObjectView* pObject, int nUnused);
        // slot 8 (+0x20): CGWorld::UnloadRegions 0xAA1FE0 (world only; CPSQuit).
        void (__thiscall* UnloadRegions)(SPerFrameObjectView* pObject);
        // slot 9 (+0x24): per-frame update.
        void (__thiscall* Update)(SPerFrameObjectView* pObject);
        // slot 10 (+0x28): render (entity manager).
        int  (__thiscall* Render)(SPerFrameObjectView* pObject);
    };
    const Vtbl* vfptr;   // +0x00
};
