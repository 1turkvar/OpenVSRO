#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"

// SIFHelperBubbleView: a view of the tooltip bubble window CIFHelperBubbleWindow (unported; the
// interface keeps it at CGInterface+0x730). It is a CIFWnd-derived window, so the view derives from the
// real CIFWnd and names only the two fields CIFWnd::ShowTooltip writes/reads. Replace with the real
// CIFHelperBubbleWindow once it is ported. Never constructed.
struct SIFHelperBubbleView : public CIFWnd
{
    BYTE   reserved_36C[0x7C4 - 0x36C];   // +0x36C .. +0x7C3
    CGWnd* pTextWnd;                       // +0x7C4 the text child (ShowTooltip resizes it to 200 x 1)
    BYTE   reserved_7C8[0x7DC - 0x7C8];   // +0x7C8 .. +0x7DB
    CIFWnd* pTargetWnd;                    // +0x7DC the window the bubble describes
};

C_ASSERT(offsetof(SIFHelperBubbleView, pTextWnd)   == 0x7C4);
C_ASSERT(offsetof(SIFHelperBubbleView, pTargetWnd) == 0x7DC);
