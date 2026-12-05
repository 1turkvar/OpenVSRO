#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector / LList / LMap / LString over the pooled allocator
#include "PrimAniGroup.h"    // SAniTypeEntry: the animation type an animation is bound to

class CPrimAnimation;        // the played animation resource (CPrimAnimation.h)
class CRTSocket;             // a bound skeleton socket (CRTSocket.h)
class CRTSkeleton;           // BindAnimationTargets

// CRTAnimation (RTTI .?AVCRTAnimation@@; primary vftable 0xE0E4C0). Abstract polymorphic ROOT of the
// runtime-animation node hierarchy (CRTAniCyclic / CRTAniOneShot derive from it, each with its own
// complete-object vtable). sizeof 0x88.
//
// SECONDARY-VTABLE NOTE. The old header read the two .rdata references to GetStatus (0xE0E4CC and
// 0xE0E4E4) as a second/interface vtable and deferred the class. G53b_dump_vtable.tsv resolves this:
// 0xE0E4CC is this root's slot 3, 0xE0E4E4 is the inherited slot 3 of CRTAniCyclic's SEPARATE complete-
// object vtable (same GetStatus, single-inheritance reuse). There is no interface base and no secondary
// vptr inside CRTAnimation, so NO IPrimSound-style minimal base is modelled. The class is one polymorphic
// root with five slots; the seed destructor at 0xC75AC0 is NON-virtual (slot 0 is InitializeBound, not a
// deleting dtor), so no virtual destructor slot is added.
//
// Virtual layout (declaration order == vtable slot order):
//   slot 0 +0x00  InitializeBound   0xC74F10
//   slot 1 +0x04  Reset             0xC74170
//   slot 2 +0x08  Update (pure)     __purecall 0xB436FD; derived bodies supply the real Update
//   slot 3 +0x0C  GetStatus         0xC75BB0
//   slot 4 +0x10  InitializeUnbound 0xC72FE0
//
// The animation methods drive FOREIGN animation-target objects through their vtables (byte slots +0x1C,
// +0x24, +0x28). Those target classes are not recoverable from this dump, so the target is modelled below
// as a sized typed view carrying exactly the vtable thunk contract the seeds call; it owns no storage here
// and is never constructed by this file.

// --------------------------------------------------------------------------------------------------
// Borrowed foreign-object prefix views (not owners of the foreign storage; only accessed offsets are
// modelled). Sizes are the minimal pointer-identity prefix the eight seed methods dereference, not a
// claim about the foreign object's complete allocation.
// --------------------------------------------------------------------------------------------------

// Foreign animation-target object, declared ahead of the structures that reference it (circular: the
// vtable names the target, the registry map's value names the target, the target names the vtable).
struct SCRTAnimationTargetView;

// +0x48 owned registered-target map mapped value (8 bytes => tree-node +0x10..+0x17). ResetRegisteredTargets
// reads target at node +0x10; field04 preserves the remaining payload word (semantics not established).
struct SCRTAnimationRegisteredTargetElem
{
    SCRTAnimationTargetView* target;   // +0x00 => node +0x10
    DWORD field04;                     // +0x04 => node +0x14
};
C_ASSERT(sizeof(SCRTAnimationRegisteredTargetElem) == 0x08);
C_ASSERT(offsetof(SCRTAnimationRegisteredTargetElem, target) == 0x00);
C_ASSERT(offsetof(SCRTAnimationRegisteredTargetElem, field04) == 0x04);

// The owned registry (+0x48): ordinary DWORD key, 8-byte value; node stride 0x1C reproduces the observed
// 28-byte tree node (12-byte links + 12-byte pair<const DWORD, value> + color + nil + pad).
typedef LMap<DWORD, SCRTAnimationRegisteredTargetElem>::Type CRTAnimationTargetMap;

// The foreign target's vtable. The three thunks below are the complete call contract the seeds use (byte
// offsets named in decimal, NOT recovered source method names). Return values are ignored, so void is a
// usable call-site contract.
struct SCRTAnimationTargetVTable
{
    DWORD slot00, slot04, slot08, slot0C, slot10, slot14, slot18;
    void (__thiscall* Reset28)(SCRTAnimationTargetView*);                                 // +0x1C
    // +0x20 (decimal 32): the per-event callback CRTAniOneShot::FireRegisteredEvents dispatches for
    // each registered target in a fired frame range, passing the target's registry payload word.
    void (__thiscall* Fire32)(SCRTAnimationTargetView*, DWORD payload);                   // +0x20
    void (__thiscall* BindRegistry36)(SCRTAnimationTargetView*, CRTAnimationTargetMap*);  // +0x24
    void (__thiscall* Reset40)(SCRTAnimationTargetView*);                                  // +0x28
};
C_ASSERT(sizeof(SCRTAnimationTargetVTable) == 0x2C);
C_ASSERT(offsetof(SCRTAnimationTargetVTable, Reset28) == 0x1C);
C_ASSERT(offsetof(SCRTAnimationTargetVTable, BindRegistry36) == 0x24);
C_ASSERT(offsetof(SCRTAnimationTargetVTable, Reset40) == 0x28);

