#include "CCObjAnimation.h"

// ---- engine / module helpers (index names sub_*; typed externs for readability) ------------------
// Resource-manager acquire/release for the engine anim instance.
extern IAnimationInstance* AnimInstance_Acquire(LString* pPath, DWORD dwKey, int nFlags);  // 0x9EF2F0
extern void                AnimInstance_Release(IAnimationInstance* pAnim, LString* pKey);  // 0x9EF0C0
// Resolve a resource record from a resource id (3 type probes), then its narrow name path at +0x124.
extern void*    AnimResource_Resolve(void* pResId);         // 0x93F710
extern LString* AnimResData_GetPath(void* pResData);        // pResData + 0x124

// In-module free helpers (not CCObjAnimation members; reused as-is).
extern void   ScreenToWorldRay(int px, int py, float* pOrigin, float* pFar);                // 0xA5ADE0
extern double RayDistanceToBounds(float* pOrigin, float* pEnd, float* pAabb6, int* pMatrix);// 0xA5B000

// The default animation-set name (entry 0 of the runtime LString table at 0xEC6280) and the global
// anim owner context passed as slot-14's first argument.
extern LString g_strDefaultAnimName;   // 0xEC6280
extern DWORD   g_dwAnimOwnerCtx;       // 0x110F7F8

// ---- ctor / dtor ---------------------------------------------------------------------------------
CCObjAnimation::CCObjAnimation()
    : m_pAnim(0), m_dwResKey(0), m_pResData(0), m_fAnimParam(0.0f)
{
    // m_strResName default-constructs empty.
}

CCObjAnimation::~CCObjAnimation()
{
    if (m_pAnim)
        AnimInstance_Release(m_pAnim, m_strResName.empty() ? 0 : &m_strResName);
    // quirk 6: m_pAnim is intentionally left dangling (never nulled). m_strResName tidies itself.
}

// ---- resource load / reset -----------------------------------------------------------------------
void CCObjAnimation::ResetAnimationResource()
{
    if (m_pAnim)
        AnimInstance_Release(m_pAnim, 0);   // null key => the instance reports its own key (slot 56)
    m_pAnim = 0;
    m_strResName.clear();
}

void CCObjAnimation::LoadCharacterAnimationResource(void* pResId, int nFlags)
{
    m_pResData = AnimResource_Resolve(pResId);
    LoadAnimationByName(AnimResData_GetPath(m_pResData), nFlags);
}

void CCObjAnimation::LoadAnimationByName(LString* pPath, int nFlags)
{
    ResetAnimationResource();
    if (!pPath->empty())
    {
        m_pAnim = AnimInstance_Acquire(pPath, m_dwResKey, nFlags);
        const char chLast = (*pPath)[pPath->size() - 1];
        if (chLast == 'D' || chLast == 'd')
            m_strResName = *pPath;      // remember directory/default-marked names
        else
            m_strResName.clear();
    }
    // quirk 5: an empty path leaves m_pAnim at 0 and the name untouched.
}

// ---- play / find dispatch ------------------------------------------------------------------------
int CCObjAnimation::PlayDefaultAnimation(int nIndex, float fParam4, float fParam5, float fParam6,
                                         float fParam7, float fParam8)
{
    return PlayNamedAnimationWithFallback(&g_strDefaultAnimName, nIndex,
                                          fParam4, fParam5, fParam6, fParam7, fParam8);
}

int CCObjAnimation::PlayNamedAnimationWithFallback(LString* pName, int nIndex, float fParam4,
                                                   float fParam5, float fParam6, float fParam7,
                                                   float fParam8)
{
    LString strLocal = *pName;                       // local copy (original keeps an SEH frame here)
    int hHandle = FindAnimation(&strLocal, nIndex, 1);
    if (hHandle == 0)
    {
        strLocal = g_strDefaultAnimName;             // fall back to the default name and retry
        hHandle = FindAnimation(&strLocal, nIndex, 1);
    }
    if (hHandle == 0)
        return 0;

    OnAnimationPlay(&strLocal, nIndex);              // slot 7 hook
    if (fParam8 > 1.0f)
        fParam8 = 1.0f;
    const int nKind = m_pAnim->GetHandleKind(hHandle);
    if (nKind == 0)
        m_pAnim->Play(hHandle, fParam8, fParam4, fParam7, fParam6);     // quirk 4: fParam7 before fParam6
    else if (nKind == 1)
        m_pAnim->PlayBlend(hHandle, fParam4, fParam5, fParam7, fParam6);
    return hHandle;
}

int CCObjAnimation::PlayNamedAnimation(LString* pName, int nIndex, float fParam4, float fParam5,
                                       float fParam6, float fParam7, float fParam8)
{
    int hHandle = FindAnimation(pName, nIndex, 1);   // no fallback, no local copy
    if (hHandle == 0)
        return 0;

    OnAnimationPlay(pName, nIndex);
    if (fParam8 > 1.0f)
        fParam8 = 1.0f;
    const int nKind = m_pAnim->GetHandleKind(hHandle);
    if (nKind == 0)
        m_pAnim->Play(hHandle, fParam8, fParam4, fParam7, fParam6);
    else if (nKind == 1)
        m_pAnim->PlayBlend(hHandle, fParam4, fParam5, fParam7, fParam6);
    return hHandle;
}

