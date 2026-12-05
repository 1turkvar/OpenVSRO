#pragma once

#include <windows.h>
#include <stddef.h>
#include <string.h>   // memset

// SScriptLetterbox: the cinema bars of a CGScript (+0x1C4; no RTTI, name ours): two screen quads drawn as
// pre-transformed triangle fans. UpdateLetterbox (0x504550) slides them each frame; Render draws them
// while bVisible. sizeof 0xF4.
struct SScriptLetterbox
{
    // One pre-transformed vertex of a bar (XYZRHW, diffuse, one texture coordinate; 28 bytes).
    struct SVertex
    {
        float x, y, z, rhw;
        DWORD dwColor;
        float u, v;
    };

    // 0x5071F0 (the constructor) / 0x504520 (index ResetState0xF4): everything 0.
    SScriptLetterbox() { Reset(); }
    void Reset()
    {
        dw00 = 0;
        dw04 = 0;
        dw08 = 0;
        dw0C = 0;
        bVisible = 0;
        memset(aTop, 0, sizeof(aTop) + sizeof(aBottom));
    }

    DWORD   dw00;             // +0x00 the slide state UpdateLetterbox / SetLetterboxTarget (0x503DF0) keep
    DWORD   dw04;             // +0x04
    DWORD   dw08;             // +0x08
    DWORD   dw0C;             // +0x0C
    BYTE    bVisible;         // +0x10 the bars are drawn
    BYTE    abyPad11[3];
    SVertex aTop[4];          // +0x14 the upper bar
    SVertex aBottom[4];       // +0x84 the lower bar
};

C_ASSERT(sizeof(SScriptLetterbox::SVertex) == 28);
C_ASSERT(offsetof(SScriptLetterbox, bVisible) == 0x10);
C_ASSERT(offsetof(SScriptLetterbox, aTop)     == 0x14);
C_ASSERT(offsetof(SScriptLetterbox, aBottom)  == 0x84);
C_ASSERT(sizeof(SScriptLetterbox) == 0xF4);

// 0x504550 (index UpdateLetterbox; unported): slide the bars by dwDeltaMs.
extern void (__thiscall* SScriptLetterbox_Update)(SScriptLetterbox* pLetterbox, DWORD dwDeltaMs);   // 0x504550
// 0x51F320 (a shared code tail CGScript::Render jumps to; unported): draw the two bars when visible,
// then restore the render states.
extern void (__thiscall* SScriptLetterbox_Draw)(SScriptLetterbox* pLetterbox);                     // 0x51F320
