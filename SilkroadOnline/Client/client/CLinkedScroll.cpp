#include "CLinkedScroll.h"

// 0x6592F0: a CIFScrollBar method (owner CIFScrollBar per the coverage index; its class is a later
// batch). The scroll bar is ECX; the argument is the CLinkedScroll to link, or 0 to unlink. It stores
// the link in the bar's +0x36C back-pointer. Declared as a __thiscall function pointer type because VC8
// forbids __thiscall on a free function.
typedef int(__thiscall* FnScrollBarSetLinkedView)(CIFScrollBar* scrollBar, CLinkedScroll* linkedScroll);
extern FnScrollBarSetLinkedView g_pfnCIFScrollBar_SetLinkedView;  // 0x6592F0 CIFScrollBar::SetLinkedView

// The constructor is not in the seed set; it installs the vptr (compiler-emitted) and zeroes the link.
CLinkedScroll::CLinkedScroll()
{
    m_pScrollBar = 0;
}

// 0x65A5F0
CLinkedScroll::~CLinkedScroll()
{
    // Reinstall the vptr only (compiler-emitted); no field teardown in the original.
}

// 0x65A600 (vftable slot 0)
int CLinkedScroll::SetScrollBar(CIFScrollBar* scrollBar)
{
    // BUG(CL-0984): when the previous bar is null and the new bar is also null, the function falls
    // through to `return result` without ever assigning `result`, returning an uninitialized EAX. The
    // original does the same (result is written only on the detach path); preserved for fidelity.
    int result;

    if ( m_pScrollBar && !scrollBar )
        result = g_pfnCIFScrollBar_SetLinkedView(m_pScrollBar, 0);  // detach the old bar
    m_pScrollBar = scrollBar;
    if ( scrollBar )
        return g_pfnCIFScrollBar_SetLinkedView(scrollBar, this);    // attach the new bar
    return result;
}
