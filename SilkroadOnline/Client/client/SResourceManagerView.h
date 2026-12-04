#pragma once

#include <windows.h>

struct SAudioDeviceView;
struct ISNGDynVB;

// SResourceManagerView: the resource manager of the render context (SRenderContextView +0x1C,
// returned by 0xBC1020 through the inlined accessor 0xBBDA50). Unported; typed-vtable view of the
// slots CGame calls. No sizeof claim.
struct SResourceManagerView
{
    struct Vtbl
    {
        void* reserved_00_10[11];                                                     // slots 0..10
        // slot 11 (+0x2C): the audio device.
        SAudioDeviceView* (__thiscall* GetAudioDevice)(SResourceManagerView* pManager);
        void* reserved_12_14[3];                                                      // slots 12..14
        // slot 15 (+0x3C): create a dynamic vertex buffer ring (CGame: FVF 0x104, stride 24, 1000
        // vertices -- the font / interface ring g_pFontDynVB_EECD74).
        ISNGDynVB* (__thiscall* CreateDynamicVB)(SResourceManagerView* pManager, DWORD dwFVF,
                                                 DWORD dwStride, DWORD dwVertexCount);
        // slot 16 (+0x40): release a ring CreateDynamicVB made (NULL accepted by the callers' flow).
        void (__thiscall* ReleaseDynamicVB)(SResourceManagerView* pManager, ISNGDynVB* pRing);
    };
    const Vtbl* vfptr;   // +0x00
};