struct SCRTAnimationTargetView
{
    const SCRTAnimationTargetVTable* vptr;   // +0x00  only accessed field
};
C_ASSERT(sizeof(SCRTAnimationTargetView) == 0x04);

// The borrowed target set (+0x44). At foreign +0x08 is a pooled list of target pointers (circular head at
// +0x0C, count +0x10); the seeds read only head and node next/value through real list iterators. No seed
// owns or frees the target set, its list, or its targets.
struct SCRTAnimationTargetSetView
{
    DWORD field00;                                        // +0x00
    DWORD field04;                                        // +0x04
    LList<SCRTAnimationTargetView*>::Type targets;        // +0x08  base +0x08, head +0x0C, count +0x10
};
C_ASSERT(sizeof(LList<SCRTAnimationTargetView*>::Type) == 0x0C);
C_ASSERT(sizeof(SCRTAnimationTargetSetView) == 0x14);
C_ASSERT(offsetof(SCRTAnimationTargetSetView, targets) == 0x08);

// --------------------------------------------------------------------------------------------------
// Owned socket-binding vector element (+0x18, stride 8): a borrowed socket pointer plus a source track
// index. Inserted by the supplementary binder 0xC758F0; the eight seeds only construct/destroy the vector.
// --------------------------------------------------------------------------------------------------
struct SCRTAnimationSocketBindingElem
{
    CRTSocket* socket;                 // +0x00  the skeleton socket named like the track
    DWORD trackIndex;                  // +0x04  source 44-byte-record index
};
C_ASSERT(sizeof(SCRTAnimationSocketBindingElem) == 0x08);
C_ASSERT(offsetof(SCRTAnimationSocketBindingElem, socket) == 0x00);
C_ASSERT(offsetof(SCRTAnimationSocketBindingElem, trackIndex) == 0x04);

typedef LVector<SCRTAnimationSocketBindingElem>::Type CRTAnimationSocketBindings;

// --------------------------------------------------------------------------------------------------
// The per-frame event sink. The derived animations' Update walks the events of the bound animation
// type (m_binding->mapEvents) in the frame range just played (ApplyRange) and hands each to the sink.
// --------------------------------------------------------------------------------------------------

class CRTAnimation;   // referenced by the apply-sink vtable below

// The apply sink is Update's context argument: the object ApplyRange drives once per keyframe in range.
struct SRTAnimationApplySink;
struct SRTAnimationApplySinkVTable
{
    // slot 0: receives (sink, node.value14, the animation, &node.value10).
    void (__thiscall* Apply)(SRTAnimationApplySink* pSelf, DWORD value, CRTAnimation* pAnimation, void* pPayload);
};
struct SRTAnimationApplySink
{
    const SRTAnimationApplySinkVTable* vptr;   // +0x00
};

// --------------------------------------------------------------------------------------------------

class CRTAnimation
{
public:
    CRTAnimation();                                     // 0xC75BC0
    ~CRTAnimation();                                    // 0xC75AC0 (NON-virtual, per vtable analysis)

    // slot 0 (0xC74F10): bind to a resolved binding/target-set, copy the name, then BindTargets.
    virtual int InitializeBound(DWORD field04, DWORD bindingKey, SAniTypeEntry* binding,
                                SCRTAnimationTargetSetView* targets, const LString& name, int bindingId);

    // slot 1 (0xC74170): reset playback scalars; if a target set is bound, Reset40 then Reset28 each target.
    virtual void Reset();

    // slot 2: abstract per-frame advance (__purecall in this root; derived classes supply the body).
    virtual int Update(int delta, float* output, DWORD context) = 0;

    // slot 3 (0xC75BB0): return the status/cursor word.
    virtual DWORD GetStatus();

    // slot 4 (0xC72FE0): bind to a resource without a target set.
    virtual int InitializeUnbound(DWORD field04, DWORD bindingKey, CPrimAnimation* resource);

    // 0xC741F0 (non-virtual): hand &m_registeredTargets to every bound target via BindRegistry36, then set
    // m_hasRegisteredTargets when the registry became non-empty.
    void BindTargets();

    // 0xC743C0 (non-virtual): if bound and registered, call Reset40 on every registered target in key order.
    void ResetRegisteredTargets();

    // 0xC73140 (non-virtual): remember the current state as the previous state, set the new state, and
    // zero the blend timer when entering a timed blend (state 7 or 8). The derived per-frame Update uses
    // it for every state transition.
    void SetState(int state);

    // 0xC73020 (non-virtual): sample the bound binding track at the normalized from/to frames and return
    // the weighted sample delta. Returns 0 when the range is empty or the animation is not bound.
    float SampleRange(DWORD fromFrame, DWORD toFrame);

    // 0xC74440 (non-virtual): drive the apply sink over every keyframe in [fromFrame, toFrame) of the
    // bound binding track; stamps each node's (toFrame - key). Returns 0 when there is nothing to apply.
    int ApplyRange(DWORD fromFrame, DWORD toFrame, SRTAnimationApplySink* pSink);

