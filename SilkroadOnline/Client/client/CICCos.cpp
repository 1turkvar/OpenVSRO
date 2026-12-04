#include "CICCos.h"
#include <new>                                  // placement new
#include <d3d9.h>                               // D3DTSS_* / D3DTOP_* / D3DTA_* / D3DRS_FOGENABLE
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // MultiToWide, MultiToLWString
#include "STimerEntry.h"                        // CObjChild::s_pCurrentTimer->dwLastFireTime
#include "CCObjAnimation.h"                     // m_pAnimation
#include "CCOSDataMgr.h"                        // the local character's COS records
#include "CICPlayer.h"                          // g_pLocalPlayer, CICUser::GetGuild
#include "CBufRender.h"                         // g_pGfxDevice_1112428 (the render-state wrapper)
#include "Data/CCharacterData.h"                // SCharacterRecord (m_pCharRecord, the owner's record)
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "SGuildView.h"
#include "SCharDependentDataView.h"
#include "SSkillDataView.h"
#include "SFontTextureView.h"
#include "SGameOptionsView.h"
#include "SSoundManagerView.h"

// The runtime-class record and class id of CICCos (data of the class registration).
extern BYTE  g_CICCosClassMeta;          // 0x00EEF6F0  (slot 0, 0x9C5E60)
extern DWORD g_CICCosClassId;            // 0x00EEF6FC  (slot 1, 0x9C5E70)
extern BYTE  g_CICUserClassMeta;         // 0x00EF1BC0  CICUser
extern BYTE  g_CICPlayerClassMeta;       // 0x00EF1B44  CICPlayer
extern BYTE  g_CICharactorClassMeta;     // 0x00EF1A5C  CICharactor
extern BYTE  g_CIDecoDisappearClassMeta; // 0x0110A790  CIDecoDisappear

extern BYTE  g_bHideSiegeAllies;         // 0x00EEF5F6  no COS of owners of relation 201 / 203 are drawn
extern BYTE  g_bHideSiegeEnemies;        // 0x00EEF5F7  no COS of owners of relation 202 / 204 are drawn
extern DWORD g_dwCurrentTime;            // 0x0110F800
extern SGameOptionsView g_gameOptions;   // 0x00EED3C3 (inlined accessor 0x4F9D00)
extern LString g_strDefaultAnimName;     // 0x00EC6280
extern char  g_nameTextTable;            // 0x00EEDE90

class CEntityManager;
extern CEntityManager* g_pEntityManager; // 0x0110F7D8

// The class tests (free; receiver = the object).
extern BYTE  (__thiscall* IsKindOf)(CObj* pObject, const void* pClassMeta);                     // 0xB94B90
// The COS record type predicates (free; receiver = the record).
extern BYTE  (__thiscall* IsTypeId_1_2_3_3)(const SObjectDefinition* pRecord);                  // 0x666C00
extern BYTE  (__thiscall* IsTypeId_1_2_3_4)(const SObjectDefinition* pRecord);                  // 0x666C40
extern BYTE  (__thiscall* IsTypeId_Flag1_1_2_3_5)(const SObjectDefinition* pRecord);            // 0x69A470
extern BYTE  (__thiscall* IsTypeId_Flag1_1_2_3_Tier34)(const SObjectDefinition* pRecord);       // 0x69A420
// CEntityManager members (unported).
extern CIEntity* (__thiscall* CEntityManager_CreateEntity)(CEntityManager* pManager, const void* pRuntimeClass,
                                                           void* pCreateParam);                 // 0xBA36D0
