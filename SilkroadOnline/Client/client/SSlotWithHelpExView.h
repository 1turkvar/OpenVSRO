#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CIFSlotWithHelp;

// SSlotWithHelpExView: the NIF host of an item slot (CIFSlotWithHelpEx, RTTI .?AVCIFSlotWithHelpEx@@,
// runtime-class record 0xEEA4D0, base CNIFWnd, sizeof 0x34C; unported). Only the hosted slot after the
// CNIFWnd part is named (CNIFSimpleMsgBox / CNIFMiniConfirm read it when they bind). No sizeof claim.
struct SSlotWithHelpExView
{
    BYTE             reserved_000[0x348];  // +0x000 .. +0x347 the CNIFWnd part
    CIFSlotWithHelp* pSlot;                // +0x348 the hosted item slot
};
C_ASSERT(offsetof(SSlotWithHelpExView, pSlot) == 0x348);
