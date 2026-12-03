#include "CIObject.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "ICompoundObj.h"
#include "StringConvert.h"                      // WideToLString
#include "SWorldView.h"
#include "SRenderContextView.h"
#include "SCharactorLodView.h"
#include "SClientSettingsView.h"
#include "SGInterfaceView.h"
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// Metadata globals returned by the accessors (same unresolved record pattern as CIEntity's).
extern BYTE  g_iObjectClassMeta;     // 0x00EEF6B0  class metadata record (slot 0 returns its address)
extern DWORD g_iObjectMetaValue;     // 0x00EEF6BC  metadata scalar (slot 1 returns its value)
// Runtime-class records passed to IsKindOf / IsExactKindOf (each class's slot 0 returns its record).
extern BYTE  g_CICharactorClassMeta; // 0x00EF1A5C  CICharactor (CICharactor slot 0, 0x9D2AB0)
extern BYTE  g_CICMonsterClassMeta;  // 0x00EF1A84  CICMonster  (CICMonster slot 0, 0x9D3320)
extern BYTE  g_CICPlayerClassMeta;   // 0x00EF1B44  CICPlayer   (CICPlayer slot 0, 0x9DA6B0)
// This frame's elapsed time in ms (read as a signed int by fimul). CCObjAnimation names the same
// global g_dwAnimOwnerCtx; one declaration for one symbol.
extern DWORD g_dwAnimOwnerCtx;       // 0x0110F7F8
// The world's origin region: UpdateWorldPosition places every region relative to it.
extern WORD  g_wOriginRegionId;      // 0x00EEF68C
// The game world SWorld (g_World; accessor 0x9EDD60 inlined), the engine render context, the client
// settings (accessor 0x4F9CA0 inlined) and the CGInterface singleton pointer.
extern SWorldView          g_worldView;         // 0x01101950
extern SRenderContextView  g_renderContextView; // 0x01112FB0
extern SClientSettingsView g_clientSettings;    // 0x00EED578
extern SGInterfaceView*    g_pCGInterface;      // 0x0110F80C

// --- foreign functions (thiscall members modelled as typed pointers; VC8 forbids __thiscall on a free
// function, so the first parameter is the ECX receiver) -----------------------------------------------
// 0xB94B90 / 0xB94B70: runtime-class tests of a CObj (free in the index): the object's slot-0 record
// derives from / equals pClassMeta. NULL object -> 0.
extern BYTE  (__thiscall* IsKindOf)(CObj* pObject, const void* pClassMeta);                     // 0xB94B90
extern BYTE  (__thiscall* IsExactKindOf)(CObj* pObject, const void* pClassMeta);                // 0xB94B70
// 0x9C7740: CICharactor::GetScaledHeight = pLodData->fHeight * m_fScale (no null check of pLodData).
extern float (__thiscall* CICharactor_GetScaledHeight)(SCharactorLodView* pChar);              // 0x9C7740
// 0xA5BB90: CCObjCharacter::GetEquipmentVariant (unported; CCObjAnimation-derived receiver).
extern int   (__thiscall* CCObjCharacter_GetEquipmentVariant)(CCObjAnimation* pCharModel, int nSlot); // 0xA5BB90

namespace
{
    const double kTwoPi             = 6.2831854820251465;   // dbl_D81930: (float)(2*PI) as a double
    const float  kEmptyBoundsExtent = 1.0e38f;               // flt_E1B85C / flt_E1B858 (+/-)
    const int    kWorldOptionModelLod = 23;                  // SWorld option: per-object model LOD
    const double kLodDistanceUnit   = 800.0;                 // dbl_D83080: GetLodDistance / 800 = LOD
    const double kLodLevelsClamped  = 4.0;                   // dbl_E1B860: ICompoundObj's trunc(lod*4)
    const double kLodLevelsRaw      = 5.0;                   // dbl_D81950 (no character LOD data)
    const BYTE   kRarityUnique      = 3;                     // CICMonster rarities drawn at full detail
    const BYTE   kRarityUniqueEvent = 8;
    const BYTE   kLodDataFullDetail = 0x04;                  // SCharLodData::byFlags bit

    // The renderer behind the render context (0xBBDA90 -> 0xBC1030, re-read at every call as the
    // original does).
    SModelRendererView* GetModelRenderer()
    {
        return g_renderContextView.pRenderer;
    }