extern CIEntity* (__thiscall* FindMappedValueById)(CEntityManager* pManager, DWORD dwEntityId);  // 0x517250
extern void (__thiscall* CEntityManager_DeferEntityRemoval)(CEntityManager* pManager, CIEntity* pEntity); // 0xBA3770
// CIDecoDisappear: fade the entity dwTargetEntityId out over fSeconds.
extern void (__thiscall* SetFadeFromFull)(CIEntity* pDisappear, DWORD dwTargetEntityId, float fSeconds); // 0xA49970
// CGlobalDataManager members (unported).
extern BYTE  (__thiscall* CGlobalDataManager_GetFlagBit0At1460)(CGlobalDataManager* pMgr, BYTE byFortress); // 0x939A60
extern SCharacterRecord* (__thiscall* CGlobalDataManager_GetCharacterData)(CGlobalDataManager* pMgr, DWORD dwRefObjId); // 0x93F630
extern SSkillDataView* (__thiscall* CGlobalDataManager_GetSkillData)(CGlobalDataManager* pMgr, DWORD dwSkillId);       // 0x93F5D0
// CCharacterDependentData members (unported; receiver = g_charDependentDataView).
extern int  (__thiscall* CCharacterDependentData_GetGuildRelationshipCode)(SCharDependentDataView* pData, DWORD dwGuildId); // 0x998280
extern BYTE (__thiscall* CCharacterDependentData_HasPartyMemberNamed)(SCharDependentDataView* pData, const LWString* pName); // 0x992940
// SCOSInfo members (unported; receiver = the COS record).
extern void (__thiscall* SCOSInfo_UpdateCooldowns)(SCOSInfo* pInfo, DWORD dwElapsedMs);          // 0x99F800
extern void (__thiscall* SCOSInfo_UpdateTimedEntry)(SCOSInfo* pInfo, BYTE bySlot, DWORD dwElapsedMs); // 0x9A0AA0
// The gear-by-level equip routine (free, cdecl; the character is the first argument).
extern BYTE EquipGearByLevelImpl(CICharactor* pChar, BYTE byLevel, int nArg2, int nArg3, int nArg4,
                                 int nArg5, int nArg6);                                         // 0x9E3C40
// The skill decoration factory (data-section function pointer) and the skill action starter on it.
extern CIEntity* (__cdecl* g_pfnCreateSkillDeco)();                                             // 0x110A820
extern void (__thiscall* StartSkillActionById)(CIEntity* pDeco, DWORD dwToken, CICharactor* pChar,
                                               DWORD dwEffectId, int nArg3, int nArg4, int nArg5); // 0xA54020
// The spawn-packet string reader (free; narrow string with a 16-bit length).
extern void (__thiscall* MsgStream_ReadStringW16)(CMsgStreamBuffer* pMsg, LString* pOut);      // 0x4F7A70
// The text table lookups (free; receiver = the table).
extern const LWString* (__thiscall* TextTable_GetText)(void* pTable, const wchar_t* pszKey);    // 0x8C9C30
extern const LWString* (__thiscall* GetTextByAnsiKey)(void* pTable, const LWString* pKey);      // 0x8C9BB0
// CGFontTexture members (unported; the owner label m_abOwnerFont and the other labels).
extern void (__thiscall* CGFontTexture_Construct)(void* font);                                  // 0x8B4F30
extern void (__thiscall* CGFontTexture_Destruct)(void* font);                                   // 0x8B3CD0
extern void (__thiscall* CGFontTexture_SetTextWithDefaultFont)(void* font, const LWString* pText); // 0x8B3BD0
extern void (__thiscall* CGFontTexture_RenderBackground)(void* font, const D3DXVECTOR3* pScreen, int nAlpha); // 0x8B4D90
extern void (__thiscall* CGFontTexture_SetAllColorSlots)(void* font, DWORD dwColor);            // 0x8B2B70
// CCObjCharacter (unported): the model of characters with equipment (operator new 0x1A4).
extern CCObjAnimation* (__thiscall* CCObjCharacter_Construct)(void* pMemory, CICharactor* pOwner); // 0xA61C90
// The cached render / texture-stage state setters of the device wrapper.
extern int (__thiscall* CachedTextureStageStateSet)(void* pWrapper, int nStage, int nType, int nValue); // 0x470010
extern int (__thiscall* CachedRenderStateSet)(void* pWrapper, int nState, int nValue);           // 0x471360
extern int (__thiscall* CachedRenderStateGet)(void* pWrapper, int nState, DWORD* pValue);        // 0x478500

namespace
{
    const char    s_szCosFile[]       = "D:\\vss-od\\Silkroad\\Client\\client\\ICCos.cpp";
    const wchar_t s_szSummonSound[]   = L"snd_cos_summon";
    const wchar_t s_szNewCosTitle[]   = L"UIIT_STT_COSNEWUI_TITLE";   // off_DA4744

