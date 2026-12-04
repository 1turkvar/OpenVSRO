#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SIFScrollBarView: the CIFScrollBar control (unported; a CIFWnd-derived class, CIFWnd ends at +0x36C)
// as the title screen reads it: the unity-server window's scroll bar (control 71) whose position drives
// the slider 76. Only the fields read are named. No sizeof claim.
struct SIFScrollBarView
{
    BYTE reserved_000[0x394];   // +0x000 .. +0x393 (CIFWnd + the scroll bar's item vector)
    int  nRangeMin;             // +0x394 first position
    int  nRangeMax;             // +0x398 position range end (CPSTitle::OnCreate gives the slider max - 4)
    BYTE reserved_39C[4];       // +0x39C
    int  nLineStep;             // +0x3A0 position step (inline getter 0x6592E0)
    int  nPos;                  // +0x3A4 current position
};
C_ASSERT(offsetof(SIFScrollBarView, nRangeMin) == 0x394);
C_ASSERT(offsetof(SIFScrollBarView, nRangeMax) == 0x398);
C_ASSERT(offsetof(SIFScrollBarView, nLineStep) == 0x3A0);
C_ASSERT(offsetof(SIFScrollBarView, nPos)      == 0x3A4);
