#include "NavMesh_new/RegionManagerBody.h"   // IRegionManager / g_pRegionManager (winsock2.h before windows.h)
#include "SGWndRuntimeClass.h"
#include "CISkillObj.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "EngineCommon/EngineMath.h"            // Vector3
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes
#include "CCObjAnimation.h"                     // the model of a VISUAL_MODEL skill
#include "ICompoundObj.h"
#include "CICPlayer.h"                          // g_pLocalPlayer (detection levels / detected effects)
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "SAttachedEffectInfo.h"
#include "SEffectInstanceView.h"
#include "SEffectManagerView.h"
#include "SRenderContextView.h"
#include "SSkillDataView.h"
#include "SSkillRowView.h"

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class record and class id of CISkillObj (data of the class registration).
// 0x00EF1C08 (registered at 0xD76630): "CISkillObj", sizeof 0x268, base CIGIDObject.
SGWndRuntimeClass g_CISkillObjRuntimeClass("CISkillObj", CISkillObj::CreateObject, CISkillObj::DestroyObject,
                                           &g_CIGIDObjectRuntimeClass, sizeof(CISkillObj), 0);

class CEntityManager;
extern CEntityManager* g_pEntityManager; // 0x0110F7D8

// The engine render context (renderer, effect manager, effect time; unported).
extern SRenderContextView g_renderContextView;   // 0x01112FB0

// The global-id hash map behind 0xA95DC0 (instance 0x0110AF80, unported): the skill table rows.
struct SGlobalIdHashMapView;
extern SGlobalIdHashMapView g_globalIdHashMap;   // 0x0110AF80

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
extern void (__thiscall* CEntityManager_DeferEntityRemoval)(CEntityManager* pManager, CIEntity* pEntity); // 0xBA3770
extern CIEntity* (__thiscall* FindMappedValueById)(CEntityManager* pManager, DWORD dwEntityId);  // 0x517250
// CGlobalDataManager::FindSkillDataOnDemand (unported): the skill record of dwSkillId.
extern SSkillDataView* (__thiscall* FindSkillDataOnDemand)(CGlobalDataManager* pMgr, DWORD dwSkillId); // 0x93F250
// The skill table row of nId (free; receiver = the global-id hash map; logs a miss).
extern const SSkillRowView* (__thiscall* FindInGlobalIdHashMapOrLog)(SGlobalIdHashMapView* pMap, int nId); // 0xA95DC0
// Raise the 32 slot levels of the set mask bits to pMask->dwLevel (bReset: zero them first) (free).
extern void ApplyMaxToMaskedSlots(int bReset, const SSkillDataView::SLevelMask* pMask, DWORD adwSlots[32]); // 0x9C7830

namespace
{
    const DWORD kDetectionIntervalMs = 1000;
    const float kEffectHeight        = 10.0f;    // the effect sits this far above the world position
    const int   kStealthKinds        = 32;
    // Bit of SSkillDataView::SLevelMask::dwMask that makes a skill object stealthy (timer + check).
    const DWORD kStealthMaskCheck    = 0x04;

    // The comparison results of Render's stealth test.
    enum { STEALTH_NONE = 0, STEALTH_SEEN = 1, STEALTH_HIDDEN = 2 };
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9DF840
CISkillObj::CISkillObj()
{
    m_fYaw = 0.0f;
    m_pEffect = NULL;
    m_bDetected = 0;
}

// 0x9DF880; scalar deleting dtor 0x9DFAE0.
CISkillObj::~CISkillObj()
{
    if (m_pEffect)
    {
        m_pEffect->vfptr->Release(m_pEffect);
        m_pEffect = NULL;
    }
    // ~CIGIDObject (0x9C2460).
}

// 0x9DFA70
CISkillObj* CISkillObj::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CISkillObj));
    if (!pBlock)
        return NULL;
    return new (pBlock) CISkillObj();
}

// 0x9DF820
void CISkillObj::DestroyObject(CISkillObj* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CISkillObj();
        MemCacheFree(pObject);
    }
}

// 0x9DF870 (slot 0)
void* CISkillObj::GetClassMetadataAddress()
{
    return &g_CISkillObjRuntimeClass;
}

// 0x9DFA60 (slot 1)
int CISkillObj::GetClassMetadataValue()
{
    return (int)g_CISkillObjRuntimeClass.pParent;
}

// --- slots ---------------------------------------------------------------------------------------------

// 0x9DFDB0 (slot 5)
void CISkillObj::OnTimer(DWORD dwTimerId)
{
    if (dwTimerId != TIMER_DETECTION)
        return;
    const SSkillDataView::SLevelMask* pStealth = m_pSkillData->pStealthLevels;
    if (!pStealth || !(pStealth->dwMask & kStealthMaskCheck) || !g_pLocalPlayer)
        return;

    LVector<SAttachedEffectInfo>::Type vecEffects;
    g_pLocalPlayer->CollectAttachedEffectInfos(&vecEffects);
    for (LVector<SAttachedEffectInfo>::Type::iterator it = vecEffects.begin(); it != vecEffects.end(); ++it)
    {
        if (it->dwParam == m_dwGID)
            m_bDetected = 1;
    }
}

