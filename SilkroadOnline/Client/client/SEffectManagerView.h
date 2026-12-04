#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"          // LString
#include "SEffectInstanceView.h"

// SEffectManagerView: the engine effect manager (the render context's +0x24, inlined accessor
// 0xBBDBA0; unported). Typed-vtable view of the slot CICPlayer calls.
struct SEffectManagerView
{
    struct Vtbl
    {
        void* reserved_00_01[2];                                                   // slots 0..1
        // slot 2 (+0x08): start the effect file *pPath; the instance goes to *ppEffect.
        void (__thiscall* CreateEffect)(SEffectManagerView* pMgr, const LString* pPath,
                                        SEffectInstanceView** ppEffect);
    };
    const Vtbl* vfptr;   // +0x00
};
