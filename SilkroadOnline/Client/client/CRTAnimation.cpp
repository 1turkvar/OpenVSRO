#include "CRTAnimation.h"

// ==================================================================================================
// CRTAnimation (G910 seed: ctor 0xC75BC0, dtor 0xC75AC0, GetStatus 0xC75BB0, InitializeUnbound 0xC72FE0,
// InitializeBound 0xC74F10, Reset 0xC74170, BindTargets 0xC741F0, ResetRegisteredTargets 0xC743C0).
//
// The owned vector / map / string lifetimes are the compiler-constructed members; the original's inlined
// vector-buffer / red-black-tree / SSO-string machinery (the collapse list in the analysis: 0xC73980
// iterator++, 0xC73F20 subtree erase, 0xC740A0/0xC74DC0 node alloc, 0xC75090/0xC75620 erase, 0xC75A80 map
// dtor, 0xC74EA0 vector dtor, 0x402C10/0x425BF0 string tidy/assign) re-inlines from those member types.
// The only externally reachable behaviour is the foreign animation-target vtable dispatch (SCRTAnimation-
// TargetVTable), which the typed view in the header expresses directly.
// ==================================================================================================

// 0xC75BC0
CRTAnimation::CRTAnimation()
{
    // m_socketBindings, m_registeredTargets and m_name are compiler-constructed here, matching the
    // original's inlined empty-vector / tree-head / empty-SSO-string construction.
    m_field04 = 0;
    m_resource = NULL;
    m_animationKind = -1;
    m_field3C = 0;
    m_targetSet = NULL;
    m_bindingId = -1;
    m_flag84 = 0;

    // BUG(CL-ANIM-CTOR): the original leaves m_hasRegisteredTargets (+0x40) and m_binding (+0x5C)
    // uninitialized here; the initializers set them later and Reset safely skips the target loop because
    // m_targetSet is null. Deterministically zeroing them would be a behaviour change, so they are left
    // uninitialized to match the binary.

    // The constructor calls the base Reset directly (not a derived virtual dispatch).
    CRTAnimation::Reset();
}

// 0xC75AC0 (non-virtual; the compiler reinstates the vptr and tears down the members).
CRTAnimation::~CRTAnimation()
{
    // Mirror the original's explicit pre-string tree clear; the member destructors of m_registeredTargets,
    // m_name and m_socketBindings then release the (now empty) tree head, the string buffer and the vector
    // buffer. Borrowed targets/socket pointees are non-owning and survive.
    m_registeredTargets.clear();
}

// 0xC75BB0 (slot 3)
DWORD CRTAnimation::GetStatus()
{
    return m_status;
}

// 0xC72FE0 (slot 4)
int CRTAnimation::InitializeUnbound(DWORD field04, DWORD bindingKey, SCRTAnimationResourceView* resource)
{
    m_field04 = field04;
    m_resource = resource;
    m_targetSet = NULL;
    m_hasRegisteredTargets = 0;
    m_binding = NULL;
    m_bindingKey = bindingKey;
    m_bindingId = -1;
    // No Reset and no clearing of the owned containers/string, matching the binary.
    return 1;
}

// 0xC74F10 (slot 0)
int CRTAnimation::InitializeBound(DWORD field04, DWORD bindingKey, SCRTAnimationBindingView* binding,
                                  SCRTAnimationTargetSetView* targets, const LString& name, int bindingId)
{
    m_field04 = field04;
    m_bindingKey = bindingKey;
    m_resource = binding->resource;   // borrowed binding dereferenced without a null check (caller contract)
    m_targetSet = targets;
    m_hasRegisteredTargets = 0;
    m_binding = binding;
    m_name.assign(name, 0, LString::npos);   // full-string assign (0x425BF0: pos 0, count 0xFFFFFFFF)
    m_bindingId = bindingId;
    BindTargets();
    return 1;
}

// 0xC74170 (slot 1)
void CRTAnimation::Reset()
{
    m_fractionalTime = 0.0f;
    m_playbackRate = 1.0f;
    m_blendWeight = 0.0f;
    m_state = 3;
    m_field60 = 0.0f;
    m_field14 = -1;
    m_status = 0;

    if (m_targetSet)
    {
        // Each bound target: Reset40 (byte slot +0x28) THEN Reset28 (byte slot +0x1C). The original's two
        // checked-iterator guards per node (0xB4DD85) are the pooled-list iterator's corruption check and
        // re-inline from the real container.
        for (LList<SCRTAnimationTargetView*>::Type::iterator it = m_targetSet->targets.begin();
             it != m_targetSet->targets.end(); ++it)
        {
            SCRTAnimationTargetView* target = *it;
            target->vptr->Reset40(target);
            target->vptr->Reset28(target);
        }
    }

    m_blendDuration = 0;
    m_blendElapsed = 0;
}

