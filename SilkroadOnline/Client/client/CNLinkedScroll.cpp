#include "CNLinkedScroll.h"

// 0x479560: helper that recomputes the linked scroll range from the content extent after a link change.
// Owner is unresolved in the index ('?'); prototype takes no arguments and returns an int in the original.
// Declared as a plain extern so the call reproduces the original direct call; the body lands with its owner.
extern int UpdateScrollRangeFromExtent();

// 0x479510
CNLinkedScroll::CNLinkedScroll()
{
    // mov [this], &vftable ; mov [this+4], 0 ; return this
    m_pLinked = 0;
}

// 0x479520
CNLinkedScroll::~CNLinkedScroll()
{
    // Re-install the vftable only (mov [this], &vftable). No field cleanup, no free.
}

// 0x479530
int CNLinkedScroll::SetLinkedScroll(SScrollLinkTarget* pLinked)
{
    SScrollLinkTarget* pOld = m_pLinked;
    // Only clear the old target's back-reference when this is an unlink (new target is null).
    if ( pOld && !pLinked )
        pOld->backRef = 0;
    m_pLinked = pLinked;
    if ( pLinked )
    {
        pLinked->backRef = this;
        return UpdateScrollRangeFromExtent();
    }
    return (int)pOld;
}
