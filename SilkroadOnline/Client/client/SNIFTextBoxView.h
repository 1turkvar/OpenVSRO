#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CNIFWnd.h"

// SNIFTextBoxView: a view of the sriflib text box CNIFTextBox (unported; runtime-class record
// 0x115E070, a list-control-style window: CNIFListCtrl::ClearItems 0x4847F0 and the line-list clear
// 0x4813E0 run on it). It is a CNIFWnd-derived window, so the view derives from the real CNIFWnd and
// names only the field CNInterfaceManager::CreateInterfaceWindow writes. Replace with the real
// CNIFTextBox once it is ported. Never constructed.
struct SNIFTextBoxView : public CNIFWnd
{
    BYTE reserved_348[0x374 - 0x348];   // +0x348 .. +0x373
    int  nLineHeight;                   // +0x374 line height (layout nLineHeight, default 23)
};

C_ASSERT(offsetof(SNIFTextBoxView, nLineHeight) == 0x374);
