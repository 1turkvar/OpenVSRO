#include "CICMonster.h"
#include <new>                                  // placement new
#include <math.h>                               // sqrt
#include <stdlib.h>                             // rand
#include <stdio.h>                              // swprintf_s
#include <wchar.h>                              // wcslen
#include <d3d9.h>                               // IDirect3DDevice9 (the render device)
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes
#include "CCObjAnimation.h"                     // m_pAnimation
#include "IResourceMgr.h"                       // the resource manager (LoadEquipmentModel)
#include "CNGFontCharManager.h"                 // SNGFontVertex (the screen-space vertex)
#include "CBufRender.h"                         // g_pGfxDevice_1112428 (the render-state wrapper)
#include "Data/SObjectDefinition.h"
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "SCharLodData.h"
#include "SSkillDataView.h"
#include "SGInterfaceView.h"

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class records (each class's slot 0 returns its record) and CICMonster's class id.
extern BYTE  g_CICMonsterClassMeta;      // 0x00EF1A84  (slot 0, 0x9D3320)
extern DWORD g_CICMonsterClassId;        // 0x00EF1A90  (slot 1, 0x9D3330)
extern BYTE  g_CICRideClassMeta;         // 0x00EF1B98  CICRide (slot 0 0x9DAAF0): the ride a monster spawns on
extern BYTE  g_CIDecoAppearClassMeta;    // 0x0110A770  CIDecoAppear (fade-in)
extern BYTE  g_CIDecoDisappearClassMeta; // 0x0110A790  CIDecoDisappear (fade-out)

// The local character and the game interface singleton.
extern CICharactor*     g_pLocalPlayer;  // 0x00EEF5EC
extern SGInterfaceView* g_pCGInterface;  // 0x0110F80C

// The record a CICMonster takes the interface's substitute ref object for (CPSMission's ctor sets it to
// the record of a fixed id).
extern SObjectDefinition* g_pSubstituteMonsterRecord;   // 0x00EF1A7C

// The default animation name of a rider (an LString global).
extern LString g_strRiderAnimation;      // 0x00EC62F0

// The avatar character ids of the global data manager (0xEEDF08; inline accessors 0x8CB860 / 0x8CB880):
// the vectors at +0x294 (Chinese) and +0x2BC (European).
struct SAvatarListsView
{
    BYTE                   reserved_000[0x294];   // +0x000 .. +0x293
    LVector<DWORD>::Type   chineseAvatarIds;      // +0x294
    BYTE                   reserved_2A4[0x18];    // +0x2A4 .. +0x2BB
    LVector<DWORD>::Type   europeanAvatarIds;     // +0x2BC
};
C_ASSERT(sizeof(LVector<DWORD>::Type) == 0x10);
C_ASSERT(offsetof(SAvatarListsView, chineseAvatarIds)  == 0x294);
C_ASSERT(offsetof(SAvatarListsView, europeanAvatarIds) == 0x2BC);
extern SAvatarListsView g_avatarListsView;      // 0x00EEDF08 (same object as g_GlobalDataManager)

// The 12 common icon textures (operator new 0x30 at 0x0110AB38); entry 5 is the monster marker icon.
extern IDirect3DBaseTexture9** g_ppCommonIconTextures;  // 0x0110AB38

// The screen-space dynamic vertex buffer (0xEECD74, unported; the same object the font draws use).
// Typed-vtable view of the two slots called here.
struct SScreenVertexBufferView
{
    struct Vtbl
    {
        void* reserved_00_04[5];                                                // slots 0..4
        // slot 5 (+0x14): the D3D vertex buffer.
        IDirect3DVertexBuffer9* (__thiscall* GetVertexBuffer)(SScreenVertexBufferView* pVB);
        // slot 6 (+0x18): append nBytes of vertices; *pnBase = the first vertex index. 0 when full.
        int (__thiscall* AppendVertices)(SScreenVertexBufferView* pVB, const void* pVertices, unsigned nBytes,
                                         int* pnBase);
    };
    const Vtbl* vfptr;   // +0x00
};
extern SScreenVertexBufferView* g_pScreenVertexBuffer;  // 0x00EECD74

// The device texture / stage-state caches and frame statistics.
extern IDirect3DBaseTexture9* g_pCurTexStage0;          // 0x01112830
extern int                    g_bTexBindCacheEnabled;   // 0x01112E48
extern DWORD                  g_tssColorOp_1112854;     // 0x01112854  stage 0 D3DTSS_COLOROP
extern int                    g_nTrianglesDrawn;        // 0x01112E50
extern int                    g_nDrawCalls;             // 0x01112E54

// The resource manager root (CGlobalObj member getter 0xBC1020 through the thunk 0xBBDA50).
extern char g_resourceManagerRoot;                                                              // 0x01112FB0
extern void* (__thiscall* ResManager_GetMember28)(void* root);                                  // 0xBC1020

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
extern BYTE  (__thiscall* IsExactKindOf)(CObj* pObject, const void* pClassMeta);                // 0xB94B70
class CEntityManager;
extern CEntityManager* g_pEntityManager; // 0x0110F7D8
extern CIEntity* (__thiscall* CEntityManager_CreateEntity)(CEntityManager* pManager, const void* pRuntimeClass,
                                                           void* pCreateParam);                 // 0xBA36D0
extern void (__thiscall* CEntityManager_DeferEntityRemoval)(CEntityManager* pManager, CIEntity* pEntity); // 0xBA3770
extern CIEntity* (__thiscall* FindMappedValueById)(CEntityManager* pManager, DWORD dwEntityId);  // 0x517250
// CIDecoDisappear / CIDecoAppear: fade the entity dwTargetEntityId out / in over fSeconds.
extern void (__thiscall* SetFadeFromFull)(CIEntity* pDisappear, DWORD dwTargetEntityId, float fSeconds); // 0xA49970
extern void (__thiscall* SetFadeFromZero)(CIEntity* pAppear, DWORD dwTargetEntityId, float fSeconds);    // 0xA48A20
// CGlobalDataManager members (unported).
extern SCharacterRecord* (__thiscall* CGlobalDataManager_GetCharacterData)(CGlobalDataManager* pMgr, DWORD dwRefObjId); // 0x93F630
extern SSkillDataView* (__thiscall* CGlobalDataManager_GetSkillData)(CGlobalDataManager* pMgr, DWORD dwSkillId);       // 0x93F5D0
// The job-monster record types (free; receiver = the record): type 1/2/3/2 and 1/2/3/3.
extern BOOL (__thiscall* IsPackedTypeIdMatch)(const SObjectDefinition* pRecord);                // 0x779DD0
extern BOOL (__thiscall* IsItemTypeGroup1800B)(const SObjectDefinition* pRecord);               // 0x779E20
// The gear-by-level equip routine (free, cdecl; the character is the first argument).
extern BYTE EquipGearByLevelImpl(CICharactor* pChar, BYTE byLevel, int nArg2, int nArg3, int nArg4,
                                 int nArg5, int nArg6);                                         // 0x9E3C40
// The skill decoration factory (data-section function pointer) and the skill action starter on it.
extern CIEntity* (__cdecl* g_pfnCreateSkillDeco)();                                             // 0x110A820
extern void (__thiscall* StartSkillActionById)(CIEntity* pDeco, DWORD dwToken, CICharactor* pChar,
                                               DWORD dwEffectId, int nArg3, int nArg4, int nArg5); // 0xA54020
// The cached render-state getter / setter and the deferred-state flush of the device wrapper.
extern int (__thiscall* CachedRenderStateSet)(void* pWrapper, int nState, int nValue);           // 0x471360
extern int (__thiscall* CachedRenderStateGet)(void* pWrapper, int nState, DWORD* pValue);        // 0x478500
extern int (__thiscall* FlushRenderStates)(void* pWrapper);                                      // 0x4700A0
// CGFontTexture (unported; receiver = the embedded font texture): the 4 screen vertices of the label
// background at the screen position *pScreen.
extern void (__thiscall* CGFontTexture_BuildBackgroundVertices)(void* font, const D3DXVECTOR3* pScreen,
                                                                SNGFontVertex* pOut);           // 0x8B2D30

namespace
{
    const char   s_szMonsterFile[]   = "D:\\vss-od\\Silkroad\\Client\\client\\ICMonster.cpp";

    const float  kDespawnFadeSeconds = 1.5f;         // flt_D819EC
    const float  kSpawnFadeSeconds   = 2.0f;         // flt_D86ECC
    const float  kNearestRange       = 70.0f;
    const double kPercent            = 100.0;        // dbl_E1B7D8
    const int    kUnscaledPercent    = 100;
    const float  kChampionScale      = 1.5f;         // flt_D819EC
    const float  kGiantScale         = 3.0f;         // flt_D8ADC4
    const float  kEliteScale         = 1.7f;         // flt_DE2818
    const DWORD  kQuestMobEffectId   = 0x8000001F;
    const WORD   kStateAlive         = 0x0001;       // bit of CICharactor::m_wActiveStates
    const int    kMarkerIconTexture  = 5;            // entry of g_ppCommonIconTextures
    const float  kMarkerGap          = 20.0f;        // dbl_E1B830: icon left of the name background
    const float  kMarkerSize         = 16.0f;        // dbl_E1B8E0
    const int    kRenderStateFog     = 28;           // D3DRS_FOGENABLE
    const UINT   kQuadBytes          = 4 * sizeof(SNGFontVertex);

    // Avatar races (SObjectDefinition::byCountryCopy of the effective record).
    enum
    {
        RACE_CHINESE   = 0,
        RACE_EUROPEAN  = 1,
        RACE_CHINESE_3 = 3,
    };
    // The gear class EquipGearByLevelImpl takes, by the weapon kind of the monster's skill (none for a
    // thief-side monster).
    enum
    {
        GEAR_CLASS_NONE = -1,
        GEAR_CLASS_1    = 1,    // weapon kinds 2, 4, 10, 11, 14, 15
        GEAR_CLASS_2    = 2,    // weapon kinds 12, 13
        GEAR_CLASS_3    = 3,    // weapon kinds 3, 5 .. 9
    };

    // The record types of the trader-job monsters: bionic, TypeID 1/2/3 with TID4 2 (thief side) or
    // 3 (hunter side). Inlined in the original (same tests as 0x779DD0 / 0x779E20).
    bool IsThiefJobRecord(const SObjectDefinition* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 2
            && pRecord->GetTID3() == 3 && pRecord->GetTID4() == 2;
    }
    bool IsHunterJobRecord(const SObjectDefinition* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 2
            && pRecord->GetTID3() == 3 && pRecord->GetTID4() == 3;
    }

    void* RenderStateWrapper()
    {
        return &g_pGfxDevice_1112428;
    }

    IDirect3DDevice9* Device()
    {
        // g_pGfxDevice_1112428 holds the D3D9 device.
        return reinterpret_cast<IDirect3DDevice9*>(g_pGfxDevice_1112428);
    }

    // The fade of a despawning monster: none for a substituted one.
    float GetDespawnFadeSeconds(CICMonster* pMonster)
    {
        if (IsExactKindOf(pMonster, &g_CICMonsterClassMeta) && pMonster->m_dwSubstituted)
            return 0.0f;
        return kDespawnFadeSeconds;
    }
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9D3DB0
CICMonster::CICMonster()
{
    // Monsters start with the single custom flag 5.
    m_customFlags.clear();
    m_customFlags.insert(5);
    m_dwEventData = 0;
    m_byRarity    = 0;
    m_byMarker    = 0;
}

// 0x9D32F0; scalar deleting dtor 0x9D3450.
CICMonster::~CICMonster()
{
    // m_monsterLink unlinks itself (0x9D30F0), then ~CICNonuser (0x9D4330).
}

// 0x9D4070
CICMonster* CICMonster::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICMonster));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICMonster();
}

