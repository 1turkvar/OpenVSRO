#include "CGWnd.h"
#include "CGWndBase.h"
#include <stddef.h>

// CGWnd class-metadata globals (real type/owner unresolved in G9); declared extern so CGWnd asserts
// no false ownership. Their defining batch supplies the storage.
extern BYTE  g_dword_110F94C;    // 0x0110F94C
extern DWORD g_dword_110F958;    // 0x0110F958

// Process-global "active window" trackers cleared by ~CGWnd when they still name this object
// (0x0110F5FC / 0x0110F600 / 0x0110F604; exact focus/capture/hover roles unresolved, so kept by
// address). Their defining batch supplies the storage.
extern void* g_dword_110F5FC;    // 0x0110F5FC
extern void* g_dword_110F600;    // 0x0110F600
extern void* g_dword_110F604;    // 0x0110F604

// --- layout views for the child subtree the phase/extent traversals walk (12-byte circular list
// nodes, and the CGWndBase list header; identical offsets => byte-exact, named fields => rule 3). ---
struct SWndChildNode { SWndChildNode* pNext; SWndChildNode* pPrev; void* pPayload; };  // +0/+4/+8
struct SWndChildList { DWORD aux; SWndChildNode* pSentinel; DWORD count; };            // +0x00/+04/+08

// A peered child window (CGWndBase subobject) as this class samples it during a traversal.
struct SWndPeer
{
    BYTE  pad00[0x38];
    DWORD drawGate;          // +0x38 nonzero => participates
    BYTE  drawSuppressed;    // +0x3C nonzero => skip
    BYTE  pad3D[0x70 - 0x3D];
    WORD  anchorFlags;       // +0x70 (extent pass only)
};
C_ASSERT(offsetof(SWndPeer, drawGate) == 0x38);
C_ASSERT(offsetof(SWndPeer, drawSuppressed) == 0x3C);
C_ASSERT(offsetof(SWndPeer, anchorFlags) == 0x70);

// A view of the CGWnd receiver's base-window fields that the two traversals read. Offsets are the
// CGWndBase layout (CGWnd adds no own storage); reached once, then accessed by name.
struct SCGWndLayout
{
    BYTE  pad00[0x40];
    int   referenceX;        // +0x40
    int   referenceY;        // +0x44
    int   extentX;           // +0x48
    int   extentY;           // +0x4C
    BYTE  pad50[0x6C - 0x50];
    void* pExternRegistration; // +0x6C optional external-list pointer (list object with sentinel +4)
    BYTE  pad70[0x78 - 0x70];
    SWndChildList childList;  // +0x78 owned 12-byte circular child list
};
C_ASSERT(offsetof(SCGWndLayout, extentX) == 0x48);
C_ASSERT(offsetof(SCGWndLayout, pExternRegistration) == 0x6C);
C_ASSERT(offsetof(SCGWndLayout, childList) == 0x78);

// The +0x6C external registration points at a bare {aux, sentinel, count} list whose sentinel is at
// +4 and whose nodes carry the owning CGWnd* at +8.
struct SWndExternNode { SWndExternNode* pNext; SWndExternNode* pPrev; void* pPayload; };
struct SWndExternList { DWORD aux; SWndExternNode* pSentinel; DWORD count; };

// Deferred callees that live in other batches (VC8 forbids __thiscall on a free function, so each
// __thiscall callee is a function pointer of the exact __thiscall type; unresolved in the FAST lib).
extern int  sub_B90DB0(int dx, int dy);   // 0xB90DB0: translate the child subtree by (dx,dy)

// 0xB8F150: post the packed geometry message to the window system (free function, __thiscall).
extern int (__thiscall* SubWndPostGeometry)(void* self, int zero, int flags, void* pMsg, void* pOne);

// Checked-iterator / list-debug fault stubs reached only on a corrupted container (unreachable in
// correct operation); declared to keep the traversal structure byte-exact.
extern "C" void sub_46EC50(void);   // free list fault
extern "C" void sub_46ECD0(void);   // lib:stl list fault
extern "C" void sub_5403A0(void);   // lib:stl list fault
extern "C" void sub_540420(void);   // lib:stl list fault

// CGWndBase::ApplyAnchoring (0xB90E30, non-virtual member, pending in its own batch) re-anchors one
// child to the new extent; referenced directly by its real symbol.

// slot 0 (0x571900)
void* CGWnd::GetClassMetadataAddress()
{
    return &g_dword_110F94C;
}

// slot 1 (0x571910)
int CGWnd::GetClassMetadataValue()
{
    return (int)g_dword_110F958;
}

// slot 12 (0xB9D7E0)
void CGWnd::UpdateChildrenAndOrder()
{
    // Empty hook (single `retn`).
}