    // 0xC731C0 (non-virtual; CAniMixer's command 2): unless state 1, sync the playback to a mixer cycle:
    // nCycleLength 0 plays at rate 1 from frame 0, otherwise the rate maps nCycleLength onto the
    // animation and the frame is nCycleTime scaled likewise; then state 1.
    void SetFrameRange(DWORD nCycleTime, DWORD nCycleLength);

    // 0xC72FD0 (inlined accessor): the playback rate (frames per ms).
    void SetPlaybackRate(float fRate)   { m_playbackRate = fRate; }

    // 0xC758F0 (non-virtual): once (while no socket is bound), bind every track to the socket of the same
    // name in pSkeleton's branch m_bindingKey.
    void BindAnimationTargets(CRTSkeleton* pSkeleton);

public:
    // vptr occupies +0x00.
    DWORD                        m_field04;               // +0x04  first initialization argument
    CPrimAnimation*              m_resource;              // +0x08  borrowed: the played animation (binding->pAnimation when bound)
    int                          m_animationKind;         // +0x0C  ctor -1; derived resets write 0/1
    DWORD                        m_state;                 // +0x10  Reset writes 3
    int                          m_field14;               // +0x14  Reset writes -1
    CRTAnimationSocketBindings   m_socketBindings;        // +0x18  owned (base +0x18, first/last/end)
    DWORD                        m_bindingKey;            // +0x28  second initialization argument
    DWORD                        m_status;                // +0x2C  GetStatus returns this; Reset 0
    float                        m_fractionalTime;        // +0x30  Reset 0
    float                        m_playbackRate;          // +0x34  Reset 1
    float                        m_blendWeight;           // +0x38  Reset 0
    DWORD                        m_field3C;               // +0x3C  ctor 0
    DWORD                        m_hasRegisteredTargets;  // +0x40  BindTargets sets 1 (NOT ctor-initialized)
    SCRTAnimationTargetSetView*  m_targetSet;             // +0x44  borrowed
    CRTAnimationTargetMap        m_registeredTargets;     // +0x48  owned (base +0x48, head +0x4C, size +0x50)
    DWORD                        m_blendElapsed;          // +0x54  Reset 0
    DWORD                        m_blendDuration;         // +0x58  Reset 0
    SAniTypeEntry*               m_binding;               // +0x5C  borrowed animation type: events + blend curve (NOT ctor-initialized)
    float                        m_field60;               // +0x60  Reset 0
    LString                      m_name;                  // +0x64  owned pooled narrow string
    int                          m_bindingId;             // +0x80  ctor/unbound -1, bound sixth argument
    BYTE                         m_flag84;                // +0x84  ctor 0
    BYTE                         m_padding85[3];          // +0x85  four-byte tail alignment
};

C_ASSERT(sizeof(void*) == 4);
C_ASSERT(sizeof(DWORD) == 4);
C_ASSERT(sizeof(float) == 4);
C_ASSERT(sizeof(CRTAnimationSocketBindings) == 0x10);
C_ASSERT(sizeof(CRTAnimationTargetMap) == 0x0C);
C_ASSERT(sizeof(LString) == 0x1C);
C_ASSERT(offsetof(CRTAnimation, m_field04) == 0x04);
C_ASSERT(offsetof(CRTAnimation, m_resource) == 0x08);
C_ASSERT(offsetof(CRTAnimation, m_animationKind) == 0x0C);
C_ASSERT(offsetof(CRTAnimation, m_state) == 0x10);
C_ASSERT(offsetof(CRTAnimation, m_field14) == 0x14);
C_ASSERT(offsetof(CRTAnimation, m_socketBindings) == 0x18);
C_ASSERT(offsetof(CRTAnimation, m_bindingKey) == 0x28);
C_ASSERT(offsetof(CRTAnimation, m_status) == 0x2C);
C_ASSERT(offsetof(CRTAnimation, m_fractionalTime) == 0x30);
C_ASSERT(offsetof(CRTAnimation, m_playbackRate) == 0x34);
C_ASSERT(offsetof(CRTAnimation, m_blendWeight) == 0x38);
C_ASSERT(offsetof(CRTAnimation, m_field3C) == 0x3C);
C_ASSERT(offsetof(CRTAnimation, m_hasRegisteredTargets) == 0x40);
C_ASSERT(offsetof(CRTAnimation, m_targetSet) == 0x44);
C_ASSERT(offsetof(CRTAnimation, m_registeredTargets) == 0x48);
C_ASSERT(offsetof(CRTAnimation, m_blendElapsed) == 0x54);
C_ASSERT(offsetof(CRTAnimation, m_blendDuration) == 0x58);
C_ASSERT(offsetof(CRTAnimation, m_binding) == 0x5C);
C_ASSERT(offsetof(CRTAnimation, m_field60) == 0x60);
C_ASSERT(offsetof(CRTAnimation, m_name) == 0x64);
C_ASSERT(offsetof(CRTAnimation, m_bindingId) == 0x80);
C_ASSERT(offsetof(CRTAnimation, m_flag84) == 0x84);
C_ASSERT(sizeof(CRTAnimation) == 0x88);
