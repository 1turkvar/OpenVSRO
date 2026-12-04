#pragma once

#include "CIFWnd.h"
#include "CLinkedScroll.h"

// SIFLinkedScrollWndView: a CIFWnd-derived control that also inherits CLinkedScroll at +0x36C (the
// layout of CIFListCtrl / CIFPML / CIFVScrollColumnView, all unported). The title screen links its
// unity-server text (control 72) to the scroll bar 71 through the CLinkedScroll part. Only used to
// reach that base sub-object with a typed cast (never instantiated; abstract like CLinkedScroll).
class SIFLinkedScrollWndView : public CIFWnd, public CLinkedScroll
{
private:
    SIFLinkedScrollWndView();   // not defined
};
