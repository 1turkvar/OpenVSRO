#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SStateHandlerSlot (0x14, no RTTI; name ours): the per-state scratch record of a character state.
// CICharactor keeps 16 of them (+0x51C, one per bit of m_wActiveStates). Before a state handler of
// the global table runs (CICharactor::Update, OnAnimationEvent, LeaveState), the character points
// m_pCurrentStateSlot (+0x518) at the slot of that state, so the handler finds its own data there.
// The constructor sets nTimer of every slot to -1; the other fields belong to the handlers.
struct SStateHandlerSlot
{
    DWORD adwData[4];   // +0x00 handler data
    int   nTimer;       // +0x10 -1 after construction
};

C_ASSERT(sizeof(SStateHandlerSlot) == 0x14);
C_ASSERT(offsetof(SStateHandlerSlot, nTimer) == 0x10);