// 0x9D2F70
void CICMonster::DestroyObject(CICMonster* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICMonster();
        MemCacheFree(pObject);
    }
}

// 0x9D3320 (slot 0)
void* CICMonster::GetClassMetadataAddress()
{
    return &g_CICMonsterClassMeta;
}

// 0x9D3330 (slot 1)
int CICMonster::GetClassMetadataValue()
{
    return (int)g_CICMonsterClassId;
}

// --- the monster list ----------------------------------------------------------------------------------

CICMonster* CICMonster::FromLink(CClassLink<CICMonster>* pLink)
{
    return reinterpret_cast<CICMonster*>(reinterpret_cast<BYTE*>(pLink) - FIELD_OFFSET(CICMonster, m_monsterLink));
}

// 0x9D3340
DWORD CICMonster::FindNearestMonsterGID()
{
    float fNearest = kNearestRange;
    DWORD dwNearestGID = 0;
    D3DXVECTOR3 vLocal = g_pLocalPlayer->m_vWorldPos;

    typedef CClassLink<CICMonster> MonsterLink;
    for (MonsterLink* pLink = MonsterLink::IterFirst(); pLink; pLink = MonsterLink::IterNext())
    {
        CICMonster* pMonster = FromLink(pLink);
        if (!(pMonster->m_wActiveStates & kStateAlive))
            continue;
        D3DXVECTOR3 vDelta = pMonster->m_vWorldPos - vLocal;
        float fDistance = (float)sqrt(vDelta.y * vDelta.y + vDelta.x * vDelta.x + vDelta.z * vDelta.z);
        if (fNearest > fDistance)
        {
            dwNearestGID = pMonster->m_dwGID;
            fNearest = fDistance;
        }
    }
    return dwNearestGID;
}

