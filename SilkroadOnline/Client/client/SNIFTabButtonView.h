#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CNIFWnd.h"

// SNIFTabButtonView: a view of the sriflib tab button CNIFTabButton (unported; RTTI .?AVCNIFTabButton@@,
// vftable 0xE17EE4, runtime-class record 0x115DFC8). It is a CNIFWnd-derived window, so the view
// derives from the real CNIFWnd and names only the tab-group id CNIFWnd::CollectTabGroup compares and
// the two layout values CNInterfaceResource::ParseInterfaceFile writes.
// Replace with the real CNIFTabButton once it is ported. Never constructed.
struct SNIFTabButtonView : public CNIFWnd
{
    BYTE reserved_348[0x368 - 0x348];   // +0x348 .. +0x367
    int  nGroupId;                      // +0x368 the tab group the button belongs to
    int  nTabParam;                     // +0x36C layout nTabParam (no reader in the ported code)
};

C_ASSERT(offsetof(SNIFTabButtonView, nGroupId)  == 0x368);
C_ASSERT(offsetof(SNIFTabButtonView, nTabParam) == 0x36C);