    // Guild relations of CCharacterDependentData::GetGuildRelationshipCode.
    enum
    {
        RELATION_201 = 201,
        RELATION_202 = 202,
        RELATION_203 = 203,
        RELATION_204 = 204,
    };
    // CICharactor::SetMotionMode values and states.
    enum
    {
        MOTION_WALK    = 2,
        MOTION_RUN     = 3,
        STATE_MOVE     = 3,
        STATE_STALL    = 15,
    };
    const WORD   kStateDeadBit        = 0x0002;   // m_wActiveStates bit of state 1
    const WORD   kStateMovingBit      = 0x0200;   // state 9
    const WORD   kStateStallBit       = 0x8000;   // state 15
    const DWORD  kAbnormalSlowBit     = 0x0002;   // m_dwAbnormalMask: half animation speed
    const BYTE   kSpawnSummoned       = 1;        // m_bySpawnType of a newly summoned COS
    const BYTE   kObjectKindNoStar    = 4;        // GetObjectKind: no "*" before the owner name
    const BYTE   kCustomName          = 0x01;     // ReadCustomData flag byte: a custom name follows
    const BYTE   kCustomFlags         = 0x02;     //                            custom flag bytes follow
    const BYTE   kInitialCustomFlag   = 5;        // the ctor's single custom flag
    const DWORD  kSummonEffectId      = 0x80000021;
    const DWORD  kKind6EffectId       = 0x80000020;
    const DWORD  kOwnerColorNone      = 0xFFFFFFFF;
    const DWORD  kNameColorCos        = 0xFFFFFF55;   // -171
    const DWORD  kOwnerStallTimerMs   = 3000;
    const DWORD  kCooldownTimerMs     = 1000;
    const int    kStallAnimIndex      = 80;
    const int    kUnscaledPercent     = 100;
    const double kPercent             = 100.0;
    const double kWalkSpeedLimit      = 20.0;     // above: run animation
    const double kAnimSpeedDivisor    = 50.0;     // dbl_D8F0B0
    const double kSlowAnimFactor      = 0.5;      // dbl_E1B7D0
    const float  kMaxAnimSpeed        = 1.5f;     // flt_D819EC
    const float  kDespawnFadeSeconds  = 1.5f;     // flt_D819EC
    const double kOwnerLabelRaise     = 20.0;     // dbl_E1B830
    const int    kLabelAlpha          = 255;
    const int    kFogEnable           = D3DRS_FOGENABLE;
    const size_t kCCObjCharacterSize  = 0x1A4;
    // EquipGearByLevelImpl weapon kinds / gear classes of a fellow.
    const DWORD  kWeaponNoSkillOwner  = 255;      // the local character stands in for the owner
    const BYTE   kCountryEurope       = 1;

    void* RenderStateWrapper()
    {
        return &g_pGfxDevice_1112428;
    }

    SFontTextureView* FontView(void* pFont)
    {
        return static_cast<SFontTextureView*>(pFont);
    }
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9C6910
CICCos::CICCos()
{
    // m_cosLink (0x9C5C80) and m_strOwnerName are constructed; m_byUnknown7AC stays unset.
    CGFontTexture_Construct(m_abOwnerFont);
    m_customFlags.clear();
    m_customFlags.insert(kInitialCustomFlag);
    m_dwOwnerGID = 0;

    // A COS animates a character model (equipment of a fellow) instead of CICNonuser's plain one.
    delete m_pAnimation;
    void* pModelMemory = operator new(kCCObjCharacterSize);
    m_pAnimation = pModelMemory ? CCObjCharacter_Construct(pModelMemory, NULL) : NULL;
}

// 0x9C5D90; scalar deleting dtor 0x9C5E80.
CICCos::~CICCos()
{
    KillTimer(TIMER_OWNER_STALL);
    KillTimer(TIMER_COOLDOWNS);
    CGFontTexture_Destruct(m_abOwnerFont);
    // m_strOwnerName, m_cosLink (unlink 0x9C5650), then ~CICNonuser (0x9D4330).
}

// 0x9C6E10
CICCos* CICCos::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICCos));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICCos();
}

