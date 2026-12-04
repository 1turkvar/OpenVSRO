#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SFrPvpWndView: the free-PVP window (interface window 187, res_ui\frpvp.2dt; CGInterface getter
// 0x799A10; unported). Only the button group its +0x348 holds (inlined getter 0x5A4E50) is named: the
// receiver of the cape button setters 0x5A5330 .. 0x5A53B0 and 0x5A54E0. No sizeof claim.
struct SFrPvpWndView
{
    BYTE  reserved_000[0x348];  // +0x000 .. +0x347
    void* pCapeButtons;         // +0x348
};
C_ASSERT(offsetof(SFrPvpWndView, pCapeButtons) == 0x348);
