#pragma once

#include <windows.h>
#include <stddef.h>

class CNLinkedScroll;

// The object a CNLinkedScroll links to keeps a back-reference to the linker at +0x348. That target is
// the CNLinkedScroll subobject's owning control (RTTI records the CNLinkedScroll subobject at complete
// -object +0x348 inside CNIFListCtrl). Only the back-reference word is needed here; the rest of the
// target is opaque, modelled as a reserved span so the field lands at its exact proven offset.
struct SScrollLinkTarget
{
    char            _reserved[0x348];
    CNLinkedScroll* backRef;          // +0x348 (840): back-reference to the linking CNLinkedScroll
    char            _reserved34C[0x24];
    int             nRangeMin;        // +0x370 the scroll range (CNIFScrollBar; UpdateScrollRange)
    int             nRangeMax;        // +0x374
    int             nPageSize;        // +0x378
    int             nPosition;        // +0x37C
};
C_ASSERT(offsetof(SScrollLinkTarget, backRef) == 0x348);
C_ASSERT(offsetof(SScrollLinkTarget, nRangeMin) == 0x370);
C_ASSERT(offsetof(SScrollLinkTarget, nPosition) == 0x37C);

// CNLinkedScroll (RTTI .?AVCNLinkedScroll@@). Abstract root, no base, primary vftable 0xE17C38 with
// 4 slots: slot 0 is the concrete SetLinkedScroll, slots 1-3 are __purecall. The constructor and the
// non-deleting destructor are non-virtual (both only (re)install the vptr). Proven accessed extent is
// 0x08 (vptr + one pointer); the exact total size is not established, so sizeof is not asserted.
class CNLinkedScroll
{
public:
    // 0x479510: install the vftable and clear m_pLinked. (Dead as a standalone body under the
    // no-callers rule, but derived types - e.g. CNIFVerticalScroll - call it.)
    CNLinkedScroll();
    // 0x479520: re-install the vftable only; no field cleanup, no free. Non-virtual.
    ~CNLinkedScroll();

    // 0x479530 (vslot 0): detach the previously linked target (clearing its back-reference only when
    // unlinking), store the new one, point its back-reference at this, and refresh the scroll range.
    // Returns the previously linked target pointer (as the original does) when unlinking, else 0 (the
    // original tail-jumps into UpdateScrollRange, which returns nothing).
    virtual int SetLinkedScroll(SScrollLinkTarget* pLinked);

    // Slots 1-3 are __purecall in the original table. Slot 1 takes the linked bar's position (CNIFListCtrl
    // 0x484BC0, `ret 4`: the first visible row); slots 2 / 3 are the extents UpdateScrollRange reads
    // (thiscall, no argument, int).
    virtual void OnScrollPos(int nPos) = 0;  // vslot 1
    virtual int  GetContentExtent() = 0;  // vslot 2: the whole content (e.g. the row count)
    virtual int  GetVisibleExtent() = 0;  // vslot 3: the part that fits the window

    // 0x479560 (this in ESI): with a linked scroll bar, its range becomes 0 .. max(content -
    // visible, 0) (the page the same), a negative position 0, and the bar is moved to 0, then to
    // content - visible.
    void UpdateScrollRange();

public:
    SScrollLinkTarget* m_pLinked;         // +0x04
};
C_ASSERT(offsetof(CNLinkedScroll, m_pLinked) == 0x04);
