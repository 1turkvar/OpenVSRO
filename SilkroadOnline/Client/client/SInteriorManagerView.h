#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LVector, LString
#include "SInteriorObjectView.h"

// SInteriorManagerView: the world's interior (dungeon object) manager. Its pointer is the packed
// SWorld member at g_World + 0x2376 (global 0x01103CC6; unported). Typed-vtable view of the slot
// CICPlayer::IsSameInterior calls.
struct SInteriorManagerView
{
    struct Vtbl
    {
        void* reserved_00;                                                     // slot 0
        // slot 1 (+0x04): the interior object of index nIndex.
        SInteriorObjectView* (__thiscall* GetInteriorObject)(SInteriorManagerView* pMgr, int nIndex);
        void* reserved_02;                                                     // slot 2
        // slot 3 (+0x0C): the dungeon names (code names; CIF_NPCTalk::AppendTeleportOptions takes
        // entry SInteriorObjectView::GetNameIndex).
        LVector<LString>::Type* (__thiscall* GetDungeonNames)(SInteriorManagerView* pMgr);
    };
    const Vtbl* vfptr;   // +0x00
};
extern SInteriorManagerView* g_pInteriorManager;   // 0x01103CC6 (unaligned SWorld member)
