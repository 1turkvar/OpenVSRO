#include "CGWnd.h"
#include "CGWndBase.h"
#include <stddef.h>

// CGWnd class-metadata globals (real type/owner unresolved in G9); declared extern so CGWnd asserts no
// false ownership. Their defining batch supplies the storage.
extern BYTE  g_cgwndMetaRecord_110F94C;   // 0x0110F94C  CGWnd class-metadata record (slot 0 returns &it)
extern DWORD g_cgwndMetaValue_110F958;    // 0x0110F958  CGWnd class-metadata value  (slot 1 returns it)

// Process-global "active window" trackers that ~CGWnd clears when they still name this object. Only the
// focus/current role (0x0110F5FC) is proven: CGWnd::ExchangeCurrentGlobalWindow swaps it and fires event
// 0x4007, and input routing falls through to it on a hit-test miss. The other two roles are inferred
// from the destructor grouping, not proven; named by best evidence and noted. Their storage lives in the
// defining batch; this symbol is shared with CGWndBase (s_pFocusWindow).
extern void* s_pFocusWindow;      // 0x0110F5FC  current/focus window (proven)
extern void* s_pCaptureWindow;    // 0x0110F600  inferred: mouse-capture window
extern void* s_pHoverWindow;      // 0x0110F604  inferred: hover/last-hit window

// Deferred callees that live in other batches (VC8 forbids __thiscall on a free function, so each
// __thiscall callee is a function pointer of the exact __thiscall type; unresolved in the FAST lib).
extern int  ForwardWindowCall(int dx, int dy);   // 0xB90DB0 (free): translate the child subtree by (dx,dy)

// 0xB8F150 CGWnd::DispatchMessageBubbleToParent (free __thiscall): post the packed geometry message to
// the window system. Shared symbol with CGWndBase.cpp.
extern int (__thiscall* DispatchMessageBubbleToParent)(void* self, int zero, int flags, void* pMsg, void* pOne);

// CGWndBase::ApplyAnchoring (0xB90E30, non-virtual member) re-anchors one child to the new extent;
// called directly on the child below.

// slot 0 (0x571900)
void* CGWnd::GetClassMetadataAddress()
{
    return &g_cgwndMetaRecord_110F94C;
}

// slot 1 (0x571910)
int CGWnd::GetClassMetadataValue()
{
    return (int)g_cgwndMetaValue_110F958;
}

// slot 12 (0xB9D7E0)
void CGWnd::UpdateChildrenAndOrder()
{
    // Empty hook (single `retn`).
}

#pragma warning(push)
#pragma warning(disable: 4700 4701)   // the disabled-gate path returns EAX untouched (original)
// slot 13 (0xB9D850)
int CGWnd::DispatchEnabledPhases()
{
    // BUG(CL-0982): with the constructor default draw-dispatch gate (+0x61 == 1) this immediately
    // calls itself (slot 13), so a bare CGWnd recurses until the stack overflows; only a derived
    // override of slot 13 breaks the recursion. Also, on the disabled path (+0x61 == 0) the function
    // returns without setting EAX - the caller sees whatever was in EAX. Both preserved for fidelity.
    int residue;   // deliberately uninitialized: the disabled-path return value in the original
    if (m_byEnabled)
    {
        DispatchEnabledPhases();
        OnPhaseMiddle();
        return OnPhaseLast();
    }
    return residue;
}
#pragma warning(pop)

// slot 15 (0xB9D880)
int CGWnd::OnPhaseLast()
{
    // Empty hook (single `retn`); EAX is left untouched by the original.
    return 0;
}

// slot 16 (0xB9D7F0)
int CGWnd::DispatchEnabledPhasesAlias()
{
    DispatchEnabledPhases();
    OnPhaseMiddle();
    return OnPhaseLast();
}

// slot 17 (0xB9D890)
char CGWnd::DispatchInputTree(void* pMessage)
{
    // `xor al, al; retn 4` - clears AL only; the high 24 bits of EAX survive in the original.
    return 0;
}

// slot 21 (0xB91B00): forward (shuffling the two args) to SetExtent (slot 22).
int CGWnd::SetExtentAlias(int cx, int cy)
{
    return SetExtent(cx, cy);
}

// slot 24 (0xB9D810)
int CGWnd::RedrawAtReferenceOffset(int x, int y)
{
    int dy = y - m_nPosY;   // +0x44
    int dx = x - m_nPosX;   // +0x40
    ForwardWindowCall(dx, dy);
    DispatchEnabledPhasesAlias();      // vtable +0x40 == slot 16
    return ForwardWindowCall(-dx, -dy);
}

