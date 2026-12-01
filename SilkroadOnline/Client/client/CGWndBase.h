#pragma once

#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LList : the client's pooled (allocator_nonthread) std::list
#include "CObjChild.h"

// CGWndBase (RTTI .?AVCGWndBase@@, primary vftable 0xE08DB4, 24 slots, sizeof 0x84). Direct base
// CObjChild at +0 (nonvirtual); base chain CGWndBase(+0) -> CObjChild(+0) -> CObj(+0). The window
// base: a logical read/write lock counter pair, a reorder request, geometry (position/extent/rect),
// anchoring, enable/input/phase gates, an owned pooled child list at +0x78 (now a real LList member,
// the original's intrusive-list thunks remodelled away), and optional external-list registration.
//
// Vtable slots 0..23 in declaration order. Slots 3..6 stay inherited CObjChild bodies and are NOT
// redeclared here. DispatchInputTree (slot 17, 0xB91440, reverse child input routing) and SetExtent/
// SetExtentAlias (slots 22/21) dispatch through vtable slots +0x90/+0x94, which are added only by the
// derived CGWnd table (see CallDerivedWndSlot in the .cpp). The geometry helpers TranslateSubtree/
// SetPosition/ApplyAnchoring/SetAnchoring are non-virtual.
// NOT YET DEFINED: UpdateChildrenAndOrder (slot 12, 0xB92070, 1016 bytes) rebuilds the child draw
// order through two process-global ordered scratch lists under C++ EH. Its three lib:stl ordered-list
// helpers (0xB8FBA0 is called with different arg counts at its two call sites, 0xB90FF0, 0xB91D50)
// need their call-site asm pinned before it can be written byte-exact; declared here to hold the slot.
class CGWndBase : public CObjChild
{
public:
    // slot 0 (0xB8FD90): return the fixed metadata address 0x0110F630. No object access.
    virtual void* GetClassMetadataAddress();
    // slot 1 (0xB8FDA0): return the global metadata dword at 0x0110F63C. No object access.
    virtual int GetClassMetadataValue();
    // slot 2: nondeleting dtor 0xB912C0; scalar deleting thunk 0xB91D30 is compiler-emitted. The
    // original thunk frees this via MemCacheFree (0xB96130) when its flags bit 0 is set.
    virtual ~CGWndBase();

    // slot 7 (0xB90A80): append a child window pointer at the back of the owned list (no lock). The int
    // result is the original's incidental count-adjust residue.
    virtual int AppendChildReference(void* pChild);
    // slot 8 (0xB90AC0): push a child window pointer at the front of the owned list (no lock). The
    // pointer result is the original's incidental node back-link; the stored value's address stands in.
    virtual void* PrependChildReference(void* pChild);
    // slot 9 (0xB913D0): under the write guard, remove and free the first child node whose +8 payload
    // equals pChild, then decrement the count. Duplicates past the first remain.
    virtual void RemoveChildReference(void* pChild);
    // slot 10 (0xB8F1F0): constant true creation hook. ECX unused; AL=1, upper EAX untouched.
    virtual char AcceptCreateArgument(int arg);
    // slot 11 (0xB8F200): constant true initialization hook. AL=1.
    virtual char AcceptInitialization();
    // slot 12 (0xB92070): DEFERRED (geometry/update wave). Reorder + child/order update traversal.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0xB8F210): if the enabled (+0x61) and phase (+0x63) gates are both set, dispatch phase
    // slots 13/14/15 virtually. On a bare CGWndBase this recurses through itself (original hazard).
    virtual int DispatchEnabledPhases();
    // slot 14 (0xB8F240, raw byte C3): no-op phase hook; EAX untouched.
    virtual int OnPhaseMiddle();
    // slot 15 (0xB8F250, raw byte C3): no-op phase hook; EAX untouched.
    virtual int OnPhaseLast();
    // slot 16 (0xB8F260): tail-forward to DispatchEnabledPhases.
    virtual int DispatchEnabledPhasesAlias();
    // slot 17 (0xB91440): DEFERRED (geometry/update wave). Reverse-routed input dispatch tree.
    virtual char DispatchInputTree(void* pMessage);
    // slot 18 (0xB8F380): constant false message hook. ECX unused; AL=0.
    virtual char RejectMessageArgument(int arg);
    // slot 19 (0xB8F3C0, raw bytes C2 04 00 = `ret 4`): no-op notification hook; one argument, EAX
    // untouched.
    virtual void IgnoreNotificationArgument(int arg);
    // slot 20 (0xB90C00): request a tail reorder; see RequestTailReorderAlternate for the shared body.
    virtual char RequestTailReorder();
    // slot 21 (0xB91B00): DEFERRED (geometry wave, needs derived +0x94). Tail-forward to SetExtent.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 22 (0xB91A40): DEFERRED (geometry wave, needs derived +0x94). Resize + reanchor children.
    virtual int SetExtent(int cx, int cy);
    // slot 23 (0xB8F500): store the enabled byte at +0x61; on disable call the CGWnd disable helper;
    // always notify (0x4004, zero-extended byte, 0).
    virtual int SetEnabled(unsigned char bEnabled);

public:
    // 0xB8FCD0: install the vptr, allocate the owned list head (+0x7C), and initialize the documented
    // fields. The gate bytes +0x60..+0x63, reorder rank +0x29 and anchor offsets +0x72/+0x74 are left
    // uninitialized exactly as the original (some wider creation path supplies them).
    CGWndBase();

