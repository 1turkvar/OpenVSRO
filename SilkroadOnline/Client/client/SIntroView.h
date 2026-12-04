#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LVector

// SIntroView: the CIntro object at 0x00EE7BE8 (unported): the intro camera path / movie of the title
// screen. Only the members the title screen uses are named: the intro camera keys (accessor 0x56A990
// inlined) and the movie pointer it polls (accessor 0x56A940 inlined). No sizeof claim (used only by
// address).
struct SIntroView
{
    // One key of the intro camera path (element of cameraKeys; pointed to, not owned here).
    struct SCameraKey
    {
        float       fTime;          // +0x00 seconds from the start
        DWORD       reserved_04;    // +0x04
        D3DXVECTOR3 vPosition;      // +0x08
        float       afTrack[4];     // +0x14 pitch, yaw, roll, distance
    };

    // The intro movie (class unidentified; released by CIntro::ReleaseMovie 0x56A950).
    struct SMovie
    {
        struct Vtbl
        {
            void* reserved_00_11[12];                       // slots 0..11
            // slot 12 (+0x30): per-frame update (CPSTitle::Update calls it every frame while it exists).
            void (__thiscall* Update)(SMovie* pMovie);
        };
        const Vtbl* vfptr;   // +0x00
    };

    BYTE    reserved_00[0x3C];                    // +0x00
    LVector<SCameraKey*>::Type cameraKeys;        // +0x3C intro camera path (CPSTitle::ResetLoginView)
    BYTE    reserved_4C[0x0C];                    // +0x4C
    SMovie* pMovie;                               // +0x58  NULL when no movie plays
};
C_ASSERT(offsetof(SIntroView::SCameraKey, vPosition) == 0x08);
C_ASSERT(offsetof(SIntroView::SCameraKey, afTrack)   == 0x14);
C_ASSERT(offsetof(SIntroView, cameraKeys) == 0x3C);
C_ASSERT(offsetof(SIntroView, pMovie) == 0x58);