// 0x9C5560
void CICCos::DestroyObject(CICCos* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICCos();
        MemCacheFree(pObject);
    }
}

// 0x9C5E60 (slot 0)
void* CICCos::GetClassMetadataAddress()
{
    return &g_CICCosClassMeta;
}

// 0x9C5E70 (slot 1)
int CICCos::GetClassMetadataValue()
{
    return (int)g_CICCosClassId;
}

// --- queries -----------------------------------------------------------------------------------------

int CICCos::GetCosKind() const
{
    const SObjectDefinition* pRecord = m_pCharRecord;
    if (!pRecord->Bionic() || pRecord->GetTID1() != 1 || pRecord->GetTID2() != 2 || pRecord->GetTID3() != 3)
        return COS_NONE;
    return pRecord->GetTID4();
}

// 0x9C5580
bool CICCos::IsOwnerPartyMember()
{
    CIGIDObject* pOwner = CIGIDObject::GetGidObject(m_dwOwnerGID);
    return pOwner && IsKindOf(pOwner, &g_CICUserClassMeta)
        && CCharacterDependentData_HasPartyMemberNamed(&g_charDependentDataView, &pOwner->m_strName);
}

// 0x9C56C0
bool CICCos::ShouldDisplay()
{
    CIGIDObject* pOwner;
    if (GetCosKind() == COS_RIDE)
        pOwner = GetRiderObject();
    else
        pOwner = CIGIDObject::GetGidObject(m_dwOwnerGID);
    if (!pOwner || IsKindOf(pOwner, &g_CICPlayerClassMeta))
        return true;

    // In a siege fortress the options hide the COS of the owners of the hidden guild relations.
    if (CGlobalDataManager_GetFlagBit0At1460(&g_GlobalDataManager, g_pLocalPlayer->QuerySiegeFortress())
        && IsKindOf(pOwner, &g_CICUserClassMeta))
    {
        SGuildView* pGuild = static_cast<CICUser*>(pOwner)->GetGuild();
        if (pGuild)
        {
            int nRelation = CCharacterDependentData_GetGuildRelationshipCode(&g_charDependentDataView,
                                                                             pGuild->dwGuildId);
            if (g_bHideSiegeAllies && (nRelation == RELATION_201 || nRelation == RELATION_203))
                return false;
            if (g_bHideSiegeEnemies && (nRelation == RELATION_202 || nRelation == RELATION_204))
                return false;
        }
    }
    if (IsTypeId_1_2_3_4(m_pCharRecord) && g_gameOptions.bHidePickPets)
        return false;
    return true;
}

// 0x9C5810 (slot 41)
bool CICCos::IsFriendly()
{
    int nKind = GetCosKind();
    if (nKind == COS_RIDE)
    {
        CICharactor* pRider = GetRiderObject();
        if (pRider)
            return pRider->IsFriendly();
    }
    else if (nKind == COS_TRANSPORT)
    {
        return CICharactor::IsFriendly();
    }
    return false;
}

// 0x9C58B0 (slot 42)
bool CICCos::CanAttack(int nUnused)
{
    int nKind = GetCosKind();
    if (nKind == COS_RIDE)
    {
        CICharactor* pRider = GetRiderObject();
        return pRider ? pRider->CanAttack(nUnused) : false;
    }
    if (nKind != COS_TRANSPORT)
    {
        if (!IsTypeId_1_2_3_3(m_pCharRecord) && !IsTypeId_Flag1_1_2_3_5(m_pCharRecord))
        {
            IsTypeId_1_2_3_4(m_pCharRecord);   // result unused in the original
            return false;
        }
        CIGIDObject* pOwner = CIGIDObject::GetGidObject(m_dwOwnerGID);
        if (pOwner && IsKindOf(pOwner, &g_CICUserClassMeta))
            return static_cast<CICharactor*>(pOwner)->CanAttack(nUnused);
    }
    if (nUnused)
        return true;
    return CICharactor::CanAttack(0);
}

// --- per-frame ---------------------------------------------------------------------------------------