    // The [0,1] clamp ICompoundObj::SetNormalizedLod applies; Render repeats it only to print levels.
    float ClampLod(float fLod)
    {
        if (fLod < 0.0f)
            return 0.0f;
        if (fLod >= 1.0f)
            return 1.0f;
        return fLod;
    }
}

// 0x9C4860
CIObject::CIObject()
{
    // CIEntity base ctor (0xB93AF0), the CAnimationCallback vptr (0xDD76D4), then both CIObject vptrs
    // (0xDE1F14 / 0xDE1F04), then the CClassLink<CIObject> member ctor (0x9C4690). +0x58/+0x5C,
    // m_fYaw and m_vWorldPos are left untouched (exact).
    m_vLocalPos      = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_dwUnknown74    = 0;
    m_dwUnknown78    = 0;
    m_wRegionId      = 0;

    m_bounds.min.x   = kEmptyBoundsExtent;
    m_bounds.min.y   = kEmptyBoundsExtent;
    m_bounds.min.z   = kEmptyBoundsExtent;
    m_bounds.max.x   = -kEmptyBoundsExtent;
    m_bounds.max.y   = -kEmptyBoundsExtent;
    m_bounds.max.z   = -kEmptyBoundsExtent;

    m_fScale             = 1.0f;
    m_fAnimSpeed         = 1.0f;
    m_pAnimation         = NULL;
    m_bAnimationStopped  = 0;
    m_fAnimUpdateParam   = 0.0f;
    m_dwRenderFlags      = 0;
    m_fLodDistance       = 0.0f;
    m_dwLastRenderFrame  = 0;
    m_dwObjectFlags      = 0;
    m_bSkipCullOnce      = 0;
    m_fUnknownC8         = 1.0f;
    m_bVisible           = 1;
}

// 0x9C4980
CIObject::~CIObject()
{
    // The model is deleted through its virtual deleting destructor (CCObjAnimation slot 0, flags 1).
    if (m_pAnimation)
    {
        delete m_pAnimation;
        m_pAnimation = NULL;
    }
    // m_link's destructor (vptr 0xDE1EFC + Unlink 0x9C43C0) and ~CIEntity (0xB94080) follow.
}

// 0x9C4A10
CIObject* CIObject::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIObject));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIObject();
}

// 0x9C4040
void CIObject::DestroyObject(CIObject* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block.
    if (pObject)
    {
        pObject->~CIObject();
        MemCacheFree(pObject);
    }
}

// 0x9C4960 (slot 0)
void* CIObject::GetClassMetadataAddress()
{
    return &g_iObjectClassMeta;
}

// 0x9C4970 (slot 1)
int CIObject::GetClassMetadataValue()
{
    return (int)g_iObjectMetaValue;
}

// The model object behind m_pAnimation. CCObjAnimation (ported earlier) types its m_pAnim as the
// stand-in interface IAnimationInstance, whose declaration order does not follow the real vtable; the
// object really is the engine's ICompoundObj (slots 2/4/7/9/10/11/12 called here match ICompoundObj
// exactly), so CIObject calls it through the real ICompoundObj interface. Follow-up: retype
// CCObjAnimation::m_pAnim as ICompoundObj* and drop this cast.
ICompoundObj* CIObject::GetCompoundObj() const
{
    return reinterpret_cast<ICompoundObj*>(m_pAnimation->m_pAnim);
}

// 0x9C4130
void CIObject::SetInactive(int bInactive)
{
    if (bInactive)
        m_dwObjectFlags |= OBJECT_INACTIVE;
    else
        m_dwObjectFlags &= ~OBJECT_INACTIVE;
}

// 0x9C4180 (slot 9, UpdateModelAnimation)
void CIObject::Update()
{
    if (IsInactive() || !m_pAnimation)
        return;

    int bActive = (m_bVisible && !m_bAnimationStopped) ? 1 : 0;
    // fimul of the signed frame time, truncating fistp to 64 bits; the low dword is passed.
    int nElapsedMs = (int)(__int64)(m_fAnimSpeed * (double)(int)g_dwAnimOwnerCtx);
    m_pAnimation->SetAnimationBlendTimeEx(bActive, nElapsedMs, m_fAnimUpdateParam);
}

// 0x9C4200
void CIObject::SetRegionPosition(WORD wRegionId, const D3DXVECTOR3* pLocalPos)
{
    m_wRegionId = wRegionId;
    m_vLocalPos = *pLocalPos;
}

