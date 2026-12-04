#include "CCObjAnimation.h"
#include "CCompoundObj.h"            // SCompoundBounds (the AABB record ICompoundObj::GetBounds returns)
#include "Data/SObjectDefinition.h"  // m_pResData (strModelFile)
#include "Data/RefShopLookups.h"     // g_GlobalDataManager.FindObjectRecordById (0x93F710)
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime

// ---- engine / module helpers (index names sub_*; typed externs for readability) ------------------
// Resource-manager acquire/release of the engine model (free wrappers over the model cache).
extern ICompoundObj* AnimInstance_Acquire(LString* pPath, DWORD dwKey, int nFlags);  // 0x9EF2F0
extern void          AnimInstance_Release(ICompoundObj* pAnim, LString* pKey);      // 0x9EF0C0

// In-module free helpers (not CCObjAnimation members; reused as-is).
extern void   ScreenToWorldRay(int px, int py, float* pOrigin, float* pFar);         // 0xA5ADE0
extern double RayDistanceToBounds(float* pOrigin, float* pEnd, const SCompoundBounds* pBounds,
                                  const void* pTransform);                           // 0xA5B000

// The default animation-set name (entry 0 of the runtime LString table at 0xEC6280) and this frame's
// elapsed time, slot 14's first argument.
extern LString g_strDefaultAnimName;   // 0xEC6280

namespace
{
    // ICompoundObj::GetAttachedOperationIndex (slot 28) kinds of an animation handle.
    const int kHandleKindNone     = -1;
    const int kHandleKindGeometry = 0;   // queue type-0 / type-2 / type-7 commands
    const int kHandleKindBlend    = 1;   // queue type-1 / type-5 commands
}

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
        AnimInstance_Release(m_pAnim, 0);   // null key => the model reports its own key (slot 56)
    m_pAnim = 0;
    m_strResName.clear();
}