// 0x9C59C0 (slot 9)
void CICCos::Update()
{
    // Pets walk at the run speed scaled by the movement speed factor.
    float fSpeed = 0.0f;
    int nKind = GetCosKind();
    if (nKind == COS_ATTACK || nKind == COS_PICK)
    {
        fSpeed = m_movement.fSpeedScale * m_movement.afSpeed[1];
        m_movement.afSpeed[0] = fSpeed;
    }

    CICharactor::Update();

    nKind = GetCosKind();
    if (nKind == COS_ATTACK || nKind == COS_PICK)
    {
        float fAnimSpeed = 1.0f;
        if (fSpeed <= kWalkSpeedLimit && m_movement.bRun)
        {
            SetMotionMode(MOTION_WALK);
        }
        else if (fSpeed > kWalkSpeedLimit)
        {
            if (m_wActiveStates & kStateMovingBit)
                fAnimSpeed = (float)(fSpeed / kAnimSpeedDivisor);
            if (m_movement.bRun != 1)
                SetMotionMode(MOTION_RUN);
        }
        if (m_dwAbnormalMask & kAbnormalSlowBit)
            fAnimSpeed = (float)(fAnimSpeed * kSlowAnimFactor);
        if (fAnimSpeed > kMaxAnimSpeed)
            fAnimSpeed = kMaxAnimSpeed;
        m_fAnimSpeed = fAnimSpeed;
    }

    // The local COS record forgets a GID that no longer names a living character.
    if (g_pLocalPlayer)
    {
        SCOSInfo* pInfo = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwGID);
        if (pInfo && pInfo->dwField163CC)
        {
            CIGIDObject* pObject = CIGIDObject::GetGidObject(pInfo->dwField163CC);
            if (!pObject || !IsKindOf(pObject, &g_CICharactorClassMeta)
                || (static_cast<CICharactor*>(pObject)->m_wActiveStates & kStateDeadBit))
                pInfo->dwField163CC = 0;
        }
    }

    // The owner label takes the owner's name colour (a fellow: its guild label's colour).
    CIGIDObject* pOwner = CIGIDObject::GetGidObject(m_dwOwnerGID);
    if (pOwner)
    {
        CGFontTexture_SetAllColorSlots(m_abOwnerFont, FontView(pOwner->m_abNameFont)->dwColor);
        if (GetCosKind() == COS_FELLOW)
        {
            SGuildView* pGuild = static_cast<CICUser*>(pOwner)->GetGuild();
            if (pGuild)
                CGFontTexture_SetAllColorSlots(m_abOwnerFont, FontView(pGuild->pNameLabel)->dwColor);
        }
    }
    else if (GetCosKind() != COS_FELLOW)
    {
        CGFontTexture_SetAllColorSlots(m_abOwnerFont, kOwnerColorNone);
    }
}

// 0x9C57D0 (slot 10)
void CICCos::Render()
{
    if (ShouldDisplay())
        CICharactor::Render();
}

