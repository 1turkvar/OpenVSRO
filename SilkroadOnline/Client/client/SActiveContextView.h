#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3dx9math.h>   // D3DXVECTOR3

class CProcess;
struct SGWndRuntimeClass;

// SActiveContextView: the object the global pointer 0x0110F7D0 holds -- the main frame
// (CGFXMainFrame, primary vftable 0xE09194; the CGame instance at run time), unported; other modules
// keep it as an untyped pointer. Only the members the ported code uses are named: the process
// switch (vtable slot 10 SetNextProcess 0xBA3F40, current / next process), the window handle
// (getter 0xBA3CA0) and the camera position CICPlayer's distance index reads. No sizeof claim.
struct SActiveContextView
{
    struct Vtbl
    {
        void* reserved_00_09[10];                                                      // slots 0..9
        // slot 10 (+0x28, 0xBA3F40 SetNextProcess): drop the queued next process; with a class record,
        // create the next process window (CreateFullscreenWindow 0xBA3C40) into pNextProcess; with
        // NULL, destroy the current process now (CGWnd::DestroyWnd) and clear it.
        CProcess* (__thiscall* SetNextProcess)(SActiveContextView* pMainFrame, SGWndRuntimeClass* pClass);
    };

    const Vtbl* vfptr;                  // +0x000
    BYTE        reserved_004[0x20];     // +0x004 .. +0x023 (CObjChild timer part, CMsgHandler vptr)
    CProcess*   pProcess;               // +0x024 current process (screen)
    CProcess*   pNextProcess;           // +0x028 queued process; made current by the next ProcessFrame
    BYTE        reserved_02C[0x08];     // +0x02C .. +0x033
    HWND        hWnd;                   // +0x034 the game window (getter 0xBA3CA0)
    BYTE        reserved_038[0x308];    // +0x038 .. +0x33F
    D3DXVECTOR3 vCameraPos;             // +0x340
};
C_ASSERT(offsetof(SActiveContextView, pProcess)     == 0x024);
C_ASSERT(offsetof(SActiveContextView, pNextProcess) == 0x028);
C_ASSERT(offsetof(SActiveContextView, hWnd)         == 0x034);
C_ASSERT(offsetof(SActiveContextView, vCameraPos)   == 0x340);
extern SActiveContextView* g_pActiveContextView;   // 0x0110F7D0
