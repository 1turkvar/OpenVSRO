#pragma once

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

// SCameraView: a typed-vtable view of the game camera (pointer global 0x0110F7EC; unported). Only the
// projection slot CICharactor::DrawNameLabels calls is modelled.
struct SCameraView
{
    struct Vtbl
    {
        void* reserved_00_32[33];                                                       // slots 0..32
        // slot 33 (+0x84): project pWorld to screen coordinates (x, y, depth) into *pScreen.
        void (__thiscall* ProjectToScreen)(SCameraView* pCamera, int nZero, D3DXVECTOR3* pScreen,
                                           int nZero2, const D3DXVECTOR3* pWorld, int bOne);
    };
    const Vtbl* vfptr;   // +0x00
};