// 0xC741F0
void CRTAnimation::BindTargets()
{
    if (!m_targetSet)
        return;

    // Hand the ACTUAL embedded registry address to each target via BindRegistry36 (byte slot +0x24); a
    // callback may register entries before the final size test below.
    for (LList<SCRTAnimationTargetView*>::Type::iterator it = m_targetSet->targets.begin();
         it != m_targetSet->targets.end(); ++it)
    {
        SCRTAnimationTargetView* target = *it;
        target->vptr->BindRegistry36(target, &m_registeredTargets);
    }

    // BUG(CL-ANIM-BIND): the flag is set only when the registry became non-empty and is never cleared on
    // an empty registry, so a later direct BindTargets call can retain a stale flag.
    if (!m_registeredTargets.empty())
        m_hasRegisteredTargets = 1;
}

// 0xC743C0
void CRTAnimation::ResetRegisteredTargets()
{
    // Requires BOTH the borrowed target set and the registered-targets flag; a non-empty registry alone is
    // insufficient. Invokes only Reset40 (byte slot +0x28); no erase, clear, or flag update.
    if (!m_targetSet || !m_hasRegisteredTargets)
        return;

    for (CRTAnimationTargetMap::iterator it = m_registeredTargets.begin();
         it != m_registeredTargets.end(); ++it)
    {
        SCRTAnimationTargetView* target = it->second.target;
        target->vptr->Reset40(target);
    }
}

// ==================================================================================================
// Per-frame helpers the derived animations' Update calls. They were part of the original CRTAnimation
// but unported until a derived class (CRTAniOneShot) needed them. SetState is self-contained; SampleRange
// and ApplyRange drive the (unported) binding object's keyframe track and interpolator through the
// binding's own helper thunks, declared here as typed externs.
// ==================================================================================================

// Keyframe-track lower_bound / iterator-advance helpers the binding owns (0xBFD850 / 0xBFBD50). The
// original's checked-iterator validation (__invalid_parameter_noinfo per step) is _SECURE_SCL bloat and
// is dropped; the half-open range walk below is behaviour-equivalent.
extern void  (__thiscall* TrackLowerBound)(void* pTrack, SRTAnimationTrackIterator* pOut, const DWORD* pKey); // 0xBFD850
extern void  (__thiscall* TrackIterAdvance)(SRTAnimationTrackIterator* pIter);                                // 0xBFBD50
// The binding interpolator sampler (0xBFC620): returns the track value at a normalized time.
extern float SampleBindingTrack(void* pSampler, float normalizedTime);                                        // 0xBFC620
// The animation resource's frame-count accessor (0xC528C0): lazy-loads the resource, returns its frame
// count. Not a CRTAnimation member (this = the resource), so it is a typed extern on the resource.
extern DWORD (__thiscall* GetAnimationFrameCount)(SCRTAnimationResourceView* pResource);                      // 0xC528C0

// 0xC73140
void CRTAnimation::SetState(int state)
{
    m_field14 = static_cast<int>(m_state);   // remember the previous state
    m_state = static_cast<DWORD>(state);
    if (state == 7 || state == 8)
        m_blendElapsed = 0;                  // entering a timed blend: restart the blend timer
}

// 0xC73020
float CRTAnimation::SampleRange(DWORD fromFrame, DWORD toFrame)
{
    if (fromFrame >= toFrame || !m_field3C || !m_binding)
        return 0.0f;

    void* pSampler = &m_binding->sampler;

    DWORD frameCount = GetAnimationFrameCount(m_resource);
    float normFrom = static_cast<float>(static_cast<double>(fromFrame) / static_cast<double>(frameCount));
    float sampleFrom = SampleBindingTrack(pSampler, normFrom);

    // The original re-runs the resource lazy-load guard before the second sample.
    frameCount = GetAnimationFrameCount(m_resource);
    float normTo = static_cast<float>(static_cast<double>(toFrame) / static_cast<double>(frameCount));
    float sampleTo = SampleBindingTrack(pSampler, normTo);

    return static_cast<float>(m_blendWeight * (sampleTo - sampleFrom));
}

// 0xC74440
int CRTAnimation::ApplyRange(DWORD fromFrame, DWORD toFrame, SRTAnimationApplySink* pSink)
{
    if (!pSink)
        return 0;
    if (!m_binding)
        return 0;
    if (!m_binding->trackCount)        // empty track: nothing to apply
        return 0;

    void* pTrack = &m_binding->trackContainer[0];

    SRTAnimationTrackIterator itFrom;
    SRTAnimationTrackIterator itTo;
    TrackLowerBound(pTrack, &itFrom, &fromFrame);
    TrackLowerBound(pTrack, &itTo, &toFrame);

    for (SRTAnimationTrackIterator it = itFrom; it.node != itTo.node; TrackIterAdvance(&it))
    {
        SRTAnimationTrackNode* pNode = it.node;
        pNode->value20 = toFrame - pNode->key;
        pSink->vptr->Apply(pSink, pNode->value14, this, &pNode->value10);
    }
    return 1;
}
