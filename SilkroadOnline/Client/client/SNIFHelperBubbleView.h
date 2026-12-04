#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CNIFWnd.h"

// SNIFHelperBubbleView: a view of the sriflib tooltip bubble window CNIFHelperBubbleWindow (unported;
// runtime-class record 0x115E260, CNIFWnd::s_pTooltipWnd 0x111A030 holds the one instance). It is a
// CNIFWnd-derived window, so the view derives from the real CNIFWnd and names only the two fields
// CNIFWnd::ShowTooltip writes/reads. Replace with the real CNIFHelperBubbleWindow once it is ported.
// Never constructed.
struct SNIFHelperBubbleView : public CNIFWnd
{
    BYTE     reserved_348[0x7A0 - 0x348];  // +0x348 .. +0x79F
    CNIFWnd* pTextWnd;                     // +0x7A0 the text child (a list control; ShowTooltip resizes
                                           //        it to 200 x 1 and refills it)
    BYTE     reserved_7A4[0x7B4 - 0x7A4];  // +0x7A4 .. +0x7B3
    CNIFWnd* pTargetWnd;                   // +0x7B4 the window the bubble describes
};

C_ASSERT(offsetof(SNIFHelperBubbleView, pTextWnd)   == 0x7A0);
C_ASSERT(offsetof(SNIFHelperBubbleView, pTargetWnd) == 0x7B4);