// --- slots ---------------------------------------------------------------------------------------------

// 0x9D3E70 (slot 15)
void CICMonster::OnTransformChanged(int nKind, int nParam)
{
    if (nKind == TRANSFORM_STATUS)
    {
        // nParam is the screen position of the labels (CICharactor::DrawNameLabels). The icon quad is
        // 16 x 16, 20 pixels left of the name background, with the background's depth.
        SNGFontVertex quad[4];
        CGFontTexture_BuildBackgroundVertices(m_abNameFont, reinterpret_cast<const D3DXVECTOR3*>(nParam), quad);
        quad[0].u = 0.0f; quad[0].v = 0.0f;
        quad[1].u = 1.0f; quad[1].v = 0.0f;
        quad[2].u = 1.0f; quad[2].v = 1.0f;
        quad[3].u = 0.0f; quad[3].v = 1.0f;
        quad[0].x -= kMarkerGap;
        quad[3].x = quad[0].x;
        quad[1].x = quad[0].x + kMarkerSize;
        quad[2].x = quad[0].x + kMarkerSize;
        quad[1].y = quad[0].y;
        quad[2].y = quad[0].y + kMarkerSize;
        quad[3].y = quad[0].y + kMarkerSize;

        DWORD dwFog = 0;
        CachedRenderStateGet(RenderStateWrapper(), kRenderStateFog, &dwFog);
        if (dwFog)
            CachedRenderStateSet(RenderStateWrapper(), kRenderStateFog, 0);

        if (m_byMarker == MARKER_ICON)
        {
            // The texture is bound through the bind cache only (nothing is bound with the cache off).
            IDirect3DBaseTexture9* pIcon = g_ppCommonIconTextures[kMarkerIconTexture];
            if (g_pCurTexStage0 != pIcon && g_bTexBindCacheEnabled)
            {
                g_pCurTexStage0 = pIcon;
                Device()->SetTexture(0, pIcon);
            }
            int nBaseVertex;
            if (g_pScreenVertexBuffer->vfptr->AppendVertices(g_pScreenVertexBuffer, quad, kQuadBytes, &nBaseVertex))
            {
                IDirect3DVertexBuffer9* pVB = g_pScreenVertexBuffer->vfptr->GetVertexBuffer(g_pScreenVertexBuffer);
                Device()->SetStreamSource(0, pVB, 0, sizeof(SNGFontVertex));
                FlushRenderStates(RenderStateWrapper());
                g_nTrianglesDrawn += 2;
                ++g_nDrawCalls;
                Device()->DrawPrimitive(D3DPT_TRIANGLEFAN, nBaseVertex, 2);
            }
            // The original then moves the quad another 20 pixels left; nothing reads it (only one
            // marker kind exists).
        }

        if (dwFog)
            CachedRenderStateSet(RenderStateWrapper(), kRenderStateFog, 1);
        if (g_tssColorOp_1112854 != D3DTOP_MODULATE)
        {
            g_tssColorOp_1112854 = D3DTOP_MODULATE;
            Device()->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        }
    }
    CICharactor::OnTransformChanged(nKind, nParam);
}

