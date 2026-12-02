#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

#include "CEERefObject.h"    // ported primary base (0x0C): vptr + two flag bytes + reference count
#include "CEFUpdater.h"      // the owning updater and its foreign node/record views are reused verbatim

// CEFGroup (RTTI .?AVCEFGroup@@; primary vftable 0xE0EC4C, 5 slots). One effect group inside a
// CEFUpdater's effect hierarchy. It derives the reference-counted CEERefObject, carries a pool-dispatch
// chunk sub-object at +0x0C, an embedded CEELinkedList<CEFElement> at +0x30, four ancestry-selected
// transform-source cursors and an elapsed timer. sizeof 0x78.
//
// G911 seed (2026-12-02): ResetCursors 0xC86DB0, the CEELinkedList<CEFGroup>::RemoveNode helper 0xC87410,
// RequestRetirement 0xC879B0, OnRetirementReady 0xC879F0, SetFlag16 0xC88380, non-deleting dtor body
// 0xC88390, scalar-deleting dtor 0xC883A0.
//
// VTABLE (declaration/slot order; cells 0xE0EC4C..0xE0EC5C):
//   slot 0 +0x00  ~CEFGroup          scalar-deleting dtor 0xC883A0 wraps the non-deleting body 0xC88390
//   slot 1 +0x04  RequestRetirement  0xC879B0 (overrides CEERefObject slot 1)
//   slot 2 +0x08  OnRetirementReady  0xC879F0 (overrides CEERefObject slot 2)
//   slot 3 +0x0C  SetFlag16          0xC88380 (new virtual)
//   slot 4 +0x10  ResetCursors       0xC86DB0 (new virtual)
// The compiler emits the slot-0 scalar-deleting destructor from the virtual destructor; it is NOT
// hand-written (the original's optional CRT free collapses into the compiler's operator-delete path).

class CEFGroup;

// --------------------------------------------------------------------------------------------------
// The pool-dispatch chunk sub-object at CEFGroup+0x0C. OnRetirementReady calls its slot 0 to return the
// whole group to its pool (CEFChunkObj<CEFGroup,8192>: 0xC88C40 adjusts by -0x0C and forwards the group
// to pool helper 0xC881B0). Only its vtable pointer is dereferenced here, so it is a 4-byte prefix view.
// --------------------------------------------------------------------------------------------------
struct SCEFGroupChunk;
struct SCEFGroupChunkVTable
{
    void (__thiscall* Recycle)(SCEFGroupChunk*);   // +0x00 (slot 0): returns the owning group to its pool
};
struct SCEFGroupChunk
{
    const SCEFGroupChunkVTable* vftable;           // +0x00
};
C_ASSERT(sizeof(SCEFGroupChunk) == 0x04);

// --------------------------------------------------------------------------------------------------
// The foreign effect element record (CEFElement, extent 0x23C) as a sized typed VIEW. CEFGroup reaches
// four of its members: the CEERefObject-compatible flag/refcount prefix, the owning group at +0x14, the
// group short-list at +0x18 (which threads CEFGroup nodes), and the retirement-ready hook at vtable
// slot 2. The remainder is untouched storage. CEFElement is not yet ported; this view is the allowed
// typed-struct boundary, not a reinvention.
// --------------------------------------------------------------------------------------------------
struct SCEFGroupElement;
struct SCEFGroupElementVTable
{
    DWORD slot00;                                             // +0x00 scalar-deleting destructor
    DWORD slot04;                                             // +0x04 RequestRetirement
    void (__thiscall* OnRetirementReady)(SCEFGroupElement*);  // +0x08 (slot 2): retirement-ready hook
};
C_ASSERT(offsetof(SCEFGroupElementVTable, OnRetirementReady) == 0x08);

struct SCEFGroupElement
{
    const SCEFGroupElementVTable* vftable;     // +0x000  CEERefObject-compatible primary table
    unsigned char retirementRequested;         // +0x004
    unsigned char retirementDispatched;        // +0x005
    unsigned char pad006[2];                   // +0x006
    unsigned int  referenceCount;              // +0x008
    DWORD   field00C;                          // +0x00C  foreign pool-chunk vptr
    DWORD   field010;                          // +0x010
    CEFGroup* group;                           // +0x014  owning group (climbed by the cursor walk)
    SCEFUpdaterShortList<SCEFUpdaterGroup> groups; // +0x018  short-list threading CEFGroup nodes (0x18)
    DWORD   field030[131];                     // +0x030..+0x23B  untouched by the group seeds
};
C_ASSERT(offsetof(SCEFGroupElement, retirementRequested) == 0x04);
C_ASSERT(offsetof(SCEFGroupElement, retirementDispatched) == 0x05);
C_ASSERT(offsetof(SCEFGroupElement, referenceCount) == 0x08);
C_ASSERT(offsetof(SCEFGroupElement, group) == 0x14);
C_ASSERT(offsetof(SCEFGroupElement, groups) == 0x18);
C_ASSERT(offsetof(SCEFGroupElement, field030) == 0x30);
C_ASSERT(sizeof(SCEFGroupElement) == 0x23C);