// 0x9DFE90 (slot 9)
void CISkillObj::Update()
{
    if (m_pEffect && !m_pEffect->vfptr->Update(m_pEffect, g_renderContextView.dwEffectTime))
    {
        // The effect has ended: the object goes with it.
        m_pEffect = NULL;
        if (FindMappedValueById(g_pEntityManager, m_dwEntityId))
            CEntityManager_DeferEntityRemoval(g_pEntityManager, this);
    }
    if (m_pAnimation)
        m_pAnimation->SetAnimationBlendTime(1, 0.0f);
}

// 0x9DF920 (slot 10)
void CISkillObj::Render()
{
    if (!m_bDetected && m_pSkillData->pStealthLevels)
    {
        const SSkillDataView::SLevelMask* pStealth = m_pSkillData->pStealthLevels;
        DWORD adwStealth[kStealthKinds];
        DWORD adwDetect[kStealthKinds];
        DWORD adwRanges[kStealthKinds];
        ApplyMaxToMaskedSlots(1, pStealth, adwStealth);
        if (!g_pLocalPlayer->GetDetectionLevels(adwDetect, adwRanges))
            return;
        // BUG(CL-1032): only the last stealth kind the skill sets decides.
        int nResult = STEALTH_NONE;
        for (int i = 0; i < kStealthKinds; ++i)
        {
            if (adwStealth[i])
                nResult = (adwDetect[i] >= adwStealth[i]) ? STEALTH_SEEN : STEALTH_HIDDEN;
        }
        if (nResult == STEALTH_HIDDEN)
            return;
    }

    if (m_pEffect)
        m_pEffect->vfptr->Render(m_pEffect);
    if (m_pAnimation)
    {
        SModelRendererView* pRenderer = g_renderContextView.pRenderer;
        pRenderer->vfptr->SubmitModel(pRenderer, m_pAnimation->m_pAnim, 0);
    }
}

// 0x9DF900 (slot 14)
void CISkillObj::OnRegionShift(const D3DXVECTOR3* pOffset)
{
    if (m_pEffect)
        m_pEffect->vfptr->Translate(m_pEffect, pOffset);
}

// 0x9DFB00 (slot 15)
void CISkillObj::OnTransformChanged(int nKind, int /*nParam*/)
{
    if (nKind != TRANSFORM_POSITION || !m_pEffect)
        return;
    Vector3 vPos;
    vPos.x = m_vWorldPos.x;
    vPos.y = m_vWorldPos.y + kEffectHeight;
    vPos.z = m_vWorldPos.z;
    m_pEffect->vfptr->SetPosition(m_pEffect, &vPos);
}

// 0x9DFF00 (slot 19)
void CISkillObj::Despawn(int bImmediate)
{
    OnTransformChanged(TRANSFORM_REMOVED, 0);
    UnregisterGid();
    if (!bImmediate && m_pEffect)
    {
        m_pEffect->vfptr->SetLoop(m_pEffect, 0);
        return;
    }
    if (FindMappedValueById(g_pEntityManager, m_dwEntityId))
        CEntityManager_DeferEntityRemoval(g_pEntityManager, this);
}

// 0x9DFB70 (slot 25)
void CISkillObj::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(&m_dwSkillId, 4);
    m_pSkillData = FindSkillDataOnDemand(&g_GlobalDataManager, m_dwSkillId);
    CIGIDObject::ReadSpawnPosition(pMsg);

    m_pSkillRow = FindInGlobalIdHashMapOrLog(&g_globalIdHashMap, (int)m_dwSkillId);
    if (m_pSkillRow->byVisualKind == SSkillRowView::VISUAL_EFFECT)
    {
        SEffectManagerView* pEffects = g_renderContextView.pEffectManager;
        pEffects->vfptr->CreateEffect(pEffects, m_pSkillRow->pVisualFile, &m_pEffect);
        m_pEffect->vfptr->SetLoop(m_pEffect, 1);
    }
    else if (m_pSkillRow->byVisualKind == SSkillRowView::VISUAL_MODEL)
    {
        m_pAnimation = new CCObjAnimation();
        m_pAnimation->LoadAnimationByName(m_pSkillRow->pVisualFile, 1);
        m_pAnimation->PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);   // slot 3
    }

    // Place the object at the spawn position, resolved on the navigation mesh when possible.
    m_wRegionId = m_wSpawnRegionId;
    m_vLocalPos = m_vSpawnPos;
    NavPlace place;
    place.dw00      = m_dwUnknown74;
    place.dw04      = m_dwUnknown78;
    place.wRegionID = m_wRegionId;
    place.w0A       = 0;     // not set by the original (stack residue)
    place.x         = m_vLocalPos.x;
    place.y         = m_vLocalPos.y;
    place.z         = m_vLocalPos.z;
    // The client's region manager (0x0111A02C) is the shared NavMesh_new one (slot 11).
    if (g_pRegionManager->ResolveCell(&place, NULL))
    {
        m_wRegionId   = place.wRegionID;
        m_vLocalPos.x = place.x;
        m_vLocalPos.y = place.y;
        m_vLocalPos.z = place.z;
    }
    UpdateWorldPosition(1);

    const SSkillDataView::SLevelMask* pStealth = m_pSkillData->pStealthLevels;
    if (pStealth && (pStealth->dwMask & kStealthMaskCheck))
        AddTimer(TIMER_DETECTION, kDetectionIntervalMs);
}

// 0x9DFB50 (slot 26)
void CISkillObj::ReadSpawnType(CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(&m_bySpawnType, 1);
}
