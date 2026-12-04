#pragma once

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

// SCameraView: a typed-vtable view of the video object (pointer global 0x0110F7EC; the CGFXVideo3d
// instance, vftable 0xE0963C; unported). Only the slots the ported code calls are modelled: the scene
// bracket CGFXMainFrame::RenderProcess drives and the projection CICharactor::DrawNameLabels uses.
struct SCameraView
{
    struct Vtbl
    {
        void* reserved_00_24[25];                                                       // slots 0..24
        // slot 25 (+0x64, 0xBAED40): device check, Clear, BeginScene. AL = 0 when the frame cannot be
        // drawn (device lost).
        char (__thiscall* BeginScene)(SCameraView* pVideo);
        // slot 26 (+0x68, 0xBAD750): EndScene.
        int  (__thiscall* EndScene)(SCameraView* pVideo);
        // slot 27 (+0x6C, 0xBAD770): Present(source, dest, window, dirty region); 0 when the device was
        // lost.
        int  (__thiscall* Present)(SCameraView* pVideo, const RECT* pSourceRect, const RECT* pDestRect,
                                   HWND hDestWindow, const RGNDATA* pDirtyRegion);
        void* reserved_28_32[5];                                                        // slots 28..32
        // slot 33 (+0x84): project pWorld to screen coordinates (x, y, depth) into *pScreen.
        void (__thiscall* ProjectToScreen)(SCameraView* pCamera, int nZero, D3DXVECTOR3* pScreen,
                                           int nZero2, const D3DXVECTOR3* pWorld, int bOne);
    };
    const Vtbl* vfptr;   // +0x00
};