// 0x9C4230 (slot 14)
void CIObject::SetModelOption(int nMode)
{
    if (IsInactive())
        return;
    if (m_pAnimation && m_pAnimation->m_pAnim)
        GetCompoundObj()->SetModifierMode(nMode);   // ICompoundObj slot 11
}

// 0x4DF110 (slot 15)
void CIObject::OnTransformChanged(int /*nKind*/, int /*nParam*/)
{
}

// 0x4DF120 (slot 16)
void CIObject::RefreshModel()
{
    m_pAnimation->RefreshAnimation();               // CCObjAnimation slot 8
}

// 0x4DF130 (slot 17)
float CIObject::GetLodDistance()
{
    return m_fLodDistance;
}

// 0x9C4260
void CIObject::SetAngle(float fYaw)
{
    // Each step is rounded to float (the original spills to its float argument slot).
    float fNormalized = fYaw;
    while (fNormalized >= kTwoPi)
        fNormalized = (float)(fNormalized - kTwoPi);
    while (fNormalized < 0.0f)
        fNormalized = (float)(fNormalized + kTwoPi);

    m_fYaw = fNormalized;
    // BUG(CL-1010): m_pAnim is not null-checked (only m_pAnimation is).
    if (m_pAnimation)
        GetCompoundObj()->SetYaw(m_fYaw);           // ICompoundObj slot 12
    OnTransformChanged(TRANSFORM_ANGLE, 0);
}

// 0x9C4510
void CIObject::SetScale(float fScale)
{
    m_fScale = fScale;
    if (!m_pAnimation || !m_pAnimation->m_pAnim)
        return;

    // ICompoundObj slot 4 returns the model's local AABB.
    m_bounds = *static_cast<const SCompoundBounds*>(GetCompoundObj()->GetBounds());
    m_bounds.min.x *= m_fScale;
    m_bounds.min.y *= m_fScale;
    m_bounds.min.z *= m_fScale;
    m_bounds.max.x *= m_fScale;
    m_bounds.max.y *= m_fScale;
    m_bounds.max.z *= m_fScale;
    GetCompoundObj()->SetAnimationSpeed(m_fScale);  // ICompoundObj slot 9
}

// 0x9C4610
void CIObject::UpdateWorldPosition(int bMoveModel)
{
    if (IsInactive())
        return;

    g_worldView.vfptr->GetRegionOffset(&g_worldView, m_wRegionId, g_wOriginRegionId, &m_vWorldPos);
    m_vWorldPos.x = m_vLocalPos.x + m_vWorldPos.x;
    m_vWorldPos.y = m_vLocalPos.y + m_vWorldPos.y;
    m_vWorldPos.z = m_vLocalPos.z + m_vWorldPos.z;

    // m_pAnim is not null-checked here either (same pattern as CL-1010).
    if (bMoveModel && m_pAnimation)
        GetCompoundObj()->SetPosition(&m_vWorldPos);    // ICompoundObj slot 10
    OnTransformChanged(TRANSFORM_POSITION, 0);
}

// 0x9C4EC0
void CIObject::LoadModelWithFallback(LString* pPath, int nFlags)
{
    m_pAnimation->LoadAnimationByName(pPath, nFlags);
    if (!m_pAnimation->m_pAnim)
    {
        // Function-local static (guard bit 0 of 0xEEF688, storage 0xEEF66C, atexit dtor 0xD7CF30).
        static LString s_strFallbackModel("res\\mob\\china\\mangnyang.bsr");
        m_pAnimation->LoadAnimationByName(&s_strFallbackModel, nFlags);
    }

    m_bounds = *static_cast<const SCompoundBounds*>(GetCompoundObj()->GetBounds());   // slot 4
    GetCompoundObj()->SetAttachedCallback(static_cast<CAnimationCallback*>(this));    // slot 7
    m_fYaw = 0.0f;
}

// 0x9DAF60
int CIObject::GetEquipmentVariant(int nSlot)
{
    return CCObjCharacter_GetEquipmentVariant(m_pAnimation, nSlot);
}

