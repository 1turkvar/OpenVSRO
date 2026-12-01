#include "CGWnd.h"

// CGWnd class-metadata globals (real type/owner unresolved in G9); declared extern so CGWnd asserts
// no false ownership. Their defining batch supplies the storage.
extern BYTE  g_dword_110F94C;    // 0x0110F94C
extern DWORD g_dword_110F958;    // 0x0110F958

// Deferred callees that live in other batches (VC8 forbids __thiscall on a free function, so each
// __thiscall callee is a function pointer of the exact __thiscall type; unresolved in the FAST lib).
extern int  sub_B90DB0(int dx, int dy);   // 0xB90DB0: translate the child subtree by (dx,dy)
extern int  (__thiscall* sub_B91A40)(void* self, int cx, int cy); // 0xB91A40: SetExtent (slot 22) body, deferred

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

// slot 21 (0xB91B00)
int CGWnd::SetExtentAlias(int cx, int cy)
{
    return sub_B91A40(this, cx, cy);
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

// DEFERRED (declared in the header to hold their vtable slots, bodies in a later wave):
//   ~CGWnd            slot 2  (0xB9E2A0) - scalar deleting dtor, calls unported sub_B9D7A0 + MemCacheFree
//   OnPhaseMiddle     slot 14 (0xBA0300) - child-list iteration across unported list/iterator helpers
//   SetExtent         slot 22 (0xB91A40) - extent recompute across unported layout helpers
