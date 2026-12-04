#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3dx9math.h>   // D3DXVECTOR3

// SActiveContextView: the object the global pointer 0x0110F7D0 holds (unported; other modules keep it
// as an untyped pointer). Only the camera position CICPlayer's distance index reads is named. No
// sizeof claim.
struct SActiveContextView
{
    BYTE        reserved_000[0x340];    // +0x000 .. +0x33F
    D3DXVECTOR3 vCameraPos;             // +0x340
};
C_ASSERT(offsetof(SActiveContextView, vCameraPos) == 0x340);
extern SActiveContextView* g_pActiveContextView;   // 0x0110F7D0