// 0x9C6820 (slot 15)
void CICCos::OnTransformChanged(int nKind, int nParam)
{
    if (nKind == TRANSFORM_STATUS && ShouldDrawName() && !m_strOwnerName.empty()
        && g_gameOptions.bShowMonsterNames)
    {
        CachedTextureStageStateSet(RenderStateWrapper(), 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        CachedTextureStageStateSet(RenderStateWrapper(), 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        DWORD dwFog = 0;
        CachedRenderStateGet(RenderStateWrapper(), kFogEnable, &dwFog);
        if (dwFog)
            CachedRenderStateSet(RenderStateWrapper(), kFogEnable, 0);
        if (!m_strOwnerName.empty())
        {
            m_vLabelPos.y = (float)(m_vLabelPos.y - kOwnerLabelRaise);
            CGFontTexture_RenderBackground(m_abOwnerFont, &m_vLabelPos, kLabelAlpha);
        }
        if (dwFog)
            CachedRenderStateSet(RenderStateWrapper(), kFogEnable, 1);
        CachedTextureStageStateSet(RenderStateWrapper(), 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    }
    CICharactor::OnTransformChanged(nKind, nParam);
}

// 0x9C6540 (slot 5)
void CICCos::OnTimer(DWORD dwTimerId)
{
    if (dwTimerId == TIMER_OWNER_STALL)
    {
        // Sit down with an owner who opened a stall; get up when the stall closes.
        CIGIDObject* pOwner = m_dwOwnerGID ? CIGIDObject::GetGidObject(m_dwOwnerGID) : NULL;
        if (pOwner)
        {
            bool bOwnerStall = (static_cast<CICharactor*>(pOwner)->m_wActiveStates & kStateStallBit) != 0;
            bool bOwnStall = (m_wActiveStates & kStateStallBit) != 0;
            if (bOwnerStall && !bOwnStall)
            {
                if (m_pAnimation->HasAnimation(&g_strDefaultAnimName, kStallAnimIndex, 1))
                    TryEnterState(STATE_STALL, 0);
            }
            else if (!bOwnerStall && bOwnStall)
            {
                TryEnterState(STATE_MOVE, 0);
            }
        }
    }
    else if (dwTimerId == TIMER_COOLDOWNS)
    {
        // BUG(CL-1026): g_pLocalPlayer is not checked here.
        SCOSInfo* pInfo = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwGID);
        if (pInfo)
        {
            DWORD dwElapsed = g_dwCurrentTime - CObjChild::s_pCurrentTimer->dwLastFireTime;
            if (pInfo->byType == COS_TRANSPORT && !pInfo->m_mapCooldown.empty())
            {
                for (LMap<BYTE, SCosCooldown*>::Type::iterator it = pInfo->m_mapCooldown.begin();
                     it != pInfo->m_mapCooldown.end(); ++it)
                    SCOSInfo_UpdateTimedEntry(pInfo, it->second->byField4, dwElapsed);
            }
            if (!pInfo->m_mapSkillCooldown.empty())
                SCOSInfo_UpdateCooldowns(pInfo, dwElapsed);
        }
    }
    CICharactor::OnTimer(dwTimerId);
}

// --- spawn / despawn ---------------------------------------------------------------------------------

// 0x9C55D0 (slot 22)
void CICCos::LoadReferenceData(CMsgStreamBuffer* pMsg)
{
    CICharactor::LoadReferenceData(pMsg);
}

// 0x9C5D20 (slot 26)
void CICCos::ReadSpawnType(CMsgStreamBuffer* pMsg)
{
    CIGIDObject::ReadSpawnType(pMsg);
    if (m_bySpawnType != kSpawnSummoned || !IsTypeId_Flag1_1_2_3_Tier34(m_pCharRecord))
        return;
    CIEntity* pDeco = g_pfnCreateSkillDeco();
    StartSkillActionById(pDeco, 0, this, kSummonEffectId, 0, 1, 0);
    AddAttachedEntity(pDeco);
    g_pSoundManager->vfptr->PlayEventSound(g_pSoundManager, s_szSummonSound, this, 0);
}

// 0x9C60B0 (slot 25)
void CICCos::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    LoadReferenceData(pMsg);                    // slot 22
    ReadSpawnPosition(pMsg);                    // slot 23
    ReadCustomData(pMsg);                       // slot 34

    SCharacterRecord* pRecord = m_pCharRecord;
    float fScale = 1.0f;
    m_byUnknown7AC = 0;
    DWORD dwModelVariant = 0;
    switch (pRecord->byExt260)
    {
    case 1:
        dwModelVariant = 1;
        break;
    case 3:
        dwModelVariant = 3;
        break;
    default:
        break;
    }

    if (GetCosKind() == COS_FELLOW)
    {
        // A fellow looks like its owner (the local character when the packet names none), with the
        // gear of its skill's weapon kind at its level.
        // BUG(CL-1027): both records are used after a failed assert.
        SSkillDataView* pSkill = CGlobalDataManager_GetSkillData(&g_GlobalDataManager, pRecord->adwItemList[0]);
        if (!pSkill && !BSAssertDialog(345, s_szCosFile, "pSkill"))
            __debugbreak();
        DWORD dwWeaponType = pSkill->dwWeaponType;
        int nLevel = (int)pRecord->dwExt1C0;
        DWORD dwOwnerRefObjId = 0;
        pMsg->ReadBytes(&dwOwnerRefObjId, sizeof(dwOwnerRefObjId));
        if (!dwOwnerRefObjId)
        {
            dwOwnerRefObjId = g_pLocalPlayer->m_dwRefObjId;
            dwWeaponType = kWeaponNoSkillOwner;
        }
        SCharacterRecord* pOwnerData = CGlobalDataManager_GetCharacterData(&g_GlobalDataManager, dwOwnerRefObjId);
        if (!pOwnerData && !BSAssertDialog(364, s_szCosFile, "pObjOwnerData"))
            __debugbreak();
        LString* pModelFile = &pOwnerData->strModelFile;
        if (pModelFile->empty() && pOwnerData->dwOrgObjID)
        {
            SCharacterRecord* pOrgData = CGlobalDataManager_GetCharacterData(&g_GlobalDataManager,
                                                                             pOwnerData->dwOrgObjID);
            if (pOrgData)
                pModelFile = &pOrgData->strModelFile;
        }
        BYTE byCountry = pOwnerData->byCountryCopy;
        int nGender = (int)pOwnerData->dwExt1C4;
        LoadModelWithFallback(pModelFile, 1);

        int nGearClass = 3;
        if (byCountry == kCountryEurope)
        {
            switch (dwWeaponType)
            {
            case 10: case 11: case 14: case 15:
                nGearClass = 1;
                break;
            case 12: case 13:
                nGearClass = 2;
                break;
            default:
                break;
            }
        }
        else if (dwWeaponType == 1 || dwWeaponType == kWeaponNoSkillOwner)
        {
            nGearClass = 1;
        }
        EquipGearByLevelImpl(this, byCountry, nGender, nLevel, nGearClass, (int)dwWeaponType, 0);
    }
    else
    {
        // The record's model, or the origin record's when the first is empty.
        m_pAnimation->m_dwResKey = dwModelVariant;
        LString* pModelFile = &m_pRefObj->strModelFile;
        if (pModelFile->empty() && m_pOrgRefObj)
            pModelFile = &m_pOrgRefObj->strModelFile;
        LoadModelWithFallback(pModelFile, 1);
    }

    int nScalePercent = (int)m_pCharRecord->dwScale;
    if (nScalePercent != kUnscaledPercent)
        fScale = (float)(nScalePercent / kPercent);
    SetScale(fScale);
    UpdateModelHeight();                        // slot 28

    LWString strName(m_strName);
    SetName(&strName, 0);                       // slot 29
    CGFontTexture_SetAllColorSlots(m_abNameFont, kNameColorCos);
    SetOwnerName(&m_strOwnerName, 1);
    ApplySpawnPosition();                       // slot 27

    if (GetCosKind() != COS_RIDE)
        pMsg->ReadBytes(&m_dwOwnerGID, sizeof(m_dwOwnerGID));
    if (GetCosKind() == COS_KIND6)
        SetAttachedEffect((int)kKind6EffectId);

    AddTimer(TIMER_OWNER_STALL, kOwnerStallTimerMs);
    // BUG(CL-1026): g_pLocalPlayer is not checked here.
    SCOSInfo* pInfo = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwGID);
    if (pInfo && (pInfo->byType == COS_TRANSPORT || !pInfo->m_mapSkillCooldown.empty()
                  || !pInfo->m_mapCooldown.empty()))
    {
        // Count the time the COS was away off its cooldowns, then keep counting every second.
        if (pInfo->dwField163F0)
            SCOSInfo_UpdateCooldowns(pInfo, g_dwCurrentTime - pInfo->dwField163F0);
        AddTimer(TIMER_COOLDOWNS, kCooldownTimerMs);
    }
}

