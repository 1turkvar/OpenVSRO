#pragma once

#include <windows.h>

// SAudioDeviceView: the audio device the resource manager hands out (SResourceManagerView slot 11;
// CGame keeps it at +0x4C0 and publishes it in the render context +0x0C). Unported; typed-vtable
// view of the slots CGame calls. No sizeof claim.
struct SAudioDeviceView
{
    struct Vtbl
    {
        void* reserved_00;                                                            // slot 0
        // slot 1 (+0x04): open the device for hWnd (CGame passes 2, 22, 16, 1, 10.0: channels,
        // kHz, bits, and two settings whose roles are not recovered). Nonzero on success.
        int   (__thiscall* Initialize)(SAudioDeviceView* pDevice, HWND hWnd, int nChannels, int nKHz,
                                       int nBits, int nParam4, float fParam5);
        // slot 2 (+0x08): release the device.
        void  (__thiscall* Release)(SAudioDeviceView* pDevice);
        // slot 3 (+0x0C): the 3D distance range (CGame: 100, 300).
        void  (__thiscall* SetDistanceRange)(SAudioDeviceView* pDevice, float fMin, float fMax);
        void* reserved_04;                                                            // slot 4
        // slot 5 (+0x14): the underlying sound object handed to the global audio stream.
        void* (__thiscall* GetSoundObject)(SAudioDeviceView* pDevice);
    };
    const Vtbl* vfptr;   // +0x00
};
