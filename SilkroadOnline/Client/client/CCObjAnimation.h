#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"       // LString (pooled std::string)
#include "IAnimationInstance.h"  // the opaque engine anim interface wrapped by m_pAnim

// CCObjAnimation (RTTI .?AVCCObjAnimation@@, vftable 0xDE5BC0, 9 slots). No base. A thin wrapper over
// an engine animation instance (m_pAnim): every operation forwards to a numbered vtable slot of
// m_pAnim and almost all guard on m_pAnim != 0. The derived class CCObjCharacter (0xDE5FD8) extends
// it. sizeof 0x30. One container, the resource-name LString at +0x0C. The float arguments' roles are
// not recovered, so they carry neutral parameter names.
class CCObjAnimation
{
public:
    // 0xA5B3A0: vptr; m_pAnim=0, m_dwResKey=0, empty name, m_pResData=0, m_fAnimParam=0.
    CCObjAnimation();
    // slot 0 / body 0xA5B3D0: release the anim instance (if any), tidy the name string. Leaves
    // m_pAnim dangling (quirk 6).
    virtual ~CCObjAnimation();
    // slot 1 (0xA5B480): release the anim instance and clear the name.
    virtual void ResetAnimationResource();
    // slot 2 (0xA5B520): resolve a resource record and load its animation set by name.
    virtual void LoadCharacterAnimationResource(void* pResId, int nFlags);
    // slot 3 (0xA5B6D0): play the default-named animation (forwards to the fallback player).
    virtual int  PlayDefaultAnimation(int nIndex, float fParam4, float fParam5, float fParam6, float fParam7, float fParam8);
    // slot 4 (0xA5A9F0): play an animation on a channel (default name, kind from nChannel).
    virtual int  PlayAnimationOnChannel(int nChannel, int nIndex, float fParam4, float fParam5, float fParam6, float fParam7, float fParam8);
    // slot 5 (0xA5ABA0): apply the default-named animation to a handle (no fallback).
    virtual int  FindDefaultAnimation(int nIndex, int nParam3);
    // slot 6 (0xA5ABC0): set the default-named animation's speed.
    virtual void SetDefaultAnimationSpeed(int nIndex, float fSpeed);
    // slot 7 (0xA5ABE0, nullsub): empty play hook; CCObjCharacter overrides it. Kept to preserve the
    // vtable slot count so derived overrides land at the right offsets (quirk 8).
    virtual void OnAnimationPlay(LString* pName, int nIndex);
    // slot 8 (0xA5AC60): refresh the anim instance.
    virtual void RefreshAnimation();

    // ---- non-virtual members (forwarders / helpers) ----
    // 0xA5B4B0: Reset, then acquire the anim instance for pPath and remember the name if it ends 'D'/'d'.
    void LoadAnimationByName(LString* pPath, int nFlags);
    // 0xA5B550: find pName (falling back to the default name), fire the hook, dispatch by handle kind.
    int  PlayNamedAnimationWithFallback(LString* pName, int nIndex, float fParam4, float fParam5, float fParam6, float fParam7, float fParam8);
    // 0xA5A930: like the above but no fallback and no local name copy.
    int  PlayNamedAnimation(LString* pName, int nIndex, float fParam4, float fParam5, float fParam6, float fParam7, float fParam8);
    // 0xA5AAA0: find pName (fallback unless bNoFallback), then set it on a handle by kind.
    int  SetAnimationOnHandle(LString* pName, int nIndex, int nParam4, int bNoFallback);
    // 0xA5AB40: find pName, set its playback speed.
    int  SetNamedAnimationSpeed(LString* pName, int nIndex, float fSpeed);
    // 0xA5A8E0: forward to the anim instance's find (no null guard - quirk 2).
    int  FindAnimation(LString* pName, int nIndex, int nKind);
    // 0xA5A900: whether FindAnimation returns a non-zero handle.
    bool HasAnimation(LString* pName, int nIndex, int nKind);
    // 0xA5ABF0 / 0xA5AC40: attach/detach a resource on the anim instance (guarded).
    int  AttachResource(int nValue);
    void DetachResource(int nValue);
    // 0xA5A880 / 0xA5A8C0 / 0xA5A8A0: guarded single-argument forwarders (quirk 1 on the null path).
    void SetAnimState(int nValue);      // slot 10
    void SetAnimScale(float fValue);    // slot 12
    void ApplyAnimOption(int nValue);   // slot 3
    // 0xA5ACE0: get the anim instance state (no null guard - quirk 2).
    int  GetAnimationState();
    // 0xA5AC80 / 0xA5ACB0: set the blend time; the returned double is kept in m_fAnimParam.
    void SetAnimationBlendTime(int nValue, float fValue);
    void SetAnimationBlendTimeEx(int nValue, int nContext, float fValue);
    // 0xA5B280: ray distance to the current animation's bounds (-1.0 when there is no instance).
    double ComputeAnimationMetric(float* pRayOrigin, float* pRayEnd);
    // 0xA5B2C0: build a ray from a screen point then measure to the bounds.
    double ComputeAnimationMetricFromPosition(int* pScreenXY);

public:
    IAnimationInstance* m_pAnim;   // +0x04  engine anim instance (0 when unloaded)
    DWORD   m_dwResKey;            // +0x08  resource key (2nd arg to the acquire helper)
    LString m_strResName;          // +0x0C  (0x1C) remembered resource/animation-set name
    void*   m_pResData;            // +0x28  resolved resource record (name LString at +0x124)
    float   m_fAnimParam;          // +0x2C  last blend-time result
};

C_ASSERT(sizeof(CCObjAnimation) == 0x30);
C_ASSERT(offsetof(CCObjAnimation, m_pAnim) == 0x04);
C_ASSERT(offsetof(CCObjAnimation, m_dwResKey) == 0x08);
C_ASSERT(offsetof(CCObjAnimation, m_strResName) == 0x0C);
C_ASSERT(offsetof(CCObjAnimation, m_pResData) == 0x28);
C_ASSERT(offsetof(CCObjAnimation, m_fAnimParam) == 0x2C);