// 0x9C6A40 (slot 34)
void CICCos::ReadCustomData(CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(&m_byUnknown4FC, sizeof(m_byUnknown4FC));
    if (m_byUnknown4FC & kCustomName)
    {
        LString strNarrow;
        MsgStream_ReadStringW16(pMsg, &strNarrow);
        MultiToWide(strNarrow.c_str(), &m_strName);
    }
    if (m_byUnknown4FC & kCustomFlags)
    {
        BYTE byCount = 0;
        pMsg->ReadBytes(&byCount, sizeof(byCount));
        for (; byCount; --byCount)
        {
            BYTE byFlag = 0;
            pMsg->ReadBytes(&byFlag, sizeof(byFlag));
            m_customFlags.insert(byFlag);
        }
    }

    int nKind = GetCosKind();
    if (nKind != COS_TRANSPORT && nKind != COS_ATTACK && nKind != COS_PICK && nKind != COS_KIND6
        && !IsTypeId_Flag1_1_2_3_5(m_pCharRecord))
        return;

    // Pets carry their own name.
    if (nKind == COS_ATTACK || nKind == COS_PICK)
    {
        LString strNarrow;
        MsgStream_ReadStringW16(pMsg, &strNarrow);
        m_strName = MultiToLWString(strNarrow);
    }
    MsgStream_ReadStringW16(pMsg, &m_strOwnerName);
    if (GetCosKind() == COS_KIND6)
        return;

    BYTE byObjectKind = 0;
    pMsg->ReadBytes(&byObjectKind, sizeof(byObjectKind));
    SetObjectKind(byObjectKind);                // slot 44
    if (m_strName.empty())
    {
        if (byObjectKind == KIND_DEFAULT)
            m_strName = *TextTable_GetText(&g_nameTextTable, s_szNewCosTitle);
        else
            m_strName = *GetTextByAnsiKey(&g_nameTextTable, &m_pCharRecord->strNameStrID);
    }
    if (GetCosKind() != COS_PICK)
    {
        BYTE byPkState = 0;
        pMsg->ReadBytes(&byPkState, sizeof(byPkState));
        SetPkState(byPkState);
    }
}