// 0x9D3C90 (slot 19)
void CICMonster::Despawn(int bImmediate)
{
    OnTransformChanged(TRANSFORM_REMOVED, 0);
    UnregisterGid();

    if (!bImmediate && m_pAnimation && m_pAnimation->m_pAnim)
    {
        // Leave fading copies of the model and of the ride behind.
        CIEntity* pDisappear = CEntityManager_CreateEntity(g_pEntityManager, &g_CIDecoDisappearClassMeta, NULL);
        // BUG(CL-1021): pDisappear is NULL while the entity manager is locked.
        SetFadeFromFull(pDisappear, m_dwEntityId, GetDespawnFadeSeconds(this));
        if (m_pLodData->pRideModelFile)
        {
            // BUG(CL-1021): the ride is not null-checked.
            CICharactor* pRide = GetRideObject();
            CIEntity* pRideDisappear = CEntityManager_CreateEntity(g_pEntityManager, &g_CIDecoDisappearClassMeta, NULL);
            SetFadeFromFull(pRideDisappear, pRide->m_dwEntityId, GetDespawnFadeSeconds(this));
        }
        return;
    }

    if (FindMappedValueById(g_pEntityManager, m_dwEntityId))
        CEntityManager_DeferEntityRemoval(g_pEntityManager, this);
}

