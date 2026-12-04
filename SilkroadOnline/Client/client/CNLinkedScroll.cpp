#include "CNLinkedScroll.h"

// The linked scroll bar (CNIFScrollBar, unported; thiscall member as a typed pointer).
extern void (__thiscall* CNIFScrollBar_SetPosition)(SScrollLinkTarget* pScrollBar, int nPosition);   // 0x478960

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
        UpdateScrollRange();
        return 0;
    }
    return (int)pOld;
}

// 0x479560
void CNLinkedScroll::UpdateScrollRange()
{
    if (!m_pLinked)
        return;
    const int nVisible = GetVisibleExtent();
    const int nContent = GetContentExtent();
    const int nRange = nContent - nVisible;
    const int nMax = nRange < 0 ? 0 : nRange;
    int nPosition = m_pLinked->nPosition;
    if (nPosition < 0)
        nPosition = 0;
    m_pLinked->nRangeMin = 0;
    m_pLinked->nRangeMax = nMax;
    m_pLinked->nPageSize = nMax;
    m_pLinked->nPosition = nPosition;
    CNIFScrollBar_SetPosition(m_pLinked, 0);
    CNIFScrollBar_SetPosition(m_pLinked, nRange);
}