void CCObjAnimation::LoadCharacterAnimationResource(DWORD dwRefObjId, int nFlags)
{
    m_pResData = g_GlobalDataManager.FindObjectRecordById(dwRefObjId);
    LoadAnimationByName(&m_pResData->strModelFile, nFlags);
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
void* CCObjAnimation::PlayDefaultAnimation(int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags,
                                           float fBlend, float fRange)
{
    return PlayNamedAnimationWithFallback(&g_strDefaultAnimName, nIndex,
                                          dwMode, dwParam5, dwFlags, fBlend, fRange);
}

void* CCObjAnimation::PlayNamedAnimationWithFallback(LString* pName, int nIndex, DWORD dwMode,
                                                     DWORD dwParam5, DWORD dwFlags, float fBlend,
                                                     float fRange)
{
    LString strLocal = *pName;                       // local copy (original keeps an SEH frame here)
    void* pHandle = FindAnimation(&strLocal, nIndex, 1);
    if (!pHandle)
    {
        strLocal = g_strDefaultAnimName;             // fall back to the default name and retry
        pHandle = FindAnimation(&strLocal, nIndex, 1);
    }
    if (!pHandle)
        return 0;

    OnAnimationPlay(&strLocal, nIndex);              // slot 7 hook
    if (fRange > 1.0f)
        fRange = 1.0f;
    const int nKind = m_pAnim->GetAttachedOperationIndex(pHandle);                       // slot 28
    if (nKind == kHandleKindGeometry)
        m_pAnim->QueueGeometryCommandTypeZero(pHandle, fRange, dwMode, fBlend, dwFlags);  // slot 29
    else if (nKind == kHandleKindBlend)
        m_pAnim->QueueGeometryCommandTypeOne(pHandle, dwMode, dwParam5, fBlend, dwFlags); // slot 30
    return pHandle;
}

void* CCObjAnimation::PlayNamedAnimation(LString* pName, int nIndex, DWORD dwMode, DWORD dwParam5,
                                         DWORD dwFlags, float fBlend, float fRange)
{
    void* pHandle = FindAnimation(pName, nIndex, 1);   // no fallback, no local copy
    if (!pHandle)
        return 0;

    OnAnimationPlay(pName, nIndex);
    if (fRange > 1.0f)
        fRange = 1.0f;
    const int nKind = m_pAnim->GetAttachedOperationIndex(pHandle);
    if (nKind == kHandleKindGeometry)
        m_pAnim->QueueGeometryCommandTypeZero(pHandle, fRange, dwMode, fBlend, dwFlags);
    else if (nKind == kHandleKindBlend)
        m_pAnim->QueueGeometryCommandTypeOne(pHandle, dwMode, dwParam5, fBlend, dwFlags);
    return pHandle;
}

void* CCObjAnimation::PlayAnimationOnChannel(int nChannel, int nIndex, DWORD dwMode, DWORD dwParam5,
                                             DWORD dwFlags, float fBlend, float fRange)
{
    void* pHandle = FindAnimation(&g_strDefaultAnimName, nIndex, nChannel);
    if (!pHandle)
        return 0;

    if (fRange > 1.0f)
        fRange = 1.0f;
    const int nKind = m_pAnim->GetAttachedOperationIndex(pHandle);
    if (nKind == kHandleKindGeometry)
        m_pAnim->QueueResourceCommandTypeSeven(nChannel, pHandle, fRange, dwMode, fBlend, dwFlags);  // slot 55
    else if (nKind == kHandleKindBlend)
        m_pAnim->QueueGeometryCommandTypeOne(pHandle, dwMode, dwParam5, fBlend, dwFlags);
    return pHandle;
}

int CCObjAnimation::SetAnimationOnHandle(LString* pName, int nIndex, DWORD dwParam, int bNoFallback)
{
    void* pHandle = FindAnimation(pName, nIndex, 1);
    if (!pHandle)
    {
        if (bNoFallback)
            return 0;
        pHandle = FindAnimation(&g_strDefaultAnimName, nIndex, 1);
        if (!pHandle)
            return 0;
    }
    const int nKind = m_pAnim->GetAttachedOperationIndex(pHandle);
    if (nKind == kHandleKindNone)
        return 0;   // quirk 3: the original re-calls slot 28 here with the same handle, ignoring it
    if (nKind == kHandleKindGeometry)
        m_pAnim->QueueGeometryCommandTypeTwo(pHandle, dwParam);     // slot 46
    else if (nKind == kHandleKindBlend)
        m_pAnim->QueueGeometryCommandTypeFive(pHandle, dwParam);    // slot 47
    return 1;
}

void* CCObjAnimation::SetNamedAnimationSpeed(LString* pName, int nIndex, float fWeight)
{
    void* pHandle = FindAnimation(pName, nIndex, 1);
    if (pHandle)
        m_pAnim->QueueWeightCommand(pHandle, fWeight);              // slot 48
    return pHandle;
}

int CCObjAnimation::FindDefaultAnimation(int nIndex, DWORD dwParam)
{
    return SetAnimationOnHandle(&g_strDefaultAnimName, nIndex, dwParam, 0);
}

void CCObjAnimation::SetDefaultAnimationSpeed(int nIndex, float fWeight)
{
    SetNamedAnimationSpeed(&g_strDefaultAnimName, nIndex, fWeight);
}

void* CCObjAnimation::FindAnimation(LString* pName, int nIndex, int nKind)
{
    return m_pAnim->FindOrCreateAnimation(nKind, *pName, nIndex);  // slot 42; no null guard (quirk 2)
}

bool CCObjAnimation::HasAnimation(LString* pName, int nIndex, int nKind)
{
    return FindAnimation(pName, nIndex, nKind) != 0;
}

// ---- guarded single-forwarders -------------------------------------------------------------------
int CCObjAnimation::AttachResource(void* pResource)
{
    if (m_pAnim)
        return m_pAnim->DispatchResourceOperation(pResource, 0, 0);    // slot 15
    return 0;
}

void CCObjAnimation::DetachResource(void* pRequest)
{
    if (m_pAnim)
        m_pAnim->ReturnZeroForRequestC(pRequest);                      // slot 61 (quirk 1 on the null path)
}

void CCObjAnimation::SetModelPosition(const D3DXVECTOR3* pPosition)
{
    if (m_pAnim)
        m_pAnim->SetPosition(pPosition);                               // slot 10
}

void CCObjAnimation::SetModelYaw(float fYaw)
{
    if (m_pAnim)
        m_pAnim->SetYaw(fYaw);                                         // slot 12
}

void CCObjAnimation::SetModelTransform(const D3DXMATRIX* pMatrix)
{
    if (m_pAnim)
        m_pAnim->SetTransform(pMatrix);                                // slot 3
}

void CCObjAnimation::RefreshAnimation()
{
    if (m_pAnim)
        m_pAnim->RefreshGeometryAndAnimation();                        // slot 27
}

void* CCObjAnimation::FindNodeTransform(const LString& strName)
{
    return m_pAnim->FindNodeTransform(strName);                         // slot 17; no null guard (quirk 2)
}

void CCObjAnimation::SetAnimationBlendTime(int bActive, float fEmissionScale)
{
    if (m_pAnim)
        m_fAnimParam = (float)m_pAnim->Update(g_dwElapsedTime, bActive, fEmissionScale);   // slot 14
}

void CCObjAnimation::SetAnimationBlendTimeEx(int bActive, int nElapsedMs, float fEmissionScale)
{
    if (m_pAnim)
        m_fAnimParam = (float)m_pAnim->Update(nElapsedMs, bActive, fEmissionScale);         // slot 14, explicit time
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
    const void* pTransform = m_pAnim->GetTransform();                                  // slot 6
    const SCompoundBounds* pBounds = static_cast<const SCompoundBounds*>(m_pAnim->GetBounds());  // slot 4
    return RayDistanceToBounds(pRayOrigin, pRayEnd, pBounds, pTransform);
}

double CCObjAnimation::ComputeAnimationMetricFromPosition(int* pScreenXY)
{
    float rayOrigin[3];
    float rayEnd[3];
    ScreenToWorldRay(pScreenXY[0], pScreenXY[1], rayOrigin, rayEnd);
    return ComputeAnimationMetric(rayOrigin, rayEnd);
}
