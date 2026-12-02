#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

// CEFUpdater (RTTI .?AVCEFUpdater@@; primary vftable 0xE0EBCC). Polymorphic ROOT of the per-frame effect
// updater: it owns the live effect hierarchy as five embedded intrusive lists (CEELinkedList<T>) that
// thread child CEFUpdater / CEFGroup / CEFElement nodes, and each frame it drains retired elements, runs
// the owner's staged command lists and composes every element's transform. sizeof 0xE0.
//
// G911 seed (2026-12-02): ctor 0xC85D30, non-deleting dtor 0xC85E50, ReleaseHierarchy 0xC85EA0,
// Update 0xC85F20, scalar-deleting-dtor thunk 0xC869A0, pool-recycle slot 0 0xC86C00.
//
// VTABLE (declaration order == slot order; vtable cells 0xE0EBCC..0xE0EBD7):
//   slot 0 +0x00  Recycle            0xC86C00 (CEFChunkObj<CEFUpdater,1024> pool-recycle entry)
//   slot 1 +0x04  ~CEFUpdater        scalar-deleting-dtor 0xC869A0 wraps the real dtor 0xC85E50
//   slot 2 +0x08  Update             0xC85F20
// The compiler emits the slot-1 scalar deleting destructor automatically from the virtual destructor; it
// is NOT hand-written here. ReleaseHierarchy is a non-virtual public method.
//
// The five embedded lists are the real CEELinkedList<T> specializations, NOT std::list: they are
// intrusive (a node lives in several lists at once through distinct link-field pairs) and their nodes are
// the foreign CEFUpdater / CEFGroup / CEFElement records themselves, not separately allocated STL nodes.
// Each list carries its own vftable word plus the link offsets / count / head / tail. The three element
// lists use a 0x30-byte control block (extra metadata words); the child and group lists use 0x18.
// BUG(CL-EFU-0030): element lists have a 0x30-byte ABI, unlike the 0x18-byte child/group lists; shrinking
// them corrupts every following field.

// --------------------------------------------------------------------------------------------------
// Foreign node/record views reached from the updater. These are sized typed VIEWS of unported foreign
// classes (CEFElement, CEFGroup, the owner object): only the offsets the seeds touch are named, the rest
// are padding words, and the sizes are the observed record extents. This file never constructs them.
// --------------------------------------------------------------------------------------------------

class  CEFUpdater;
struct SCEFUpdaterElement;
struct SCEFUpdaterGroup;
struct SCEFUpdaterCommand;

// Plain 4x4 affine matrix (row-major) and a 3-vector, as laid out inside the element record.
struct SCEFUpdaterMatrix { float m[4][4]; };
struct SCEFUpdaterVec3   { float x, y, z; };
C_ASSERT(sizeof(SCEFUpdaterMatrix) == 0x40);
C_ASSERT(sizeof(SCEFUpdaterVec3) == 0x0C);

// Foreign vtable thunk contracts (decimal byte-slot names, not recovered source method names). Return
// values are ignored at the call sites, so void is a usable contract.
struct SCEFUpdaterElementVTable
{
    DWORD slot00;                                            // +0x00
    void (__thiscall* RequestRetirement)(SCEFUpdaterElement*);   // +0x04 (slot 1)
};
C_ASSERT(offsetof(SCEFUpdaterElementVTable, RequestRetirement) == 0x04);

struct SCEFUpdaterGroupVTable
{
    DWORD slot00;                                            // +0x00
    void (__thiscall* ReleaseFromOwnerLists)(SCEFUpdaterGroup*);  // +0x04 (slot 1; 0xC879B0)
};
C_ASSERT(offsetof(SCEFUpdaterGroupVTable, ReleaseFromOwnerLists) == 0x04);

struct SCEFUpdaterCommandVTable
{
    DWORD slot00, slot04, slot08, slot0C;                    // +0x00..+0x0F
    void (__thiscall* Execute)(SCEFUpdaterCommand*, CEFUpdater*); // +0x10 (slot 4)
};
C_ASSERT(offsetof(SCEFUpdaterCommandVTable, Execute) == 0x10);

// A single owner command (interface prefix only: just its vtable pointer is dereferenced here).
struct SCEFUpdaterCommand
{
    const SCEFUpdaterCommandVTable* vftable;   // +0x00
};
C_ASSERT(sizeof(SCEFUpdaterCommand) == 0x04);

