#pragma once

#include "CGWndBase.h"

// CGWnd (RTTI .?AVCGWnd@@, vftable 0xE08F0C, 38 slots). Direct base CGWndBase at +0 (nonvirtual);
// chain CGWnd(+0) -> CGWndBase(+0) -> CObjChild(+0) -> CObj(+0). CGWnd re-overrides the metadata
// accessors, the destructor, the child-order/phase/input slots (12-17) and the extent slots (21/22)
// with its own bodies, and adds 14 new virtual slots (24-37). No CGWnd-specific data field is proven
// by G9: every receiver access the dump shows (+0x30/0x38/0x3C/0x40/0x44/0x60..0x64/0x6C/0x78) lies
// inside the CGWndBase 0x84 extent, so CGWnd declares no new storage and does not assert its own
// sizeof (unproven tail).
class CGWnd : public CGWndBase
{
public:
    // slot 0 (0x571900): return the address of the CGWnd class-metadata record (0x0110F94C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x571910): return the CGWnd class-metadata value dword (0x0110F958).
    virtual int GetClassMetadataValue();
    // slot 2: real destructor body 0xB9D7A0 (clears the active-window trackers, chains ~CGWndBase).
    // The scalar deleting thunk 0xB9E2A0 is compiler-emitted and frees through MemCacheFree.
    virtual ~CGWnd();

    // --- overrides of CGWndBase slots 12-17 with CGWnd's own bodies ---
    // slot 12 (0xB9D7E0): empty hook (the base's child-order update is a no-op in CGWnd).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0xB9D850): when the +0x61 draw-dispatch gate is set, run phases by calling slots 13,
    // 14, 15 virtually; with the constructor default +0x61==1 this recurses through itself at once.
    virtual int DispatchEnabledPhases();
    // slot 14 (0xBA0300): middle phase - base-dispatch each eligible owned child under the list lock,
    // then CGWnd-dispatch each child registered in the optional external list.
    virtual int OnPhaseMiddle();
    // slot 15 (0xB9D880): empty hook.
    virtual int OnPhaseLast();
    // slot 16 (0xB9D7F0): unconditionally run phases - call slots 13, 14, 15 virtually.
    virtual int DispatchEnabledPhasesAlias();
    // slot 17 (0xB9D890): reject the input message (return 0, one argument).
    virtual char DispatchInputTree(void* pMessage);

    // --- overrides of CGWndBase extent slots 21/22 ---
    // slot 21 (0xB91B00): forward to SetExtent (slot 22) with the same two arguments.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 22 (0xB91A40): set the extent, re-anchor eligible children, post the geometry message, then
    // invoke the derived extent hook (vtable +0x94).
    virtual int SetExtent(int cx, int cy);

    // --- new CGWnd virtual slots 24-37 ---
    // slot 24 (0xB9D810): translate the subtree by the current reference offset (+0x40/+0x44), run
    // the alias phase dispatch (slot 16), then translate back by the negated offset.
    virtual int RedrawAtReferenceOffset(int x, int y);
    // slot 25 (0xB9DB70): default hit-test accept (return 1, one argument).
    virtual char HitTestDefaultAccept(int arg);
    // slot 26 (0xB9DB80): empty hook (one argument).
    virtual void OnHitHook(int arg);
    // slot 27 (0xB9DB90): default accept (return 1, no argument).
    virtual char DefaultAccept();
    // slot 28 (0xB9DBA0): default reject (return 0, three arguments).
    virtual char DefaultReject(int arg1, int arg2);

    // slots 29-36 (0x46FD70..0x46FD00): shared stub slots that clear the full EAX (return 0). Their
    // argument counts match the vtable call sites: slot 36 takes four arguments, the rest take three.
    virtual int StubReturnZero29(int arg1, int arg2);
    virtual int StubReturnZero30(int arg1, int arg2);
    virtual int StubReturnZero31(int arg1, int arg2);
    virtual int StubReturnZero32(int arg1, int arg2);
    virtual int StubReturnZero33(int arg1, int arg2);
    virtual int StubReturnZero34(int arg1, int arg2);
    virtual int StubReturnZero35(int arg1, int arg2);
    virtual int StubReturnZero36(int arg1, int arg2, int arg3);

    // slot 37 (0x4F6CA0): empty hook.
    virtual void TailHook();
};
