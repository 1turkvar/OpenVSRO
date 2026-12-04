#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SIFScrollBarView: the CIFScrollBar control (unported; a CIFWnd-derived class, CIFWnd ends at +0x36C)
// as the title screen reads it: the unity-server window's scroll bar (control 71) whose position drives
// the slider 76. Only the fields read are named. No sizeof claim.
struct SIFScrollBarView
{
    BYTE reserved_000[0x3A4];   // +0x000 .. +0x3A3 (CIFWnd + the scroll bar's range / item vector)
    int  nPos;                  // +0x3A4 current position
};
C_ASSERT(offsetof(SIFScrollBarView, nPos) == 0x3A4);