// --------------------------------------------------------------------------------------------------
class CEFGroup : public CEERefObject
{
public:
    // slot 0: non-deleting dtor body 0xC88390 (reinstalls the embedded list vptr; the base vptr is
    // reinstalled by the compiler). The compiler generates the slot-0 scalar-deleting thunk (0xC883A0).
    virtual ~CEFGroup();

    // slot 1, 0xC879B0: mark retirement requested, unlink this group from the owning updater's group
    // list and from its source element's group list, then, if no references remain, dispatch retirement.
    virtual char RequestRetirement();

    // slot 2, 0xC879F0: release one reference on the source element (dispatching its retirement when it
    // reaches zero), then recycle this group through its pool-chunk sub-object.
    virtual void OnRetirementReady();

    // slot 3, 0xC88380: store the +0x10 flag byte verbatim and return it (no boolean normalization).
    virtual char SetFlag16(char value);

    // slot 4, 0xC86DB0: pick the four ancestry-selected transform-source cursors from the owner's depth
    // parameters, refresh the negative-depth marker, and zero the elapsed timer.
    virtual void ResetCursors();

public:
    SCEFGroupChunk m_chunk;              // +0x0C  pool-dispatch sub-object (slot 0 recycles the group)
    unsigned char  m_flag16;             // +0x10  cleared by ResetCursors, set verbatim by SetFlag16
    unsigned char  m_pad11[3];           // +0x11
    CEFGroup*      m_sourceGroupPrev;    // +0x14  source-element group-list link (offset 0x14, by elim.)
    CEFGroup*      m_sourceGroupNext;    // +0x18  source-element group-list link (offset 0x18, by elim.)
    CEFGroup*      m_updaterPrev;        // +0x1C  updater group-list link (updater list offset 0x1C)
    CEFGroup*      m_updaterNext;        // +0x20  updater group-list link (updater list offset 0x20)
    CEFUpdater*    m_updater;            // +0x24  owning updater (its owner object drives the depths)
    SCEFGroupElement* m_sourceElement;   // +0x28  parent element; cursor walks climb from here
    DWORD          m_field2C;            // +0x2C  storage, meaning not established by the seeds
    SCEFUpdaterElementList m_elements;   // +0x30  embedded CEELinkedList<CEFElement> (0x30 bytes)
    float          m_elapsed;            // +0x60  reset to +0.0f by ResetCursors
    SCEFGroupElement* m_positionAnchor;      // +0x64  ancestor at owner.positionAnchorDepth (+0x168)
    SCEFGroupElement* m_positionTransform;   // +0x68  ancestor at owner.positionTransformDepth (+0x158)
    SCEFGroupElement* m_matrixTransform;     // +0x6C  ancestor at owner.matrixTransformDepth (+0x15C)
    SCEFGroupElement* m_displacementTransform; // +0x70 ancestor at owner.displacementTransformDepth(+0x160)
    unsigned char  m_negative15C;        // +0x74  set to 1 exactly when matrixTransformDepth is negative
    unsigned char  m_pad75[3];           // +0x75
};

C_ASSERT(sizeof(CEFGroup) == 0x78);
C_ASSERT(offsetof(CEFGroup, m_chunk) == 0x0C);
C_ASSERT(offsetof(CEFGroup, m_flag16) == 0x10);
C_ASSERT(offsetof(CEFGroup, m_sourceGroupPrev) == 0x14);
C_ASSERT(offsetof(CEFGroup, m_sourceGroupNext) == 0x18);
C_ASSERT(offsetof(CEFGroup, m_updaterPrev) == 0x1C);
C_ASSERT(offsetof(CEFGroup, m_updaterNext) == 0x20);
C_ASSERT(offsetof(CEFGroup, m_updater) == 0x24);
C_ASSERT(offsetof(CEFGroup, m_sourceElement) == 0x28);
C_ASSERT(offsetof(CEFGroup, m_field2C) == 0x2C);
C_ASSERT(offsetof(CEFGroup, m_elements) == 0x30);
C_ASSERT(offsetof(CEFGroup, m_elapsed) == 0x60);
C_ASSERT(offsetof(CEFGroup, m_positionAnchor) == 0x64);
C_ASSERT(offsetof(CEFGroup, m_positionTransform) == 0x68);
C_ASSERT(offsetof(CEFGroup, m_matrixTransform) == 0x6C);
C_ASSERT(offsetof(CEFGroup, m_displacementTransform) == 0x70);
C_ASSERT(offsetof(CEFGroup, m_negative15C) == 0x74);