    // 0xB8F270: logical read/write list guard. Bit 1 asserts no writer and increments the read count
    // (+0x20); bit 2 asserts no writer then (if any reader) asserts no reader, and increments the write
    // count (+0x24). Counters are unsynchronized; a combined bit-3 request self-asserts.
    void LockChildList(char byMask);
    // 0xB8F300: release guard. Bit 1 asserts a positive read count then decrements it; bit 2 the write
    // count. If the assert dialog continues at zero the decrement wraps to -1 (no guard).
    void UnlockChildList(char byMask);
    // 0xB8F440: copy the four-DWORD rectangle value into +0x50..+0x5C; returns the source +0xC word.
    int SetRectangleValue(const int* pRect);
    // 0xB90BD0: shared body with slot 20. Query the parent rank via +0x30; if no pending request or
    // the rank changed, store rank+1 at +0x29; set +0x28=1. Byte increment wraps at 255 (original).
    char RequestTailReorderAlternate();

    // 0xB90C60: shift this window's position by (dx,dy) under the read guard, recurse into active
    // non-special children, notify 0x4006, then dispatch the derived vtable slot 37 (+0x94). EAX = that
    // slot's result.
    int TranslateSubtree(int dx, int dy);
    // 0xB90CF0: move this window to (newX,newY); translate each active non-special child by the delta,
    // then dispatch derived slot 37 (+0x94). EAX = that slot's result.
    int SetPosition(int newX, int newY);
    // 0xB90E30: if anchored (+0x70) and parented (+0x30), compute the anchored position from the parent
    // rect (fillers 0xB8F420/0xB8F460/0xB8F480) and the anchor mode's two nibbles, and SetPosition if it
    // changed.
    void ApplyAnchoring();
    // 0xB91B20: store the packed anchor mode (byHi<<8 | byLo) at +0x70, offsets at +0x72/+0x74, then
    // ApplyAnchoring. `ret 10h`.
    void SetAnchoring(unsigned char byModeHi, short nOffsetX, unsigned char byModeLo, short nOffsetY);

public:
    int           m_nListLockRead;       // +0x20
    int           m_nListLockWrite;      // +0x24
    unsigned char m_byReorderKind;       // +0x28
    unsigned char m_byReorderRank;       // +0x29  (not initialized by the ctor)
    unsigned short m_wPad2A;             // +0x2A  (no proven access)
    void*         m_hgWnd;               // +0x2C
    void*         m_pParent;             // +0x30
    int           m_dw34;                // +0x34
    int           m_nActive;             // +0x38  (initialized to 1)
    unsigned char m_bySpecialListFlag;   // +0x3C
    unsigned char m_by3D[3];             // +0x3D  (no proven access)
    int           m_nPosX;               // +0x40
    int           m_nPosY;               // +0x44
    int           m_nExtentX;            // +0x48
    int           m_nExtentY;            // +0x4C
    int           m_rect[4];             // +0x50..+0x5F
    unsigned char m_by60;                // +0x60  (not initialized by the ctor)
    unsigned char m_byEnabled;           // +0x61  (not initialized by the ctor)
    unsigned char m_byInputGate;         // +0x62  (not initialized by the ctor)
    unsigned char m_byPhaseGate;         // +0x63  (not initialized by the ctor)
    int           m_dw64;                // +0x64
    int           m_dw68;                // +0x68
    // +0x6C  foreign child list (NOT owned): when present, input is reverse-routed to these windows
    // first, and CGWnd's phase pass dispatches them. It points at a pooled list the owner batch keeps.
    LList<CGWndBase*>::Type* m_pExternalChildList;
    unsigned short m_wAnchorMode;        // +0x70
    short         m_nAnchorOffsetX;      // +0x72  (not initialized by the ctor)
    short         m_nAnchorOffsetY;      // +0x74  (not initialized by the ctor)
    unsigned short m_wPad76;             // +0x76  (no proven access)
    // +0x78  owned pooled child list. std::list over std::allocator_nonthread: under _SECURE_SCL=1 its
    // control block is 12 bytes (proxy + head + size), so it fills +0x78..+0x83 exactly as the original
    // object does. Each node's payload is the child window pointer (CGWndBase*), at node+8.
    LList<CGWndBase*>::Type m_children;

private:
    CGWndBase(const CGWndBase&);            // not defined
    CGWndBase& operator=(const CGWndBase&); // not defined
};