// 0x9D2F90 (slot 22)
void CICMonster::LoadReferenceData(DWORD dwParam)
{
    CICharactor::LoadReferenceData(dwParam);
}

// 0x9D3850 (slot 25)
void CICMonster::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    // The original passes the spawn message to slot 22 (every override ignores the argument).
    LoadReferenceData(reinterpret_cast<DWORD>(pMsg));

    // The substitute record stands for the ref object the interface names.
    if (g_pSubstituteMonsterRecord && m_pCharRecord == g_pSubstituteMonsterRecord)
    {
        m_dwRefObjId    = g_pCGInterface->dwSubstituteRefObjId;
        m_dwSubstituted = 1;
        m_pCharRecord   = CGlobalDataManager_GetCharacterData(&g_GlobalDataManager, m_dwRefObjId);
    }

    ReadSpawnPosition(pMsg);                    // slot 23
    ReadCustomData(pMsg);                       // slot 34

    BYTE byRarity = 0;
    pMsg->ReadBytes(&byRarity, 1);
    float fScale = 1.0f;
    m_byRarity = byRarity & 0x0F;
    m_byMarker = byRarity >> 4;

    if (IsThiefJobRecord(m_pRefObj) || IsHunterJobRecord(m_pRefObj))
    {
        // A trader-job monster wears an avatar disguise picked by the next byte.
        BYTE byAvatarIndex;
        pMsg->ReadBytes(&byAvatarIndex, 1);
        BuildJobDisguise(byAvatarIndex);
    }
    else
    {
        DWORD dwVariant = 0;
        switch (m_pCharRecord->byExt260)
        {
        case 1:  dwVariant = 1; break;
        case 3:  dwVariant = 3; break;
        case 4:  dwVariant = 4; break;
        default: break;                         // 0, 2 and the rest: variant 0
        }
        switch (m_byRarity)
        {
        case RARITY_CHAMPION:
            if (dwVariant <= 1)
                dwVariant = 2;
            fScale = kChampionScale;
            break;
        case RARITY_GIANT:
            fScale = kGiantScale;
            break;
        case RARITY_ELITE:
            fScale = kEliteScale;
            break;
        default:
            break;
        }
        m_pAnimation->m_dwResKey = dwVariant;

        // The record's model, or the origin record's when the first is empty.
        LString* pModelFile = &m_pRefObj->strModelFile;
        if (pModelFile->empty() && m_pOrgRefObj)
            pModelFile = &m_pOrgRefObj->strModelFile;
        LoadModelWithFallback(pModelFile, 1);
    }

    int nScalePercent = (int)m_pCharRecord->dwScale;
    if (nScalePercent != kUnscaledPercent)
        fScale = (float)(nScalePercent / kPercent * fScale);
    SetScale(fScale);
    UpdateModelHeight();                        // slot 28
    if (m_pCharRecord->byQuestMob)
        SetAttachedEffect((int)kQuestMobEffectId);
    ApplySpawnPosition();                       // slot 27

    if (!m_pLodData->pRideModelFile)
        return;

    // The model record names a ride: spawn it under the monster, with the monster's place, movement and
    // speeds, and fade it in.
    // BUG(CL-1021): the ride is NULL while the entity manager is locked.
    CICharactor* pRide = static_cast<CICharactor*>(
        CEntityManager_CreateEntity(g_pEntityManager, &g_CICRideClassMeta, NULL));
    SetRideGid(pRide);
    pRide->m_byRideMode = m_pLodData->byRideMode;
    pRide->LoadModelWithFallback(m_pLodData->pRideModelFile, 1);
    pRide->SetRiderGid(this);
    pRide->SetAnimation(&g_strRiderAnimation, 0, 0, 0, 0, 1.0f, 1.0f);   // slot 45

    pRide->m_movement.serverPos = m_movement.serverPos;
    // The place block CIObject +0x74 .. +0x8F (cell, mesh object, region, position, heading).
    pRide->m_dwUnknown74 = m_dwUnknown74;
    pRide->m_dwUnknown78 = m_dwUnknown78;
    pRide->m_wRegionId   = m_wRegionId;
    pRide->m_wPad7E      = m_wPad7E;
    pRide->m_vLocalPos   = m_vLocalPos;
    pRide->m_fYaw        = m_fYaw;
    pRide->m_movement.bRun = m_movement.bRun;
    pRide->m_movement.SetSpeed(0, walkSpeed, 1.0f, 1.0f);
    pRide->m_movement.SetSpeed(1, runSpeed, 1.0f, 1.0f);
    *static_cast<SICharInfo*>(pRide) = *static_cast<SICharInfo*>(this);
    pRide->ApplyMovementState();

    // The ride takes the scale presets of the monster's record.
    pRide->m_dwSpawnScalePercents = m_pCharRecord->adwStat1DC[10];
    float fPercent0 = (float)(BYTE)pRide->m_dwSpawnScalePercents / 100.0f;
    float fPercent1 = (float)(BYTE)(pRide->m_dwSpawnScalePercents >> 8) / 100.0f;
    float fPercent2 = (float)(BYTE)(pRide->m_dwSpawnScalePercents >> 16) / 100.0f;
    float fPercent3 = (float)(BYTE)(pRide->m_dwSpawnScalePercents >> 24) / 100.0f;
    pRide->SetScaleFactors(fPercent3, fPercent2, fPercent1, fPercent0);
    pRide->SetScaleTarget(0);

    // BUG(CL-1021): no null check of the created entity.
    CIEntity* pAppear = CEntityManager_CreateEntity(g_pEntityManager, &g_CIDecoAppearClassMeta, NULL);
    SetFadeFromZero(pAppear, pRide->m_dwEntityId, kSpawnFadeSeconds);
}

