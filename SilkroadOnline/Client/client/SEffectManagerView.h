#pragma once

#include <windows.h>
#include <d3dx9math.h>              // D3DXMATRIX
#include "BSLib/PoolStl.h"          // LString
#include "SEffectInstanceView.h"

// SEffectManagerView: the engine effect manager (the render context's +0x24, inlined accessor
// 0xBBDBA0; the EasyFx manager object 0x01119E14, InitializeEasyFx; unported). Typed-vtable view of the slot CICPlayer calls.
struct SEffectManagerView
{
    struct Vtbl
    {
        // slots 0 / 1 (+0x00 / +0x04): the device was reset / is lost (CObjRenderer's
        // RestoreDeviceObjects / InvalidateDeviceObjects).
        void (__thiscall* RestoreDeviceObjects)(SEffectManagerView* pMgr);
        void (__thiscall* InvalidateDeviceObjects)(SEffectManagerView* pMgr);
        // slot 2 (+0x08): start the effect file *pPath; the instance goes to *ppEffect.
        void (__thiscall* CreateEffect)(SEffectManagerView* pMgr, const LString* pPath,
                                        SEffectInstanceView** ppEffect);
        // slots 3 / 4 (+0x0C / +0x10): the view / projection matrix of the frame
        // (CGlobalObj::SetViewProjectionMatrices).
        void (__thiscall* SetViewMatrix)(SEffectManagerView* pMgr, const D3DXMATRIX* pView);
        void (__thiscall* SetProjectionMatrix)(SEffectManagerView* pMgr, const D3DXMATRIX* pProjection);
    };
    const Vtbl* vfptr;   // +0x00
};
