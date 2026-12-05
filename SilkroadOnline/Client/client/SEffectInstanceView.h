#pragma once

#include <windows.h>                    // BYTE, DWORD
#include <d3dx9math.h>                  // D3DXVECTOR3
#include "EngineCommon/EngineMath.h"    // Vector3

// SEffectInstanceView: a running .efp effect of the engine effect manager (SEffectManagerView, the
// render context's +0x24; unported). Typed-vtable view of the slots CICPlayer's absorption particles
// call.
struct SEffectInstanceView
{
    struct Vtbl
    {
        // slot 0: advance the effect to dwTime; 0 once it has finished.
        BYTE (__thiscall* Update)(SEffectInstanceView* pEffect, DWORD dwTime);
        // slot 1 (+0x04): draw.
        void (__thiscall* Render)(SEffectInstanceView* pEffect);
        // slot 2 (+0x08): stop and release the effect.
        void (__thiscall* Release)(SEffectInstanceView* pEffect);
        void* reserved_03;                                                         // slot 3
        // slot 4 (+0x10): CreateAbsorptionParticles passes 1.
        void (__thiscall* SetLoop)(SEffectInstanceView* pEffect, int bLoop);
        void* reserved_05;                                                         // slot 5
        // slot 6 (+0x18): move by the region-change offset (the CIObject slot-14 argument).
        void (__thiscall* Translate)(SEffectInstanceView* pEffect, const D3DXVECTOR3* pOffset);
        // slot 7 (+0x1C): place the effect by a world transform (CIDecoDamageEffect passes the attacker's
        // model matrix with the effect origin in its translation row).
        void (__thiscall* SetTransform)(SEffectInstanceView* pEffect, const D3DXMATRIX* pTransform);
        // slot 8 (+0x20): place the effect at *pPos.
        void (__thiscall* SetPosition)(SEffectInstanceView* pEffect, const Vector3* pPos);
        // slot 9 (+0x24): the effect's alpha (255 = opaque); CIDecoDamageEffect::IsRunning sets 255 every frame,
        // CIDecoSkill::UpdateActiveEffects passes the byte at SActiveEffect +0x10.
        void (__thiscall* SetAlpha)(SEffectInstanceView* pEffect, int nAlpha);
        // slot 10 (+0x28): the effect's scale (CIDecoStopObj::LoadEffect passes the owner's scale).
        void (__thiscall* SetScale)(SEffectInstanceView* pEffect, float fScale);
    };
    const Vtbl* vfptr;   // +0x00
};