// An owner command stage: a circular doubly linked list of command pointers whose dispatch loop is
// ExecuteUpdaterCommandList (0xCA3510). Only its address is passed from this file; its interior is not
// dereferenced here, so the stage is modelled as a fixed-size opaque block (0x24 bytes).
struct SCEFUpdaterCommandStage { DWORD raw[9]; };   // +0x00..+0x23
C_ASSERT(sizeof(SCEFUpdaterCommandStage) == 0x24);

// The foreign effect element record (CEFElement). Extent 0x23C; only the prefix through +0x1C7 is used by
// the updater. The link-field pairs are the intrusive hooks the five lists thread.
struct SCEFUpdaterElement
{
    const SCEFUpdaterElementVTable* vftable;   // +0x000
    DWORD   field04;                           // +0x004
    DWORD   field08;                           // +0x008
    DWORD   field0C;                           // +0x00C
    DWORD   field10;                           // +0x010
    SCEFUpdaterGroup* group;                   // +0x014  owning group
    DWORD   field18[9];                        // +0x018..+0x03B (group's own short-list hook + metadata)
    SCEFUpdaterElement* elementPrev;           // +0x03C  elements list link
    SCEFUpdaterElement* elementNext;           // +0x040
    SCEFUpdaterElement* retiredPrev;           // +0x044  retiredElements list link
    SCEFUpdaterElement* retiredNext;           // +0x048
    DWORD   field4C;                           // +0x04C
    DWORD   field50;                           // +0x050
    DWORD   field54;                           // +0x054
    SCEFUpdaterElement* transformPrev;         // +0x058  transformElements list link
    SCEFUpdaterElement* transformNext;         // +0x05C
    BYTE    matrixChanged;                     // +0x060  set when localMatrix was concatenated this frame
    BYTE    field61;                           // +0x061  cleared every update
    BYTE    field62;                           // +0x062
    BYTE    field63;                           // +0x063
    SCEFUpdaterMatrix resolvedMatrix;          // +0x064
    SCEFUpdaterVec3   savedPosition;           // +0x0A4
    SCEFUpdaterMatrix localMatrix;             // +0x0B0
    SCEFUpdaterMatrix extraMatrix;             // +0x0F0
    SCEFUpdaterMatrix matrix130;               // +0x130
    SCEFUpdaterMatrix matrix170;               // +0x170
    SCEFUpdaterVec3   position;                // +0x1B0
    SCEFUpdaterVec3   displacement;            // +0x1BC
    DWORD   tail1C8[0x1D];                     // +0x1C8..+0x23B, untouched by the updater
};
C_ASSERT(sizeof(SCEFUpdaterElement) == 0x23C);
C_ASSERT(offsetof(SCEFUpdaterElement, group) == 0x14);
C_ASSERT(offsetof(SCEFUpdaterElement, elementNext) == 0x40);
C_ASSERT(offsetof(SCEFUpdaterElement, retiredNext) == 0x48);
C_ASSERT(offsetof(SCEFUpdaterElement, transformNext) == 0x5C);
C_ASSERT(offsetof(SCEFUpdaterElement, matrixChanged) == 0x60);
C_ASSERT(offsetof(SCEFUpdaterElement, resolvedMatrix) == 0x64);
C_ASSERT(offsetof(SCEFUpdaterElement, savedPosition) == 0xA4);
C_ASSERT(offsetof(SCEFUpdaterElement, localMatrix) == 0xB0);
C_ASSERT(offsetof(SCEFUpdaterElement, extraMatrix) == 0xF0);
C_ASSERT(offsetof(SCEFUpdaterElement, matrix130) == 0x130);
C_ASSERT(offsetof(SCEFUpdaterElement, matrix170) == 0x170);
C_ASSERT(offsetof(SCEFUpdaterElement, position) == 0x1B0);
C_ASSERT(offsetof(SCEFUpdaterElement, displacement) == 0x1BC);

