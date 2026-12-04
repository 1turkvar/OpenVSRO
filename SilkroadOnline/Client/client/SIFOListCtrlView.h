#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SIFOListCtrlView: the CIFOListCtrl control (unported; a CIFWnd-derived multi-column list, CIFWnd ends
// at +0x36C) as the title screen reads it: its server list (control 51). Only the fields read are
// named. No sizeof claim. The member functions the title screen calls are typed externs in
// CPSTitle.cpp (CIFOListCtrl_*).
struct SIFOListCtrlView
{
    BYTE reserved_000[0x37C];   // +0x000 .. +0x37B (CIFWnd + the list's columns / textures)
    int  nRowCount;             // +0x37C rows in the list
    BYTE reserved_380[4];       // +0x380
    int  nVisibleRows;          // +0x384 rows shown at once (the slider range is the rest)
    int  nSelectedRow;          // +0x388 -1: none
};
C_ASSERT(offsetof(SIFOListCtrlView, nRowCount)    == 0x37C);
C_ASSERT(offsetof(SIFOListCtrlView, nVisibleRows) == 0x384);
C_ASSERT(offsetof(SIFOListCtrlView, nSelectedRow) == 0x388);
