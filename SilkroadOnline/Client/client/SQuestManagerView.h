#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap

class CQuestManager;

// SQuestManagerView: the parts of the unported CQuestManager (new 0x40, owned by CICPlayer at +0x20D0)
// that CICPlayer uses inline: the deleting destructor (OnDestroy) and the map at +0x10 that the
// inlined accessor 0x8B5DD0 returns: one entry per NPC GID that has a quest for the local character
// (24-byte nodes, the key at node +0x0C); only the keys are read here, so the value is left untyped.
// No sizeof claim.
struct SQuestManagerView
{
    typedef LMap<DWORD, void*>::Type NpcQuestMap;

    struct Vtbl
    {
        // slot 0: the scalar deleting destructor (flags 1 frees the 0x40 block).
        void (__thiscall* DeletingDestructor)(SQuestManagerView* pMgr, unsigned int nFlags);
    };

    const Vtbl* vfptr;              // +0x00
    BYTE        reserved_04[0x0C];  // +0x04 .. +0x0F
    NpcQuestMap npcQuests;          // +0x10 NPC GID -> its quest entry

    static SQuestManagerView* From(CQuestManager* pMgr) { return reinterpret_cast<SQuestManagerView*>(pMgr); }
};
C_ASSERT(offsetof(SQuestManagerView, npcQuests) == 0x10);