// 0x9C5EA0
void CICCos::SetOwnerName(const LString* pName, int bRebuildLabel)
{
    m_strOwnerName.assign(*pName, 0, LString::npos);
    if (!bRebuildLabel)
        return;

    LWString strLabel;
    if (!m_strOwnerName.empty())
    {
        MultiToWide(m_strOwnerName.c_str(), &strLabel);
        if (GetObjectKind() != kObjectKindNoStar && !IsTypeId_Flag1_1_2_3_5(m_pCharRecord))
            strLabel = L"*" + strLabel;
    }
    if (GetCosKind() == COS_FELLOW)
        strLabel = L"[" + strLabel + L"]";
    CGFontTexture_SetTextWithDefaultFont(m_abOwnerFont, &strLabel);
}

// 0x9C66E0 (slot 19)
void CICCos::Despawn(int bImmediate)
{
    // The local COS record keeps the last server position and, with cooldowns running, the time.
    if (g_pLocalPlayer)
    {
        SCOSInfo* pInfo = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwGID);
        if (pInfo)
        {
            const NavPlace& place = m_movement.serverPos.place;
            pInfo->wLastRegionId = place.wRegionID;
            pInfo->afLastPos[0] = place.pos.x;
            pInfo->afLastPos[1] = place.pos.y;
            pInfo->afLastPos[2] = place.pos.z;
            if (!pInfo->m_mapSkillCooldown.empty() || !pInfo->m_mapCooldown.empty())
                pInfo->dwField163F0 = g_dwCurrentTime;
        }
    }

    OnTransformChanged(TRANSFORM_REMOVED, 0);   // slot 15
    UnregisterGid();

    if (!bImmediate && m_pAnimation && m_pAnimation->m_pAnim)
    {
        // Leave a fading copy of the model behind (and of the ride shown under it).
        // BUG(CL-1014): the decorations are NULL while the entity manager is locked.
        CIEntity* pDisappear = CEntityManager_CreateEntity(g_pEntityManager, &g_CIDecoDisappearClassMeta, NULL);
        SetFadeFromFull(pDisappear, m_dwEntityId, kDespawnFadeSeconds);
        if (m_pLodData->pRideModelFile)
        {
            // BUG(CL-1026): the ride is not checked.
            CICharactor* pRide = GetRideObject();
            CIEntity* pRideDisappear = CEntityManager_CreateEntity(g_pEntityManager, &g_CIDecoDisappearClassMeta,
                                                                   NULL);
            SetFadeFromFull(pRideDisappear, pRide->m_dwEntityId, kDespawnFadeSeconds);
        }
        return;
    }

    if (FindMappedValueById(g_pEntityManager, m_dwEntityId))
        CEntityManager_DeferEntityRemoval(g_pEntityManager, this);
}