// 0x9D3010 (slot 41)
bool CICMonster::IsFriendly()
{
    return false;
}

// 0x9D3020 (slot 42)
bool CICMonster::CanAttack(int /*nUnused*/)
{
    return false;
}

// 0x534B50 (slot 51)
int CICMonster::HandleEvent()
{
    return (int)m_dwEventData;
}

// 0x9D3160 (slot 55)
bool CICMonster::IsSelectableForLocalJob()
{
    if (g_pLocalPlayer->GetObjectKind() == 1 && IsHunterJobRecord(m_pCharRecord))
        return false;
    if (g_pLocalPlayer->GetObjectKind() == 2 && IsPackedTypeIdMatch(m_pCharRecord))
        return false;
    if (g_pLocalPlayer->GetObjectKind() == 3 && IsItemTypeGroup1800B(m_pCharRecord))
        return false;
    return true;
}

// --- the job disguise ------------------------------------------------------------------------------------

// 0x9D3470
void CICMonster::BuildJobDisguise(BYTE byAvatarIndex)
{
    // The avatar race follows the effective record's country.
    BYTE byRace = GetEffectiveReferenceData()->byCountryCopy;   // slot 36
    DWORD dwAvatarId = 0;
    wchar_t szRace[4] = L"";                    // the original leaves it unset (see the assert below)
    if (byRace == RACE_CHINESE || byRace == RACE_CHINESE_3)
    {
        // BUG(CL-1022): an empty avatar list divides by zero.
        const LVector<DWORD>::Type& ids = g_avatarListsView.chineseAvatarIds;
        dwAvatarId = ids[byAvatarIndex % ids.size()];
        swprintf_s(szRace, 3, L"CH");
    }
    else if (byRace == RACE_EUROPEAN)
    {
        const LVector<DWORD>::Type& ids = g_avatarListsView.europeanAvatarIds;
        dwAvatarId = ids[byAvatarIndex % ids.size()];
        swprintf_s(szRace, 3, L"EU");
    }
    else
    {
        // BUG(CL-1022): after the assert the disguise goes on with avatar id 0 and szRace unset.
        if (!BSAssertDialog(484, s_szMonsterFile, "NULL"))
            __debugbreak();
    }

    // The avatar's model (avatar ids are character records).
    SCharacterRecord* pAvatar = static_cast<SCharacterRecord*>(g_GlobalDataManager.FindObjectRecordById(dwAvatarId));
    LoadModelWithFallback(&pAvatar->strModelFile, 0);

    // The gear: by the weapon kind of the monster's first skill (2 without one) and the monster level.
    DWORD dwGender = pAvatar->dwExt1C4;
    DWORD dwWeaponType = 2;
    SSkillDataView* pSkill = NULL;
    if (m_pCharRecord->adwItemList[0])
    {
        pSkill = CGlobalDataManager_GetSkillData(&g_GlobalDataManager, m_pCharRecord->adwItemList[0]);
        if (pSkill)
            dwWeaponType = pSkill->dwWeaponType;
    }
    int nLevel = (int)m_pCharRecord->dwExt1C0;
    bool bThief = IsThiefJobRecord(m_pRefObj);
    int nGearClass = GEAR_CLASS_NONE;
    if (!bThief)
    {
        switch (dwWeaponType)
        {
        case 2: case 4: case 10: case 11: case 14: case 15:
            nGearClass = GEAR_CLASS_1;
            break;
        case 3: case 5: case 6: case 7: case 8: case 9:
            nGearClass = GEAR_CLASS_3;
            break;
        case 12: case 13:
            nGearClass = GEAR_CLASS_2;
            break;
        default:
            break;
        }
    }
    EquipGearByLevelImpl(this, byRace, (int)dwGender, nLevel, nGearClass, (int)dwWeaponType, 0);

    // The trade outfit: grade by level for European avatars (random 2 or 3 otherwise).
    wchar_t chGender = dwGender ? L'M' : L'F';
    int nGrade;
    if (byRace == RACE_CHINESE || byRace == RACE_CHINESE_3)
        nGrade = rand() % 2 + 2;
    else if (nLevel < 40)
        nGrade = 1;
    else if (nLevel < 60)
        nGrade = 3;
    else
        nGrade = (nLevel >= 80) ? 7 : 5;

    wchar_t szItemCode[128];
    if (IsThiefJobRecord(m_pRefObj))
        swprintf_s(szItemCode, 128, L"ITEM_%s_%C_TRADE_THIEF_%02d", szRace, chGender, nGrade);
    else
        swprintf_s(szItemCode, 128, L"ITEM_%s_%C_TRADE_HUNTER_%02d", szRace, chGender, nGrade);
    LWString strItemCode(szItemCode, wcslen(szItemCode));
    // 0x9461A0 returns the item's shared SObjectDefinition record (SRefObjectView is its first 8 bytes).
    // BUG(CL-1022): the item record is not null-checked.
    SObjectDefinition* pItem = reinterpret_cast<SObjectDefinition*>(g_GlobalDataManager.sub_9461A0(strItemCode));
    LoadEquipmentModel(&pItem->strModelFile);

    if (pSkill && pSkill->dwIdleEffectId)
    {
        CIEntity* pDeco = g_pfnCreateSkillDeco();
        StartSkillActionById(pDeco, 0, this, pSkill->dwIdleEffectId, 1, 0, 0);
        AddAttachedEntity(pDeco);
    }
    RefreshModel();                             // slot 16
}

// 0x9D2FA0
void CICMonster::LoadEquipmentModel(LString* pModelFile)
{
    void* pLoadObj = NULL;
    IResourceMgr* pResourceMgr = static_cast<IResourceMgr*>(ResManager_GetMember28(&g_resourceManagerRoot));
    pResourceMgr->AcquireResourceObject(pModelFile, 0, &pLoadObj);   // slot 4
    if (!pLoadObj && !BSAssertDialog(262, s_szMonsterFile, "pLoadObj"))
        __debugbreak();
    GetCompoundObj()->DispatchResourceOperation(pLoadObj, 0, 0);     // ICompoundObj slot 15
}
