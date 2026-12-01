#pragma once

#include <windows.h>

// CLinkedScroll (RTTI .?AVCLinkedScroll@@, vftable 0x00D9F8A8, 4 slots). Polymorphic root, no base,
// object extent 0x08 (vptr + one scroll-bar link). Abstract: slots 1-3 are pure. It is inherited (at
// +0x36C) by CIFVScrollColumnView / CIFListCtrl / CIFPML beside CIFWnd; those are consumers, not bases.
class CIFScrollBar;  // the linked scroll bar; its definition is a later batch

class CLinkedScroll
{
public:
    // The constructor (not in the seed set) installs the vptr and zeroes m_pScrollBar.
    CLinkedScroll();

    // 0x65A5F0: non-virtual destructor; only reinstalls the vptr (no field teardown).
    ~CLinkedScroll();

    // 0x65A600 (vftable slot 0): detach the previous bar when clearing, store the new bar, and attach it.
    virtual int SetScrollBar(CIFScrollBar* scrollBar);

    // vftable slots 1-3: pure in CLinkedScroll; derived classes supply the bodies.
    virtual int GetContentExtent() = 0;  // slot 1 (0x00D9F8AC); callers consume EAX in a subtraction
    virtual int VirtualSlot2() = 0;      // slot 2 (0x00D9F8B0)
    virtual int VirtualSlot3() = 0;      // slot 3 (0x00D9F8B4)

public:
    CIFScrollBar* m_pScrollBar;  // +0x04  the linked scroll bar, or null
};

C_ASSERT(sizeof(CLinkedScroll) == 0x08);