// slot 13 (0xB9D850)
int CGWnd::DispatchEnabledPhases()
{
    // BUG(CL-0982): with the constructor default draw-dispatch gate (+0x61 == 1) this immediately
    // calls itself (slot 13), so a bare CGWnd recurses until the stack overflows; only a derived
    // override of slot 13 breaks the recursion. Also, on the disabled path (+0x61 == 0) the function
    // returns without setting EAX - the caller sees whatever was in EAX. Both preserved for fidelity.
    int residue;   // deliberately uninitialized: the disabled-path return value in the original
    if (*((unsigned char*)this + 0x61))
    {
        DispatchEnabledPhases();
        OnPhaseMiddle();
        return OnPhaseLast();
    }
    return residue;
}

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
    int dy = y - *((int*)this + 17);   // y - (+0x44)
    int dx = x - *((int*)this + 16);   // x - (+0x40)
    sub_B90DB0(dx, dy);
    DispatchEnabledPhasesAlias();      // vtable +0x40 == slot 16
    return sub_B90DB0(-dx, -dy);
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

// slot 2 real destructor body (0xB9D7A0). The compiler-emitted scalar deleting thunk (0xB9E2A0)
// wraps this and frees through MemCacheFree. Restores the CGWnd vftable (implicit), clears the three
// process-global active-window trackers when they still name this object, then chains to
// ~CGWndBase (0xB912C0, implicit tail).
CGWnd::~CGWnd()
{
    if (g_dword_110F5FC == (void*)this)
        g_dword_110F5FC = 0;
    if (g_dword_110F604 == (void*)this)
        g_dword_110F604 = 0;
    if (g_dword_110F600 == (void*)this)
        g_dword_110F600 = 0;
}

// slot 14 (0xBA0300): run the middle phase over the window's children. Under the child-list lock,
// dispatch the base enabled-phase routine on each still-eligible owned child; then, outside the lock,
// dispatch CGWnd's own enabled-phase routine on each child registered in the optional external list.
int CGWnd::OnPhaseMiddle()
{
    SCGWndLayout* pSelf = reinterpret_cast<SCGWndLayout*>(this);

    CGWndBase::LockChildList(1);

    SWndChildList* pList = &pSelf->childList;
    for (SWndChildNode* pNode = pList->pSentinel->pNext;
         pNode != pList->pSentinel;
         pNode = pNode->pNext)
    {
        SWndPeer* pChild = reinterpret_cast<SWndPeer*>(pNode->pPayload);
        if (pChild->drawGate && !pChild->drawSuppressed)
            reinterpret_cast<CGWndBase*>(pChild)->CGWndBase::DispatchEnabledPhases();
        if (pNode == pList->pSentinel)   // checked-iterator fault; unreachable when intact
            sub_46EC50();
    }

    CGWndBase::UnlockChildList(1);

    SWndExternList* pRegistration = reinterpret_cast<SWndExternList*>(pSelf->pExternRegistration);
    if (pRegistration)
    {
        SWndExternNode* pNode = pRegistration->pSentinel->pNext;
        for (;;)
        {
            if (pNode == pRegistration->pSentinel)   // reached the sentinel: done
                break;
            CGWnd* pChild = reinterpret_cast<CGWnd*>(pNode->pPayload);
            pChild->CGWnd::DispatchEnabledPhases();
            pNode = pNode->pNext;
        }
    }
    return 0;   // original EAX here is incidental residue of the traversal
}

// slot 22 (0xB91A40): set the window extent. On a real change, store it, re-anchor every eligible
// owned child, post the packed geometry message, then invoke the derived extent hook (vtable +0x94).
int CGWnd::SetExtent(int cx, int cy)
{
    SCGWndLayout* pSelf = reinterpret_cast<SCGWndLayout*>(this);
    if (pSelf->extentX == cx && pSelf->extentY == cy)
        return cx;   // no change: residual EAX is the incoming cx

    pSelf->extentX = cx;
    pSelf->extentY = cy;

    SWndChildList* pList = &pSelf->childList;
    for (SWndChildNode* pNode = pList->pSentinel->pNext;
         pNode != pList->pSentinel;
         pNode = pNode->pNext)
    {
        SWndPeer* pChild = reinterpret_cast<SWndPeer*>(pNode->pPayload);
        if (pChild->drawGate && !pChild->drawSuppressed && pChild->anchorFlags)
            reinterpret_cast<CGWndBase*>(pChild)->ApplyAnchoring();
        if (pNode == pList->pSentinel)   // checked-iterator fault; unreachable when intact
            sub_46EC50();
    }

    // Packed geometry message: {8 opaque bytes, 0, (cy<<16)|cx} plus a one-flag argument.
    struct SWndGeometryMsg { BYTE head[8]; int reserved; int packedExtent; } msg;
    int oneFlag = 1;
    msg.reserved = 0;
    msg.packedExtent = pSelf->extentX | (pSelf->extentY << 16);
    SubWndPostGeometry(this, 0, 0x50000, &msg, &oneFlag);

    // Derived extent hook at vtable slot +0x94 (slot 37; TailHook on a bare CGWnd). Its result is the
    // incidental residual EAX this routine returns.
    typedef int (__thiscall* ExtentHookFn)(void*);
    void** vtbl = *reinterpret_cast<void***>(this);
    return reinterpret_cast<ExtentHookFn>(vtbl[37])(this);
}