int CCObjAnimation::PlayAnimationOnChannel(int nChannel, int nIndex, float fParam4, float fParam5,
                                           float fParam6, float fParam7, float fParam8)
{
    int hHandle = FindAnimation(&g_strDefaultAnimName, nIndex, nChannel);
    if (fParam8 > 1.0f)
        fParam8 = 1.0f;
    const int nKind = m_pAnim->GetHandleKind(hHandle);
    if (nKind == 0)
        m_pAnim->PlayChannel(nChannel, hHandle, fParam8, fParam4, fParam7, fParam6);  // slot 55
    else if (nKind == 1)
        m_pAnim->PlayBlend(hHandle, fParam4, fParam5, fParam7, fParam6);
    return hHandle;
}

int CCObjAnimation::SetAnimationOnHandle(LString* pName, int nIndex, int nParam4, int bNoFallback)
{
    int hHandle = FindAnimation(pName, nIndex, 1);
    if (hHandle == 0)
    {
        if (bNoFallback)
            return 0;
        hHandle = FindAnimation(&g_strDefaultAnimName, nIndex, 1);
    }
    const int nKind = m_pAnim->GetHandleKind(hHandle);
    if (nKind == -1)
        return 0;   // quirk 3: the original re-calls slot 28 here with the same handle, ignoring it
    if (nKind == 0)
        m_pAnim->SetHandleX(hHandle, nParam4);      // slot 46
    else if (nKind == 1)
        m_pAnim->SetHandleY(hHandle, nParam4);      // slot 47
    return 1;
}

int CCObjAnimation::SetNamedAnimationSpeed(LString* pName, int nIndex, float fSpeed)
{
    int hHandle = FindAnimation(pName, nIndex, 1);
    if (hHandle)
        m_pAnim->SetHandleSpeed(hHandle, fSpeed);   // slot 48
    return hHandle;
}

int CCObjAnimation::FindDefaultAnimation(int nIndex, int nParam3)
{
    return SetAnimationOnHandle(&g_strDefaultAnimName, nIndex, nParam3, 0);
}

void CCObjAnimation::SetDefaultAnimationSpeed(int nIndex, float fSpeed)
{
    SetNamedAnimationSpeed(&g_strDefaultAnimName, nIndex, fSpeed);
}

int CCObjAnimation::FindAnimation(LString* pName, int nIndex, int nKind)
{
    return m_pAnim->FindAnimation(nKind, pName, nIndex);   // slot 42; no null guard (quirk 2)
}

bool CCObjAnimation::HasAnimation(LString* pName, int nIndex, int nKind)
{
    return FindAnimation(pName, nIndex, nKind) != 0;
}

// ---- guarded single-forwarders -------------------------------------------------------------------
int CCObjAnimation::AttachResource(int nValue)
{
    if (m_pAnim)
        return m_pAnim->AttachResource(nValue, 0, 0);   // slot 15
    return 0;
}

void CCObjAnimation::DetachResource(int nValue)
{
    if (m_pAnim)
        m_pAnim->Detach(nValue);                        // slot 61 (quirk 1 on the null path)
}

void CCObjAnimation::SetAnimState(int nValue)
{
    if (m_pAnim)
        m_pAnim->Slot10SetState(nValue);                // slot 10
}

void CCObjAnimation::SetAnimScale(float fValue)
{
    if (m_pAnim)
        m_pAnim->Slot12SetScale(fValue);                // slot 12
}

void CCObjAnimation::ApplyAnimOption(int nValue)
{
    if (m_pAnim)
        m_pAnim->Slot3Apply(nValue);                    // slot 3
}

void CCObjAnimation::RefreshAnimation()
{
    if (m_pAnim)
        m_pAnim->Refresh();                             // slot 27
}

int CCObjAnimation::GetAnimationState()
{
    return m_pAnim->GetState();                          // slot 17; no null guard (quirk 2)
}

void CCObjAnimation::SetAnimationBlendTime(int nValue, float fValue)
{
    if (m_pAnim)
        m_fAnimParam = (float)m_pAnim->SetBlendTime(g_dwAnimOwnerCtx, nValue, fValue);   // slot 14
}

void CCObjAnimation::SetAnimationBlendTimeEx(int nValue, int nContext, float fValue)
{
    if (m_pAnim)
        m_fAnimParam = (float)m_pAnim->SetBlendTime(nContext, nValue, fValue);           // slot 14, explicit ctx
}

// ---- empty hook ----------------------------------------------------------------------------------
void CCObjAnimation::OnAnimationPlay(LString* pName, int nIndex)
{
    // slot 7 nullsub (empty); CCObjCharacter overrides it.
    (void)pName;
    (void)nIndex;
}

// ---- ray / bounds metric -------------------------------------------------------------------------
double CCObjAnimation::ComputeAnimationMetric(float* pRayOrigin, float* pRayEnd)
{
    if (!m_pAnim)
        return -1.0;
    return RayDistanceToBounds(pRayOrigin, pRayEnd, m_pAnim->GetBoundingBox(), m_pAnim->GetTransform());
}

double CCObjAnimation::ComputeAnimationMetricFromPosition(int* pScreenXY)
{
    float rayOrigin[3];
    float rayEnd[3];
    ScreenToWorldRay(pScreenXY[0], pScreenXY[1], rayOrigin, rayEnd);
    return ComputeAnimationMetric(rayOrigin, rayEnd);
}
