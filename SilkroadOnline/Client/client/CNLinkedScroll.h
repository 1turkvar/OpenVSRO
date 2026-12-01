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
};
C_ASSERT(offsetof(SScrollLinkTarget, backRef) == 0x348);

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
    // Returns the previously linked target pointer (as the original does), or the range-refresh result
    // when a new target was set.
    virtual int SetLinkedScroll(SScrollLinkTarget* pLinked);

    // Slots 1-3 are __purecall in the original table: unimplemented interface entries, prototypes
    // unknown. Declared pure so the compiler emits __purecall, matching the original vftable exactly.
    virtual void PureVirtualSlot1() = 0;  // vslot 1
    virtual void PureVirtualSlot2() = 0;  // vslot 2
    virtual void PureVirtualSlot3() = 0;  // vslot 3

public:
    SScrollLinkTarget* m_pLinked;         // +0x04
};
C_ASSERT(offsetof(CNLinkedScroll, m_pLinked) == 0x04);