// The foreign effect group record (CEFGroup). Extent 0x78; the updater reads the group pointer the
// element carries and the group's four transform-source cursors.
struct SCEFUpdaterGroup
{
    const SCEFUpdaterGroupVTable* vftable;     // +0x00
    DWORD   field04[6];                        // +0x04..+0x1B
    SCEFUpdaterGroup*   updaterPrev;           // +0x1C  group list link (in the owning updater)
    SCEFUpdaterGroup*   updaterNext;           // +0x20
    CEFUpdater*         updater;               // +0x24
    DWORD   field28[15];                       // +0x28..+0x63
    SCEFUpdaterElement* positionAnchor;        // +0x64
    SCEFUpdaterElement* positionTransform;     // +0x68
    SCEFUpdaterElement* matrixTransform;       // +0x6C
    SCEFUpdaterElement* displacementTransform; // +0x70
    BYTE    field74, field75, field76, field77;// +0x74..+0x77
};
C_ASSERT(sizeof(SCEFUpdaterGroup) == 0x78);
C_ASSERT(offsetof(SCEFUpdaterGroup, updaterPrev) == 0x1C);
C_ASSERT(offsetof(SCEFUpdaterGroup, updaterNext) == 0x20);
C_ASSERT(offsetof(SCEFUpdaterGroup, updater) == 0x24);
C_ASSERT(offsetof(SCEFUpdaterGroup, positionAnchor) == 0x64);
C_ASSERT(offsetof(SCEFUpdaterGroup, positionTransform) == 0x68);
C_ASSERT(offsetof(SCEFUpdaterGroup, matrixTransform) == 0x6C);
C_ASSERT(offsetof(SCEFUpdaterGroup, displacementTransform) == 0x70);

// The owner object (+0x04). Prefix view through +0x16F: the four command stages, the final command and
// the boolean compose flags the updater reads. NOT a claim about the owner's full allocation size.
struct SCEFUpdaterOwner
{
    DWORD   field00[0x24];                     // +0x000..+0x08F
    SCEFUpdaterCommandStage stage90;           // +0x090  run first (retired-drain stage)
    SCEFUpdaterCommandStage stageB4;           // +0x0B4
    SCEFUpdaterCommandStage stageD8;           // +0x0D8
    DWORD   fieldFC[0x0C];                      // +0x0FC..+0x12B (return word owner+0xFC lives here)
    SCEFUpdaterCommand* finalCommand;          // +0x12C
    SCEFUpdaterCommandStage stage130;          // +0x130  run after the first transform pass
    BYTE    resolveMatrix;                     // +0x154
    BYTE    savePosition;                      // +0x155
    BYTE    field156, field157;                // +0x156..+0x157
    DWORD   positionTransformDepth;            // +0x158
    int     matrixTransformDepth;              // +0x15C
    DWORD   displacementTransformDepth;        // +0x160
    BYTE    concatenateExtraMatrix;            // +0x164
    BYTE    field165, field166, field167;      // +0x165..+0x167
    DWORD   positionAnchorDepth;               // +0x168
    BYTE    composeMatrix130;                  // +0x16C
    BYTE    field16D, field16E, field16F;      // +0x16D..+0x16F
};
C_ASSERT(sizeof(SCEFUpdaterOwner) == 0x170);
C_ASSERT(offsetof(SCEFUpdaterOwner, stage90) == 0x90);
C_ASSERT(offsetof(SCEFUpdaterOwner, stageB4) == 0xB4);
C_ASSERT(offsetof(SCEFUpdaterOwner, stageD8) == 0xD8);
C_ASSERT(offsetof(SCEFUpdaterOwner, finalCommand) == 0x12C);
C_ASSERT(offsetof(SCEFUpdaterOwner, stage130) == 0x130);
C_ASSERT(offsetof(SCEFUpdaterOwner, resolveMatrix) == 0x154);
C_ASSERT(offsetof(SCEFUpdaterOwner, savePosition) == 0x155);
C_ASSERT(offsetof(SCEFUpdaterOwner, concatenateExtraMatrix) == 0x164);
C_ASSERT(offsetof(SCEFUpdaterOwner, composeMatrix130) == 0x16C);

// --------------------------------------------------------------------------------------------------
// The five embedded intrusive-list control blocks. Explicit vptr words (never real virtual classes) so
// the byte layout matches the original CEELinkedList<T> sub-objects exactly. prevOffset/nextOffset hold
// the intra-node link-field byte offsets; traversal in the methods uses the node's named link fields.
// --------------------------------------------------------------------------------------------------

