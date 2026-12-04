#pragma once

// SShadowSlot: one of the ten projected-shadow slots of SWorld (the array SWorld+0x26B7 points at;
// stride 156; no RTTI, the name is ours). Built by SWorld::OnDeviceCreated (0x9EFC60, F6); the
// members below are the ones OnDeviceDeleted (0x9EF470) and SetOption (0xA194A0, option 2) use.

#include <windows.h>
#include <d3d9.h>

struct SShadowSlot
{
    BYTE                abUnrecovered[144];  // +0x00 (F6)
    void*               pFrustum;            // +0x90 from the resource manager (DestroyFrustum)
    IDirect3DTexture9*  pTexture;            // +0x94 the 32x32 shadow texture
    DWORD               dw98;                // +0x98
};

C_ASSERT(FIELD_OFFSET(SShadowSlot, pFrustum) == 0x90);
C_ASSERT(sizeof(SShadowSlot) == 156);