// 0x9C4AA0 (slot 10)
void CIObject::Render()
{
    if ((m_dwRenderFlags & RENDER_HIDDEN) || IsInactive() || !m_pAnimation)
        return;

    if (m_bSkipCullOnce || (m_dwRenderFlags & RENDER_NO_CULL))
    {
        m_bSkipCullOnce = 0;
    }
    else
    {
        // World-space box: the local AABB moved to the world position (CopyVec6 0x9C4430 inlined).
        SCompoundBounds box = m_bounds;
        box.max.x = m_vWorldPos.x + box.max.x;
        box.max.y = m_vWorldPos.y + box.max.y;
        box.max.z = m_vWorldPos.z + box.max.z;
        box.min.x = m_vWorldPos.x + box.min.x;
        box.min.y = m_vWorldPos.y + box.min.y;
        box.min.z = m_vWorldPos.z + box.min.z;

        SWorldRegionView* pRegion = g_worldView.vfptr->FindRegion(&g_worldView, &m_wRegionId);
        if (!pRegion->vfptr->IsBoxVisible(pRegion, &box))
        {
            // Culled: only an object not drawn yet this frame becomes invisible.
            if (m_dwLastRenderFrame != m_dwFrameStamp)
                m_bVisible = 0;
            return;
        }
    }

    m_dwLastRenderFrame = m_dwFrameStamp;
    m_bVisible = 1;
    ICompoundObj* pModel = GetCompoundObj();

    // Model LOD: GetLodDistance / 800. Characters scale it by their height; uniques (CICMonster
    // rarity 3/8) and players always draw at full detail (0).
    float fLod = 0.0f;
    if (g_worldView.vfptr->IsOptionEnabled(&g_worldView, kWorldOptionModelLod))
    {
        fLod = (float)(GetLodDistance() / kLodDistanceUnit);
        if (IsKindOf(this, &g_CICharactorClassMeta))
        {
            // The original downcasts this to the character classes here (see SCharactorLodView.h).
            SCharactorLodView* pChar = reinterpret_cast<SCharactorLodView*>(this);

            bool bUnique = false;
            if (IsExactKindOf(this, &g_CICMonsterClassMeta)
                && (pChar->byMonsterRarity == kRarityUnique || pChar->byMonsterRarity == kRarityUniqueEvent))
                bUnique = true;

            if (IsExactKindOf(this, &g_CICPlayerClassMeta) || bUnique)
            {
                fLod = 0.0f;
            }
            else
            {
                int nLevelBefore;
                int nLevelAfter;
                if (pChar->pLodData)
                {
                    float fScaledHeight = CICharactor_GetScaledHeight(pChar);
                    double dHeightTerm  = g_clientSettings.fLodHeightFactor * fScaledHeight;
                    float  fHeightScale = (float)(g_clientSettings.fLodHeightBias + dHeightTerm);

                    nLevelBefore = (int)(ClampLod(fLod) * kLodLevelsClamped);
                    fLod = fLod * fHeightScale;
                    nLevelAfter  = (int)(ClampLod(fLod) * kLodLevelsClamped);
                    if (pChar->pLodData->byFlags & kLodDataFullDetail)
                        fLod = 0.0f;
                }
                else
                {
                    nLevelBefore = (int)(fLod * kLodLevelsRaw);
                    nLevelAfter  = nLevelBefore;
                }

                // Debug log for the selected object.
                if (g_clientSettings.bLodDebug && g_clientSettings.bLodDebugTarget
                    && g_pCGInterface->dwSelectedObjectId == pChar->dwGID)
                {
                    LString strName = WideToLString(pChar->strName);
                    char szLine[512];
                    // BUG(CL-1011): GetScaledHeight dereferences pLodData, which may be NULL here.
                    StringCchPrintfA(szLine, 512, "[%s] LOD Level Change [scale : %f ] (%d) => (%d)",
                                     strName.c_str(), (double)CICharactor_GetScaledHeight(pChar),
                                     nLevelBefore, nLevelAfter);
                    g_clientSettings.strDebugText = szLine;
                }
            }
        }
    }

    pModel->SetNormalizedLod(fLod, 0);                                   // ICompoundObj slot 2
    GetModelRenderer()->vfptr->SubmitModel(GetModelRenderer(), GetCompoundObj(), 0);
    GetModelRenderer()->vfptr->RenderPass3(GetModelRenderer());
    GetModelRenderer()->vfptr->RenderPass5(GetModelRenderer());
    GetModelRenderer()->vfptr->RenderPass6(GetModelRenderer());
}

// 0x9C4A80 (slot 2): scalar deleting destructor. Compiler-emitted from the virtual ~CIObject; it calls
// ~CIObject, frees this via MemCacheFree (0xB96130) when flags bit 0 is set, returns this.