template<class T>
struct SCEFUpdaterShortList            // 0x18-byte control block (child / group lists)
{
    DWORD* listVptr;   // +0x00  embedded CEELinkedList<T> vftable
    DWORD  prevOffset; // +0x04  prev-link byte offset inside a node
    DWORD  nextOffset; // +0x08  next-link byte offset inside a node
    DWORD  count;      // +0x0C
    T*     head;       // +0x10
    T*     tail;       // +0x14
};

struct SCEFUpdaterElementList          // 0x30-byte control block (the three element lists)
{
    DWORD* listVptr;   // +0x00  embedded CEELinkedList<CEFElement> vftable
    DWORD  field04;    // +0x04  not initialized by the constructor
    DWORD  prevOffset; // +0x08
    DWORD  field0C;    // +0x0C  zeroed
    DWORD  field10;    // +0x10  zeroed
    DWORD  field14;    // +0x14  not initialized by the constructor
    DWORD  nextOffset; // +0x18
    DWORD  field1C;    // +0x1C  zeroed
    DWORD  field20;    // +0x20  zeroed
    DWORD  count;      // +0x24
    SCEFUpdaterElement* head; // +0x28
    SCEFUpdaterElement* tail; // +0x2C
};
C_ASSERT(sizeof(SCEFUpdaterElementList) == 0x30);
C_ASSERT(offsetof(SCEFUpdaterElementList, prevOffset) == 0x08);
C_ASSERT(offsetof(SCEFUpdaterElementList, nextOffset) == 0x18);
C_ASSERT(offsetof(SCEFUpdaterElementList, count) == 0x24);
C_ASSERT(offsetof(SCEFUpdaterElementList, head) == 0x28);
C_ASSERT(offsetof(SCEFUpdaterElementList, tail) == 0x2C);

class CEFUpdater
{
public:
    CEFUpdater();                        // 0xC85D30
    virtual void Recycle();              // slot 0  0xC86C00 (returns this to the effect-updater pool)
    virtual ~CEFUpdater();               // slot 1  real dtor 0xC85E50; scalar-deleting thunk 0xC869A0
    virtual void Update();               // slot 2  0xC85F20

    // Non-virtual. Recursively releases the whole subtree, retires live elements/groups, then recycles.
    void ReleaseHierarchy();             // 0xC85EA0

public:
    SCEFUpdaterOwner*  owner;            // +0x04  the effect owner (drives the per-frame compose flags)
    DWORD              field08;          // +0x08  not initialized by the constructor
    CEFUpdater*        siblingPrev;      // +0x0C  child list link (inside the parent updater)
    CEFUpdater*        siblingNext;      // +0x10
    SCEFUpdaterShortList<CEFUpdater> children;        // +0x14
    SCEFUpdaterShortList<SCEFUpdaterGroup> groups;    // +0x2C
    DWORD              field44;          // +0x44  not initialized by the constructor
    SCEFUpdaterElementList elements;         // +0x48
    SCEFUpdaterElementList retiredElements;  // +0x78
    SCEFUpdaterGroup*  groupTailSnapshot;    // +0xA8  snapshot of groups.tail taken each frame
    SCEFUpdaterElement* elementTailSnapshot; // +0xAC  snapshot of elements.tail taken each frame
    SCEFUpdaterElementList transformElements;// +0xB0
};

C_ASSERT(sizeof(CEFUpdater) == 0xE0);
C_ASSERT(offsetof(CEFUpdater, owner) == 0x04);
C_ASSERT(offsetof(CEFUpdater, field08) == 0x08);
C_ASSERT(offsetof(CEFUpdater, siblingPrev) == 0x0C);
C_ASSERT(offsetof(CEFUpdater, siblingNext) == 0x10);
C_ASSERT(offsetof(CEFUpdater, children) == 0x14);
C_ASSERT(offsetof(CEFUpdater, groups) == 0x2C);
C_ASSERT(offsetof(CEFUpdater, field44) == 0x44);
C_ASSERT(offsetof(CEFUpdater, elements) == 0x48);
C_ASSERT(offsetof(CEFUpdater, retiredElements) == 0x78);
C_ASSERT(offsetof(CEFUpdater, groupTailSnapshot) == 0xA8);
C_ASSERT(offsetof(CEFUpdater, elementTailSnapshot) == 0xAC);
C_ASSERT(offsetof(CEFUpdater, transformElements) == 0xB0);