C_ASSERT(sizeof(CGWndBase) == 0x84);
C_ASSERT(offsetof(CGWndBase, m_nListLockRead)     == 0x20);
C_ASSERT(offsetof(CGWndBase, m_nListLockWrite)    == 0x24);
C_ASSERT(offsetof(CGWndBase, m_byReorderKind)     == 0x28);
C_ASSERT(offsetof(CGWndBase, m_byReorderRank)     == 0x29);
C_ASSERT(offsetof(CGWndBase, m_hgWnd)             == 0x2C);
C_ASSERT(offsetof(CGWndBase, m_pParent)           == 0x30);
C_ASSERT(offsetof(CGWndBase, m_dw34)              == 0x34);
C_ASSERT(offsetof(CGWndBase, m_nActive)           == 0x38);
C_ASSERT(offsetof(CGWndBase, m_bySpecialListFlag) == 0x3C);
C_ASSERT(offsetof(CGWndBase, m_nPosX)             == 0x40);
C_ASSERT(offsetof(CGWndBase, m_nPosY)             == 0x44);
C_ASSERT(offsetof(CGWndBase, m_nExtentX)          == 0x48);
C_ASSERT(offsetof(CGWndBase, m_nExtentY)          == 0x4C);
C_ASSERT(offsetof(CGWndBase, m_rect)              == 0x50);
C_ASSERT(offsetof(CGWndBase, m_by60)              == 0x60);
C_ASSERT(offsetof(CGWndBase, m_byEnabled)         == 0x61);
C_ASSERT(offsetof(CGWndBase, m_byInputGate)       == 0x62);
C_ASSERT(offsetof(CGWndBase, m_byPhaseGate)       == 0x63);
C_ASSERT(offsetof(CGWndBase, m_dw64)              == 0x64);
C_ASSERT(offsetof(CGWndBase, m_dw68)              == 0x68);
C_ASSERT(offsetof(CGWndBase, m_pExternalChildList) == 0x6C);
C_ASSERT(offsetof(CGWndBase, m_wAnchorMode)       == 0x70);
C_ASSERT(offsetof(CGWndBase, m_nAnchorOffsetX)    == 0x72);
C_ASSERT(offsetof(CGWndBase, m_nAnchorOffsetY)    == 0x74);
C_ASSERT(offsetof(CGWndBase, m_children)          == 0x78);