// slot 25 (0xB9DB70)
char CGWnd::HitTestDefaultAccept(int arg)
{
    return 1;
}

// slot 26 (0xB9DB80)
void CGWnd::OnHitHook(int arg)
{
    // Empty hook.
}

// slot 27 (0xB9DB90)
char CGWnd::DefaultAccept()
{
    return 1;
}

// slot 28 (0xB9DBA0)
char CGWnd::DefaultReject(int arg1, int arg2)
{
    return 0;
}

// slots 29-36 (0x46FD70..0x46FD00): shared `xor eax, eax; retn N` stubs - clear the full EAX.
int CGWnd::StubReturnZero29(int arg1, int arg2) { return 0; }
int CGWnd::StubReturnZero30(int arg1, int arg2) { return 0; }
int CGWnd::StubReturnZero31(int arg1, int arg2) { return 0; }
int CGWnd::StubReturnZero32(int arg1, int arg2) { return 0; }
int CGWnd::StubReturnZero33(int arg1, int arg2) { return 0; }
int CGWnd::StubReturnZero34(int arg1, int arg2) { return 0; }
int CGWnd::StubReturnZero35(int arg1, int arg2) { return 0; }
int CGWnd::StubReturnZero36(int arg1, int arg2, int arg3) { return 0; }

// slot 37 (0x4F6CA0)
void CGWnd::TailHook()
{
    // Empty hook (single `retn`).
}

// slot 2 real destructor body (0xB9D7A0). The compiler-emitted scalar deleting thunk (0xB9E2A0) wraps
// this and frees through MemCacheFree. Restores the CGWnd vftable (implicit), clears the three
// process-global active-window trackers when they still name this object, then chains to ~CGWndBase
// (0xB912C0, implicit tail).
CGWnd::~CGWnd()
{
    if (s_pFocusWindow == (void*)this)
        s_pFocusWindow = 0;
    if (s_pHoverWindow == (void*)this)
        s_pHoverWindow = 0;
    if (s_pCaptureWindow == (void*)this)
        s_pCaptureWindow = 0;
}

// slot 14 (0xBA0300): run the middle phase over the window's children. Under the child-list lock,
// dispatch the base enabled-phase routine on each still-eligible owned child; then, outside the lock,
// dispatch CGWnd's own enabled-phase routine on each child registered in the optional external list.
int CGWnd::OnPhaseMiddle()
{
    CGWndBase::LockChildList(1);

    for (LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it)
    {
        CGWndBase* pChild = *it;
        if (pChild->m_nActive && !pChild->m_bySpecialListFlag)
            pChild->CGWndBase::DispatchEnabledPhases();
    }

    CGWndBase::UnlockChildList(1);

    if (m_pExternalChildList)
    {
        LList<CGWndBase*>::Type& external = *m_pExternalChildList;
        for (LList<CGWndBase*>::Type::iterator it = external.begin(); it != external.end(); ++it)
        {
            CGWnd* pChild = static_cast<CGWnd*>(*it);
            pChild->CGWnd::DispatchEnabledPhases();
        }
    }
    return 0;   // original EAX here is incidental residue of the traversal
}

// slot 22 (0xB91A40): set the window extent. On a real change, store it, re-anchor every eligible
// owned child, post the packed geometry message, then invoke the derived extent hook (vtable +0x94).
int CGWnd::SetExtent(int cx, int cy)
{
    if (m_nExtentX == cx && m_nExtentY == cy)
        return cx;   // no change: residual EAX is the incoming cx

    m_nExtentX = cx;
    m_nExtentY = cy;

    for (LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it)
    {
        CGWndBase* pChild = *it;
        if (pChild->m_nActive && !pChild->m_bySpecialListFlag && pChild->m_wAnchorMode)
            pChild->ApplyAnchoring();
    }

    // Packed geometry message: {8 opaque bytes, 0, (cy<<16)|cx} plus a one-flag argument.
    struct SWndGeometryMsg { BYTE head[8]; int reserved; int packedExtent; } msg;
    int oneFlag = 1;
    msg.reserved = 0;
    msg.packedExtent = m_nExtentX | (m_nExtentY << 16);
    DispatchMessageBubbleToParent(this, 0, 0x50000, &msg, &oneFlag);

    // Derived extent hook at vtable slot +0x94 (slot 37; TailHook on a bare CGWnd). Its result is the
    // incidental residual EAX this routine returns.
    typedef int (__thiscall* ExtentHookFn)(void*);
    void** vtbl = *reinterpret_cast<void***>(this);
    return reinterpret_cast<ExtentHookFn>(vtbl[37])(this);
}
