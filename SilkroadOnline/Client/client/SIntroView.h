#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SIntroView: the CIntro object at 0x00EE7BE8 (unported): the intro camera path / movie of the title
// screen. Only the movie pointer the title screen polls is named (accessor 0x56A940 inlined). No sizeof
// claim (used only by address).
struct SIntroView
{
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

    BYTE    reserved_00[0x58];   // +0x00
    SMovie* pMovie;              // +0x58  NULL when no movie plays
};
C_ASSERT(offsetof(SIntroView, pMovie) == 0x58);
