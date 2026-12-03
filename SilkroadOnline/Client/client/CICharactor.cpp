#include "CICharactor.h"
#include <new>                                  // placement new
#include <stdlib.h>                             // rand
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes
#include "StringConvert.h"                      // MultiToWide, MultiToLWString
#include "Data/SObjectDefinition.h"             // record fields
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/RefShopLookups.h"                // g_GlobalDataManager (FindObjectRecordById 0x93F710)
#include "SStateHandler.h"                      // g_aStateHandlers
#include "SDecoView.h"                          // slots 14-16 of the attached decorations
#include "SCharactorView.h"                     // CICMonster rank byte (SetName)
#include "SWorldView.h"
#include "SRenderContextView.h"

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// Runtime-class records (each class's slot 0 returns its record) and CICharactor's class id.
extern BYTE  g_CICharactorClassMeta;     // 0x00EF1A5C  CICharactor (slot 0, 0x9D2AB0)
extern DWORD g_CICharactorClassId;       // 0x00EF1A68  CICharactor (slot 1, 0x9D2AC0)
extern BYTE  g_CICUserClassMeta;         // 0x00EF1BC0  CICUser
extern BYTE  g_CICMonsterClassMeta;      // 0x00EF1A84  CICMonster
extern BYTE  g_CICNonuserClassMeta;      // 0x00EF1AA4  base of COS / ATStruct / NPC (inferred: CICNonuser)
extern BYTE  g_CICNPCClassMeta;          // 0x00EF1AC4  CICNPC
extern BYTE  g_CICCosClassMeta;          // 0x00EEF6F0  CICCos
extern BYTE  g_CICATStructClassMeta;     // 0x00EE774C  CICATStruct
extern BYTE  g_CIDecoAppearClassMeta;    // 0x0110A770  CIDecoAppear (the spawn fade-in)

// The local character, the capture-mode flag, frame time and the current time.
extern CICharactor* g_pLocalPlayer;      // 0x00EEF5EC
extern BYTE  g_bCaptureMode;             // 0x00EEF5F4  only some characters are drawn while set
extern DWORD g_dwAnimOwnerCtx;           // 0x0110F7F8  elapsed milliseconds of this frame
extern float g_fFrameElapsed;            // 0x0110F7FC  elapsed seconds of this frame
extern DWORD g_dwCurrentTime;            // 0x0110F800
extern D3DXVECTOR3 g_vUpNormal;          // 0x00EE5C54  (0, 1, 0): the normal in dungeon regions

extern SWorldView         g_worldView;           // 0x01101950
extern SRenderContextView g_renderContextView;   // 0x01112FB0

// The entity manager (unported) and its single instance pointer.
class CEntityManager;
extern CEntityManager* g_pEntityManager; // 0x0110F7D8

// The global-id hash map behind 0xA95D30 (instance 0x0110AF80, unported); returns the model record.
struct SGlobalIdHashMapView;
extern SGlobalIdHashMapView g_globalIdHashMap;   // 0x0110AF80

// The navigation cell under the character (CIObject +0x74; NavMesh_new CRTNavCell, not compiled into
// the client yet). Typed-vtable view of the two slots called here.
struct SNavCellView
{
    struct Vtbl
    {
        void* reserved_00_01[2];                                               // slots 0..1
        // slot 2 (+0x08): CRTNavCell::Slot02 (1 for the outdoor cells).
        bool (__thiscall* Slot02)(SNavCellView* pCell);
        void* reserved_03;                                                     // slot 3
        // slot 4 (+0x10): CRTNavCell::GetWorldNormal: the ground normal at the place.
        D3DXVECTOR3* (__thiscall* GetWorldNormal)(SNavCellView* pCell, const NavPlace* pPlace);
    };
    const Vtbl* vfptr;   // +0x00
};

// The sound manager (pointer at 0x0110AAD8, unported). Typed-vtable view of the slots called here.
struct SSoundManagerView
{
    struct Vtbl
    {
        void* reserved_00_08[9];                                               // slots 0..8
        // slot 9 (+0x24): play the event sound pszName at pOwner.
        void (__thiscall* PlayEventSound)(SSoundManagerView* pMgr, const wchar_t* pszName,
                                          CICharactor* pOwner, int nZero);
        void* reserved_10_20[11];                                              // slots 10..20
        // slot 21 (+0x54): start a looping sound.
        void (__thiscall* PlayLoop)(SSoundManagerView* pMgr, const char* pszName, int nChannel, int nLoop);
        void* reserved_22;                                                     // slot 22
        // slot 23 (+0x5C): stop the looping sound.
        void (__thiscall* StopLoop)(SSoundManagerView* pMgr, int nZero, int nChannel);
    };
    const Vtbl* vfptr;   // +0x00
};
extern SSoundManagerView* g_pSoundManager;   // 0x0110AAD8

// The client data object 0xEEEBD8 (CCharacterDependentData, unported): the local character's name
// (inlined accessor 0x9870F0 returns its +0x224) and the local guild name (accessor 0x9870D0 returns
// +0x148; the name is at +0x18 of that).
struct SCharDependentDataView
{
    BYTE     reserved_000[0x160];   // +0x000 .. +0x15F
    LWString strLocalGuildName;     // +0x160
    BYTE     reserved_17C[0xA8];    // +0x17C .. +0x223
    LWString strLocalName;          // +0x224
};
C_ASSERT(offsetof(SCharDependentDataView, strLocalGuildName) == 0x160);
C_ASSERT(offsetof(SCharDependentDataView, strLocalName)      == 0x224);
extern SCharDependentDataView g_charDependentDataView;   // 0x00EEEBD8

// The guild record of a CICUser (CICUser +0x7C4, inlined getter 0x9DB0F0; unported).
struct SGuildView
{
    DWORD    dwUnknown00;   // +0x00
    LWString strName;       // +0x04
    BYTE     reserved_20[0x10];
    DWORD    dwGuildId;     // +0x30
};
C_ASSERT(offsetof(SGuildView, dwGuildId) == 0x30);
// The CICUser fields CanAttack reads (CICUser is unported).
struct SUserView
{
    BYTE        reserved_000[0x7C4];
    SGuildView* pGuild;      // +0x7C4
};
C_ASSERT(offsetof(SUserView, pGuild) == 0x7C4);
// The guilds the local guild is at war with (map at 0x00EEDC04; only find() is used).
extern LMap<DWORD, DWORD>::Type g_guildWarMap;   // 0x00EEDC04

// The spawn packet's buff list: count, skill ids, tokens and flags (globals of ICharactor.cpp),
// consumed by CreatePendingSkillEffects. The local CICPlayer also keeps (skill, token) pairs in its
// list at +0x204C.
extern int   g_nPendingBuffCount;              // 0x00EF1A58
extern DWORD g_adwPendingBuffSkill[];          // 0x00EF0AB8
extern DWORD g_adwPendingBuffToken[];          // 0x00EEFB18
extern BYTE  g_abPendingBuffFlag[];            // 0x00EEF730
struct SLocalPlayerBuffView
{
    BYTE reserved_0000[0x204C];
    LList<std::pair<DWORD, DWORD> >::Type buffTokens;   // +0x204C
};
C_ASSERT(offsetof(SLocalPlayerBuffView, buffTokens) == 0x204C);
// The skill record (unported): +0x2C8 nonzero = the packet carries a flag byte; its sub-record
// (inlined accessor 0x95F4D0 returns +0x774) has +0x61 nonzero = the packet carries a token.
struct SSkillParamView
{
    BYTE reserved_00[0x61];
    BYTE bHasToken;          // +0x61
};
struct SSkillDataView
{
    BYTE            reserved_000[0x2C8];
    DWORD           dwHasFlag;     // +0x2C8
    BYTE            reserved_2CC[0x774 - 0x2CC];
    SSkillParamView param;         // +0x774
};
C_ASSERT(offsetof(SSkillDataView, dwHasFlag) == 0x2C8);
C_ASSERT(offsetof(SSkillDataView, param)     == 0x774);

// The text tables (unported): the name table (0x00EEDE90) and the key of the monster rank prefix.
extern char g_nameTextTable;                         // 0x00EEDE90
extern const wchar_t g_szMonsterRankTextKey[];       // 0x00DA51E4

// --- foreign functions (thiscall members modelled as typed pointers; VC8 forbids __thiscall on a free
// function, so the first parameter is the ECX receiver) -----------------------------------------------
extern BYTE  (__thiscall* IsKindOf)(CObj* pObject, const void* pClassMeta);                     // 0xB94B90
extern BYTE  (__thiscall* IsExactKindOf)(CObj* pObject, const void* pClassMeta);                // 0xB94B70
extern CIEntity* (__thiscall* CEntityManager_CreateEntity)(CEntityManager* pManager, const void* pRuntimeClass,
                                                           void* pCreateParam);                 // 0xBA36D0
extern CIEntity* (__thiscall* FindMappedValueById)(CEntityManager* pManager, DWORD dwEntityId);  // 0x517250
// CIDecoAppear (owner of the record 0x110A770): fade the entity dwTargetEntityId in over fSeconds.
extern void (__thiscall* SetFadeFromZero)(CIEntity* pAppear, DWORD dwTargetEntityId, float fSeconds); // 0xA48A20
extern SCharLodData* (__thiscall* FindInGlobalIdHashMap)(SGlobalIdHashMapView* pMap, DWORD dwId,
                                                         const SObjectDefinition* pFallback);   // 0xA95D30
// The ray / bounding-box test (free; pDir is also passed in ECX by the original).
extern double (__cdecl* RayBoundingBoxDistance)(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir,
                                                const SCompoundBounds* pBounds, void* pTransform);  // 0xA5B000
// The terrain light factor at a position (receiver: the object pointed to by 0x0110F810).
extern void* g_pTerrainLightInfo;                                                               // 0x0110F810
extern double (__thiscall* QueryRegionRenderFactor)(void* pInfo, WORD wRegionId, const Vector3* pPos); // 0xAA1030
// Movement packet reader (free; receiver = SICharInfo's move-destination record).
extern void (__thiscall* DeserializeMovement)(SMoveDestination* pDest, CMsgStreamBuffer* pMsg, int bFull); // 0x8A5640
// CMsgStreamBuffer: read a WORD-length-prefixed narrow string (not yet a declared member).
extern void (__thiscall* MsgStream_ReadStringW16)(CMsgStreamBuffer* pMsg, LString* pOut);      // 0x4F7A70
// CGlobalDataManager::FindSkillDataOnDemand (unported member).
extern SSkillDataView* (__thiscall* FindSkillDataOnDemand)(CGlobalDataManager* pMgr, DWORD dwSkillId); // 0x93F250
// The text table lookups (free; receiver = the table).
extern const LWString* (__thiscall* GetTextByAnsiKey)(void* pTable, const LWString* pKey);      // 0x8C9BB0
extern const LWString* (__thiscall* TextTable_GetText)(void* pTable, const wchar_t* pszKey);              // 0x8C9C30
// CQuestManager::FindActiveQuest and the local player's quest manager (CICPlayer +0x20D0, inline 0x9D4C60).
class CQuestManager;
extern CQuestManager* (__thiscall* CICPlayer_GetQuestManager)(CICharactor* pPlayer);            // 0x9D4C60
extern int (__thiscall* CQuestManager_FindActiveQuest)(CQuestManager* pMgr, DWORD dwGID);       // 0x8B9150
// The skill decoration factory (data-section function pointer; the result is the CIDeco that the
// character adopts with AddAttachedEntity) and the skill action starter on it (free in the index).
extern CIEntity* (__cdecl* g_pfnCreateSkillDeco)();                                             // 0x110A820
extern void (__thiscall* StartSkillActionById)(CIEntity* pDeco, int nZero, CICharactor* pChar,
                                               DWORD dwEffectId, int nArg3, int nArg4, int nArg5); // 0xA54020
// The default animation name of a rider (an LString global).
extern LString g_strRiderAnimation;                                                             // 0x00EC62F0
// CIDecoSkill::BeginSkill (unported).
extern void (__thiscall* CIDecoSkill_BeginSkill)(CIEntity* pSkill, DWORD dwSkillId);           // 0xA53610
// CICUser members (unported).
extern void (__thiscall* CICUser_SetStallOpen)(CICharactor* pUser, int bOpen);                  // 0x9DD040
extern BYTE (__thiscall* CICUser_GetCombatRelationFlags)(CICharactor* pUser);                   // 0x9DD8F0
// The record type predicate (free; receiver = the record).
extern BYTE (__thiscall* IsTypeId_1_2_3_3)(const SObjectDefinition* pRecord);                   // 0x666C00
// Guild-name test (free, cdecl).
extern bool (__cdecl* CheckWStringWithContext)(const LWString* pName, const LWString* pOther);  // 0x4E9530
// The embedded CGFontTexture (unported; same externs as CIGIDObject's).
extern void (__thiscall* CGFontTexture_Construct)(void* font);                                  // 0x8B4F30
extern void (__thiscall* CGFontTexture_Destruct)(void* font);                                   // 0x8B3CD0
extern void (__thiscall* CGFontTexture_SetAllColorSlots)(void* font, DWORD dwColor);            // 0x8B2B70
extern void (__thiscall* CGFontTexture_SetTextWithDefaultFont)(void* font, const LWString* pText); // 0x8B3BD0
extern void (__thiscall* CGFontTexture_ClearGlyphs)(void* font);                                // 0x8B37A0
extern void (__thiscall* CGFontTexture_SetField2C)(void* font, DWORD dwValue);                  // 0x8B2C60

namespace
{
    const char s_szCharactorFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\ICharactor.cpp";

    const int    kStateCount          = 16;
    const DWORD  kModelInterfaceQuery = 0x10000001;  // OnEntityMessage: the engine model
    const int    kWorldOptionModelSfx = 25;          // world option tied to record flag 0x01
    const BYTE   kLodFlagWorldOption  = 0x01;        // SCharLodData::byFlags
    const int    kSoundChannelLoop    = 2;
    const float  kNoLightFactor       = 0.6f;        // colour factor off the outdoor cells
    const float  kModelHeightUnit     = 20.0f;
    const float  kNormalBlendSeconds  = 0.3f;
    const float  kScaleBlendSeconds   = 0.1f;        // flt_E1B7FC
    const float  kScaleBlendRate      = 10.0f;       // flt_D81A88
    const float  kSpawnFadeSeconds    = 2.0f;
    const int    kIdleEmoteMinMs      = 2000;
    const int    kIdleEmoteRetryMs    = 15000;
    const int    kIdleEmoteNextMs     = 10000;
    const int    kIdleEmoteRandomMs   = 5000;
    const WORD   kIdleStates          = 0x0109;      // idle emotes only in these states ...
    const WORD   kNonIdleStates       = 0xFEF6;      // ... and none of these
    const DWORD  kNpcNameColor        = 0xFF9ED0FF;  // -6369025
    const BYTE   kRankPrefixRarity    = 7;
    const BYTE   kStanceStall         = 4;
    const BYTE   kMotionWalk          = 2;
    const BYTE   kMotionRun           = 3;
    const BYTE   kMotionSit           = 4;
    const BYTE   kLifeDead            = 2;
    const BYTE   kGuildWarRelation    = 0xC0;

    // The character states the movement / timers enter.
    enum
    {
        STATE_STAND     = 0,
        STATE_DEAD      = 1,
        STATE_MOVE      = 3,
        STATE_SIT       = 6,
        STATE_IDLE_EMOTE = 7,
        STATE_8         = 8,
        STATE_MOVING    = 9,
        STATE_STALL     = 15,
    };

    // The record type both IsFriendly and CanAttack accept besides CICUser: bionic, TypeID 1/2/3/2.
    bool IsRecordType_1_2_3_2(const SObjectDefinition* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 2
            && pRecord->GetTID3() == 3 && pRecord->GetTID4() == 2;
    }

    // The renderer behind the render context (0xBBDA90 -> 0xBC1030).
    SModelRendererView* GetModelRenderer()
    {
        return g_renderContextView.pRenderer;
    }

    SNavCellView* AsNavCell(DWORD dwCell)
    {
        return reinterpret_cast<SNavCellView*>(dwCell);
    }
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9D2AD0
CICharactor::CICharactor()
{
    // Bases: CIGIDObject (0x9C2340), SICharInfo (zeroes the destination); members in declaration order:
    // the CClassLink<CICharactor> ctor (0x9C8A50), the two lists, the set, the map, the vector, the
    // label CGFontTexture, the byte set and the movement controller (0x9E0CD0).
    CGFontTexture_Construct(m_abLabelFont);

    m_dwUnknown468   = 0;
    m_bPointLightActive = 0;
    m_dwUnknown46C   = 0;
    m_byStance       = 0;
    m_wActiveStates  = 0;
    m_movement.Initialize(this);
    m_nActionDelayMs = 0;
    m_dwUnknown4E4   = 0;
    m_byUnknown2A9   = 0;
    m_dwRideEntityId = 0;
    m_dwRiderEntityId = 0;
    m_dwOverrideRefObjId = 0;
    m_byUnknown441   = 0;
    m_bDrawnByRide   = 0;
    m_dwUnknown2A4   = 0;
    lifeState        = 1;
    m_byVisibilityMode = 0;

    m_animSpeedBlend.vCurrent  = 1.0f;
    m_animSpeedBlend.vStart    = 1.0f;
    m_animSpeedBlend.vTarget   = 1.0f;
    m_animSpeedBlend.vDelta    = 0.0f;
    m_animSpeedBlend.bDone     = 1;
    m_animSpeedBlend.fT        = 1.0f;
    m_animSpeedBlend.fDuration = 0.5f;
    m_animSpeedBlend.fRate     = 2.0f;

    m_dwUnknown2C4   = 0;
    m_dwHealth       = 0;
    m_dwUnknown450   = 0;
    m_dwMaxHealth    = 0;
    m_dwExtraRefData = 0;
    m_pCharRecord    = NULL;
    m_byUnknown4FC   = 0;
    m_dwSpawnScalePercents = 0;
    m_bNormalDirty   = 0;
    m_byUnknown2A8   = 0;
    m_pLodData       = NULL;
    m_bNormalPending = 0;
    m_normalBlend.Reset(D3DXVECTOR3(0.0f, 1.0f, 0.0f), kNormalBlendSeconds);

    m_scaleBlend.fDuration = kScaleBlendSeconds;
    m_scaleBlend.fRate     = kScaleBlendRate;
    m_scaleBlend.Reset(D3DXVECTOR2(0.0f, 0.0f));

    m_customFlags.clear();
    m_bMovementFrozen = 0;
    m_byUnknown50C    = 0;
    m_byObjectKind    = KIND_DEFAULT;
    m_byUnknown50E    = 0;
    m_dwEffectQueueTime = g_dwCurrentTime;
    for (int i = 0; i < kStateCount; ++i)
        m_aStateSlot[i].nTimer = -1;

    AddTimer(TIMER_MOVE_CHECK, 3000);
    CGFontTexture_SetField2C(m_abLabelFont, 200);

    m_fUnknown444    = 0.0f;
    m_byUnknown2C1   = 0xFF;
    m_fUnknown44C    = 0.0f;
    m_nUnknown514    = -1;
    m_dwAttachedEffectId = 0;
    m_bHidden        = 0;
    m_abyPendingHit[0] = 0;
    m_abyPendingHit[1] = 0;
    m_abyPendingHit[2] = 0;
    m_byUnknown75C   = 0;
    m_dwUnknown760   = 0;
    m_dwUnknown464   = 0;
    m_byUnknown448   = 0;
    m_byUnknown770   = 1;
    m_byUnknown2C3   = 0;
    m_dwVisualId     = 0;
    m_dwActionFlags  = 0;
    m_dwPendingStateMask = 0;
    m_pCurrentStateSlot  = NULL;
    m_dwUnknown778   = 0;
    m_dwRefreshSkillId = 0;
    m_dwRefreshRequested = 0;
    m_bRefreshPlain  = 0;
    m_bRefreshPending = 0;
    m_nIdleEmoteTimer = rand() % kIdleEmoteRandomMs + kIdleEmoteMinMs;
}

// 0x9D2900; scalar deleting thunk 0x9D2EC0.
CICharactor::~CICharactor()
{
    SpawnPendingHitEffects();
    ClearEffects();
    ClearAttachedEntities();
    // The members tear down in reverse order (byte set, label font, vector, map, set, the two lists,
    // the CClassLink<CICharactor> unlink 0x9C7D30), then ~CIGIDObject.
    CGFontTexture_Destruct(m_abLabelFont);
}

// 0x9D2EE0
CICharactor* CICharactor::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICharactor));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICharactor();
}

// 0x9C73E0
void CICharactor::DestroyObject(CICharactor* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICharactor();
        MemCacheFree(pObject);
    }
}

// 0x9D2AB0 (slot 0)
void* CICharactor::GetClassMetadataAddress()
{
    return &g_CICharactorClassMeta;
}

// 0x9D2AC0 (slot 1)
int CICharactor::GetClassMetadataValue()
{
    return (int)g_CICharactorClassId;
}

// --- CIEntity / CIObject slots -----------------------------------------------------------------------

// 0x9CA260 (slot 5)
void CICharactor::OnTimer(DWORD dwTimerId)
{
    switch (dwTimerId)
    {
    case TIMER_LABEL_FADE:
        KillTimer(dwTimerId);
        CGFontTexture_ClearGlyphs(m_abLabelFont);
        break;
    case TIMER_MOVE_CHECK:
        if (!m_bMovementFrozen)
            m_movement.ValidateDestinationDistance();
        break;
    case TIMER_STATE_RESET:
        KillTimer(dwTimerId);
        TryEnterState(STATE_MOVE, 0);
        break;
    case TIMER_MOVE_STOP:
        TryEnterState(STATE_DEAD, 0);
        m_movement.ClearMovementState();
        break;
    default:
        break;
    }
}

// 0x9D0A30 (slot 8)
void CICharactor::OnDestroy()
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->SetRiderGid(NULL);
    SetRideGid(NULL);
    if (pRider)
        pRider->SetRideGid(NULL);
    SetRiderGid(NULL);
}

// 0x9D1D60 (slot 9)
void CICharactor::Update()
{
    if (this != g_pLocalPlayer)
        UpdateStealthVisibility();

    // Re-read the ground normal after a move (dungeon regions: straight up).
    if (m_bNormalDirty && m_dwUnknown74)
    {
        m_bNormalDirty = 0;
        const D3DXVECTOR3* pNormal;
        if ((short)m_wRegionId >= 0)
        {
            NavPlace place = GetCurrentPlace();
            pNormal = AsNavCell(m_dwUnknown74)->vfptr->GetWorldNormal(AsNavCell(m_dwUnknown74), &place);
        }
        else
        {
            pNormal = &g_vUpNormal;
        }
        SetOrientationTarget(pNormal);
    }
    UpdateOrientation();

    // A requested model refresh (plain, or followed by the skill restart).
    if (m_bRefreshPending == 1 && m_dwRefreshRequested == 1)
    {
        if (m_bRefreshPlain == 1)
        {
            RefreshModel();
        }
        else
        {
            RefreshModel();
            CIDecoSkill_BeginSkill(m_pRefreshSkill, m_dwRefreshSkillId);
        }
        m_bRefreshPending = 0;
        m_bRefreshPlain   = 0;
    }

    if (!m_animSpeedBlend.bDone)
    {
        m_animSpeedBlend.Step(g_fFrameElapsed);
        GetCompoundObj()->SetAnimationSpeed(m_animSpeedBlend.vCurrent);
    }

    // The point-light fade: diffuse = 2 * fade, ambient = fade; off once red has faded out.
    if (m_bPointLightActive)
    {
        m_aLightFade[0].Step(g_fFrameElapsed);
        m_aLightFade[1].Step(g_fFrameElapsed);
        m_aLightFade[2].Step(g_fFrameElapsed);
        float fRed   = m_aLightFade[0].vCurrent;
        float fGreen = m_aLightFade[1].vCurrent;
        float fBlue  = m_aLightFade[2].vCurrent;
        m_pointLight.Ambient.r = fRed;
        m_pointLight.Ambient.g = fGreen;
        m_pointLight.Ambient.b = fBlue;
        m_pointLight.Diffuse.r = fRed * 2.0f;
        m_pointLight.Diffuse.g = fGreen * 2.0f;
        m_pointLight.Diffuse.b = 2.0f * fBlue;
        if (m_aLightFade[0].bDone)
            m_bPointLightActive = 0;
    }

    if (!(m_dwUnknown464 & 1))
    {
        // Idle emote: only while idle (and no pending action delay); otherwise re-armed to 15 s.
        if (!(m_wActiveStates & kIdleStates) || (m_wActiveStates & kNonIdleStates) || m_nActionDelayMs)
        {
            m_nIdleEmoteTimer = kIdleEmoteRetryMs;
        }
        else
        {
            m_nIdleEmoteTimer -= (int)g_dwAnimOwnerCtx;
            if (m_nIdleEmoteTimer <= 0)
            {
                TryEnterState(STATE_IDLE_EMOTE, 0);
                m_nIdleEmoteTimer = rand() % kIdleEmoteRandomMs + kIdleEmoteNextMs;
            }
        }

        if (m_nActionDelayMs > 0)
        {
            m_nActionDelayMs -= (int)g_dwAnimOwnerCtx;
            if (m_nActionDelayMs <= 0)
            {
                m_nActionDelayMs = 0;
                if (m_wActiveStates & (1 << STATE_8))
                {
                    ClearState(STATE_8);
                    TryEnterState(STATE_8, 0);
                }
            }
        }
    }

    if (!GetRideObject())
        m_movement.StepMovement();

    CIObject::Update();

    m_fAnimUpdateParam = 0.0f;
    if (!m_blend22C.bDone)
        m_blend22C.Step(g_fFrameElapsed);

    // The update handler of every active state.
    for (int i = 0; i < kStateCount; ++i)
    {
        if ((m_wActiveStates & (1 << i)) && g_aStateHandlers[i].pfnUpdate)
        {
            m_pCurrentStateSlot = &m_aStateSlot[i];
            (this->*g_aStateHandlers[i].pfnUpdate)();
        }
    }

    UpdateRiderTransform();
    UpdateRideTransform();

    // Tick the attached decorations; delete the finished ones.
    LList<CIEntity*>::Type::iterator it = m_decoList.begin();
    while (it != m_decoList.end())
    {
        CIEntity* pDeco = *it;
        if (SDecoView::From(pDeco)->vfptr->IsRunning(SDecoView::From(pDeco)))
        {
            ++it;
        }
        else
        {
            it = m_decoList.erase(it);
            pDeco->~CIEntity();         // the deleting destructor (slot 2, flags 1)
            MemCacheFree(pDeco);
        }
    }
}

// 0x9D20D0 (slot 10)
void CICharactor::Render()
{
    // Displayed (or the local character / its rider), not a rider drawn on its own, not render-hidden.
    bool bShown = (m_byVisibilityMode != 4 && !IsHidden())
               || this == g_pLocalPlayer || GetRiderObject() == g_pLocalPlayer;
    if (!bShown || (GetRiderObject() && !m_bDrawnByRide) || (m_dwRenderFlags & RENDER_HIDDEN))
        return;

    // The ride draws first, flagged as drawn by its rider.
    CICharactor* pRide = GetRideObject();
    if (pRide)
    {
        pRide->m_bDrawnByRide = 1;
        pRide->Render();
        pRide->m_bDrawnByRide = 0;
    }

    if (g_bCaptureMode && !ShouldRenderInCapture())
        return;

    if (pRide && g_pLocalPlayer == this)
        m_bSkipCullOnce = 1;
    CIObject::Render();

    if (m_bVisible || (g_pLocalPlayer == this && pRide))
    {
        for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
            SDecoView::From(*it)->vfptr->Render(SDecoView::From(*it));
        DrawNameLabels();
    }
}

// 0x9C74F0 (slot 13)
int CICharactor::OnEntityMessage(DWORD dwMessage, DWORD dwParam)
{
    if (dwMessage == kModelInterfaceQuery && m_pAnimation)
        return reinterpret_cast<int>(m_pAnimation->m_pAnim);   // the slot returns the model as an int
    return 0;
}

// 0x9CD390 (slot 14)
void CICharactor::SetModelOption(int nMode)
{
    CIObject::SetModelOption(nMode);
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
        SDecoView::From(*it)->vfptr->SetModelOption(SDecoView::From(*it), nMode);
}

// 0x9CF1B0 (slot 15)
void CICharactor::OnTransformChanged(int nKind, int nParam)
{
    switch (nKind)
    {
    case TRANSFORM_REMOVED:
        ClearEffects();
        if (m_pLodData && (m_pLodData->byFlags & kLodFlagWorldOption))
            g_worldView.vfptr->SetOption(&g_worldView, kWorldOptionModelSfx, 0);
        if (m_pLodData && m_pLodData->pSoundName)
            g_pSoundManager->vfptr->StopLoop(g_pSoundManager, 0, kSoundChannelLoop);
        break;
    case TRANSFORM_ANGLE:
    {
        CICharactor* pRider = GetRiderObject();
        if (pRider)
            pRider->SetAngle(m_fYaw);
    }
        // fall through: the position case also re-reads the ground normal
    case TRANSFORM_POSITION:
        if (m_dwSpawnScalePercents)
            m_bNormalDirty = 1;
        break;
    case TRANSFORM_STATUS:
        DrawStatusBars();
        break;
    default:
        break;
    }
}

// --- CIGIDObject slots -------------------------------------------------------------------------------

// 0x9D11C0 (slot 20)
bool CICharactor::IsVisible()
{
    if (!CIGIDObject::IsVisible() || m_byVisibilityMode == 4 || IsHidden())
        return false;
    CICharactor* pRider = GetRiderObject();
    if (pRider && pRider->IsHidden())
        return false;
    return !g_bCaptureMode || ShouldRenderInCapture();
}

// 0x9C75A0 (slot 21)
int CICharactor::CanDisplay()
{
    return m_byVisibilityMode != 4 && !IsHidden();
}

// 0x9D1220 (slot 22)
void CICharactor::LoadReferenceData(DWORD dwParam)
{
    m_pCharRecord = static_cast<SCharacterRecord*>(m_pRefObj);
    // The main model file = the first AssocFileObj path (checked vector access).
    m_pCharRecord->strModelFile.assign(m_pCharRecord->m_vecAssocFileObj.at(0)->c_str());

    m_pLodData = FindInGlobalIdHashMap(&g_globalIdHashMap, m_dwRefObjId, m_pCharRecord);
    if (m_pLodData && (m_pLodData->byFlags & kLodFlagWorldOption))
        g_worldView.vfptr->SetOption(&g_worldView, kWorldOptionModelSfx, 1);
    if (m_pLodData && m_pLodData->pSoundName)
        g_pSoundManager->vfptr->PlayLoop(g_pSoundManager, m_pLodData->pSoundName->c_str(), kSoundChannelLoop, 1);
    if (m_pLodData)
        m_dwExtraRefData = m_pLodData->dwExtraRefData;
}

// 0x9D1300 (slot 23)
void CICharactor::ReadSpawnPosition(CMsgStreamBuffer* pMsg)
{
    CIGIDObject::ReadSpawnPosition(pMsg);
    DeserializeMovement(&moveDest, pMsg, 1);
    pMsg->ReadBytes(&lifeState, 1);
    pMsg->ReadBytes(&field_273, 1);
    pMsg->ReadBytes(&motionState, 1);
    pMsg->ReadBytes(&m_bySpawnVisibility, 1);
    pMsg->ReadBytes(&walkSpeed, 4);
    pMsg->ReadBytes(&runSpeed, 4);
    pMsg->ReadBytes(&m_fHwanSpeed, 4);
    m_fHwanSpeedRatio = 100.0f / m_fHwanSpeed;

    // The buff list: skill id, a token for skills that carry one, a flag byte for skills that carry
    // one (else 2). The local character also records (skill, token) in its CICPlayer list.
    BYTE byCount;
    pMsg->ReadBytes(&byCount, 1);
    g_nPendingBuffCount = byCount;
    for (int i = 0; i < byCount; ++i)
    {
        pMsg->ReadBytes(&g_adwPendingBuffSkill[i], 4);
        SSkillDataView* pSkill = FindSkillDataOnDemand(&g_GlobalDataManager, g_adwPendingBuffSkill[i]);
        if (pSkill->param.bHasToken)
        {
            pMsg->ReadBytes(&g_adwPendingBuffToken[i], 4);
            if (this == g_pLocalPlayer)
            {
                DWORD dwUnused;
                pMsg->ReadBytes(&dwUnused, 4);
                SLocalPlayerBuffView* pPlayer = reinterpret_cast<SLocalPlayerBuffView*>(g_pLocalPlayer);
                pPlayer->buffTokens.push_back(std::make_pair(g_adwPendingBuffSkill[i], g_adwPendingBuffToken[i]));
            }
        }
        BYTE byFlag;
        if (pSkill->dwHasFlag)
            pMsg->ReadBytes(&byFlag, 1);
        else
            byFlag = 2;
        g_abPendingBuffFlag[i] = (byFlag == 1);
    }

    if (m_strName.empty())
    {
        const LWString* pName = GetTextByAnsiKey(&g_nameTextTable, &m_pCharRecord->strNameStrID);
        m_strName.assign(pName->c_str(), wcslen(pName->c_str()));
    }
}

// 0x9D17E0 (slot 27)
void CICharactor::ApplySpawnPosition()
{
    m_movement.SetSpeed(0, walkSpeed, 1.0f, 1.0f);
    m_movement.SetSpeed(1, runSpeed, 1.0f, 1.0f);

    // Monsters and COS take their scale from the four percent bytes of the record.
    if (IsKindOf(this, &g_CICMonsterClassMeta) || IsKindOf(this, &g_CICCosClassMeta))
    {
        m_dwSpawnScalePercents = m_pCharRecord->adwStat1DC[10];
        float fPercent0 = (float)(BYTE)m_dwSpawnScalePercents / 100.0f;
        float fPercent1 = (float)(BYTE)(m_dwSpawnScalePercents >> 8) / 100.0f;
        float fPercent2 = (float)(BYTE)(m_dwSpawnScalePercents >> 16) / 100.0f;
        float fPercent3 = (float)(BYTE)(m_dwSpawnScalePercents >> 24) / 100.0f;
        SetScaleFactors(fPercent3, fPercent2, fPercent1, fPercent0);
        SetScaleTarget(0);
    }

    // Newly created objects fade in. BUG(CL-1015): no null check of the created entity.
    if (m_byUnknown770)
    {
        CIEntity* pAppear = CEntityManager_CreateEntity(g_pEntityManager, &g_CIDecoAppearClassMeta, NULL);
        SetFadeFromZero(pAppear, m_dwEntityId, kSpawnFadeSeconds);
    }

    CIGIDObject::ApplySpawnPosition();

    SNavPosition spawn;
    spawn.fAngle          = 0.0f;   // not set by the original (stack residue)
    spawn.place.w0A       = 0;      // not set by the original (stack residue)
    spawn.place.dw00      = 0;
    spawn.place.dw04      = 0;
    spawn.place.wRegionID = m_wSpawnRegionId;
    spawn.place.x         = m_vSpawnPos.x;
    spawn.place.y         = m_vSpawnPos.y;
    spawn.place.z         = m_vSpawnPos.z;
    m_movement.ApplyMovementPacket(&spawn);
    SetAngle(m_fSpawnAngle);
    m_movement.bRun = moveDest.runFlag;
    ApplyMovementState();
    CreatePendingSkillEffects();

    if (g_pLocalPlayer)
    {
        CQuestManager* pQuests = CICPlayer_GetQuestManager(g_pLocalPlayer);
        if (CQuestManager_FindActiveQuest(pQuests, m_dwGID))
            UpdateStateEffect(1);
    }

    SetVisibilityMode(m_bySpawnVisibility, 1, 0);

    if (!m_strName.empty())
    {
        if (IsKindOf(this, &g_CICNPCClassMeta))
            CGFontTexture_SetAllColorSlots(m_abNameFont, kNpcNameColor);
        SetName(&m_strName, 1);
    }

    // The model's spawn effect. BUG(CL-1016): no null check of m_pLodData.
    DWORD dwEffectId = m_pLodData->dwSpawnEffectId;
    if (dwEffectId)
    {
        CIEntity* pDeco = g_pfnCreateSkillDeco();
        StartSkillActionById(pDeco, 0, this, dwEffectId, 1, 0, 0);
        AddAttachedEntity(pDeco);
    }
}

// 0x9C7780 (slot 28)
void CICharactor::UpdateModelHeight()
{
    m_fModelHeight = GetScaledHeight() * kModelHeightUnit;
}

// 0x9CBB90 (slot 29)
void CICharactor::SetName(const LWString* pName, int bRebuild)
{
    m_strName.assign(*pName, 0, LWString::npos);
    if (!bRebuild)
        return;

    LWString strLabel;
    if (!m_strName.empty())
    {
        if (IsKindOf(this, &g_CICUserClassMeta))
        {
            // Every user kind but the default one gets a "*" mark.
            if (GetObjectKind() != KIND_DEFAULT)
                strLabel.assign(L"*" + m_strName, 0, LWString::npos);
            else
                strLabel.assign(m_strName, 0, LWString::npos);
        }
        else if (IsKindOf(this, &g_CICMonsterClassMeta)
                 && reinterpret_cast<SCharactorView*>(this)->byMonsterRarity == kRankPrefixRarity)
        {
            strLabel.assign(TextTable_GetText(&g_nameTextTable, g_szMonsterRankTextKey)->c_str());
            LWString strPrefix = strLabel + L" ";
            strLabel.assign(strPrefix + m_strName, 0, LWString::npos);
        }
        else if (IsKindOf(this, &g_CICCosClassMeta))
        {
            strLabel.assign(L"< " + m_strName + L" >", 0, LWString::npos);
        }
        else
        {
            strLabel.assign(m_strName, 0, LWString::npos);
        }
    }
    CGFontTexture_SetTextWithDefaultFont(m_abNameFont, &strLabel);
}

// 0x9C74A0 (slot 31)
DWORD CICharactor::GetRefObjId()
{
    if (m_dwOverrideRefObjId)
        return m_dwOverrideRefObjId;
    return m_dwRefObjId;
}

// --- new slots ---------------------------------------------------------------------------------------

// 0x9C7620 (slot 33)
float CICharactor::IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir)
{
    if (!IsVisible())
        return -1.0f;
    ICompoundObj* pModel = GetCompoundObj();
    if (!pModel)
        return -1.0f;
    return (float)RayBoundingBoxDistance(pOrigin, pDir, &m_bounds, pModel->GetTransform());
}

// 0x9D15A0 (slot 34)
void CICharactor::ReadCustomData(CMsgStreamBuffer* pMsg)
{
    enum { CUSTOM_NAME = 0x01, CUSTOM_FLAGS = 0x02, CUSTOM_EXTRA = 0x04 };
    enum { EXTRA_HEALTH = 1, EXTRA_MODEL = 2 };

    pMsg->ReadBytes(&m_byUnknown4FC, 1);

    if (m_byUnknown4FC & CUSTOM_NAME)
    {
        LString strName;
        MsgStream_ReadStringW16(pMsg, &strName);
        MultiToWide(strName.c_str(), &m_strName);
        if (!m_strName.empty() && IsKindOf(this, &g_CICNPCClassMeta))
            CGFontTexture_SetAllColorSlots(m_abNameFont, kNpcNameColor);
    }

    if (m_byUnknown4FC & CUSTOM_FLAGS)
    {
        BYTE byCount;
        pMsg->ReadBytes(&byCount, 1);
        for (BYTE n = byCount; n; --n)
        {
            BYTE byFlag;
            pMsg->ReadBytes(&byFlag, 1);
            m_customFlags.insert(byFlag);
        }
    }

    if (m_byUnknown4FC & CUSTOM_EXTRA)
    {
        BYTE  byKind  = 0;
        DWORD dwValue = 0;
        pMsg->ReadBytes(&byKind, 1);
        pMsg->ReadBytes(&dwValue, 4);
        if (byKind == EXTRA_HEALTH)
        {
            SetHealth(dwValue);
        }
        else if (byKind == EXTRA_MODEL)
        {
            // Values 5 / 6 pick the 2nd / 3rd AssocFileObj model, anything else the first.
            if (dwValue == 5)
                m_dwUnknown778 = 1;
            else if (dwValue == 6)
                m_dwUnknown778 = 2;
            else
                m_dwUnknown778 = 0;
            m_pCharRecord->strModelFile.assign(m_pCharRecord->m_vecAssocFileObj.at(m_dwUnknown778)->c_str());
        }
        else
        {
            if (!BSAssertDialog(1540, s_szCharactorFile, "Not Defined NPC_CUSTOM_FLAG_EXTRA Recv!!"))
                __debugbreak();
        }
    }
}

// 0x52EA00 (slot 35)
void CICharactor::ReservedSlot35(void* pParam)
{
}

// 0x9C74D0 (slot 36)
SObjectDefinition* CICharactor::GetEffectiveReferenceData()
{
    if (m_dwOverrideRefObjId)
        return g_GlobalDataManager.FindObjectRecordById(m_dwOverrideRefObjId);
    return m_pCharRecord;
}

// 0x9CF530 (slot 37)
void CICharactor::SetWorldPosition(const NavPlace* pPlace)
{
    // Tint the model with the terrain light of the new place (0.6 off the outdoor cells). No null
    // check of the model (exact).
    float fLight = (float)QueryRegionRenderFactor(g_pTerrainLightInfo, pPlace->wRegionID, &pPlace->pos);
    SNavCellView* pCell = AsNavCell(m_dwUnknown74);
    float fFactor = (pCell && pCell->vfptr->Slot02(pCell)) ? fLight : kNoLightFactor;
    GetCompoundObj()->SetColorComponents(fFactor, fFactor, fFactor);

    m_dwUnknown74 = pPlace->dw00;
    m_dwUnknown78 = pPlace->dw04;
    m_wRegionId   = pPlace->wRegionID;
    m_wPad7E      = pPlace->w0A;
    m_vLocalPos   = D3DXVECTOR3(pPlace->x, pPlace->y, pPlace->z);
    UpdateWorldPosition(1);

    CICharactor* pRider = GetRiderObject();
    if (pRider)
    {
        pRider->SetWorldPosition(pPlace);
        pRider->m_movement.destPos = m_movement.destPos;
    }
}

// 0x52EA10 (slot 39)
DWORD CICharactor::SetMaxHealth(DWORD dwMaxHealth)
{
    m_dwMaxHealth = dwMaxHealth;
    return dwMaxHealth;
}

// 0x52EA20 (slot 40)
DWORD CICharactor::SetMaxMana(DWORD dwMaxMana)
{
    m_dwMaxMana = dwMaxMana;
    return dwMaxMana;
}

// 0x9C9C80 (slot 41)
bool CICharactor::IsFriendly()
{
    if (!IsKindOf(this, &g_CICUserClassMeta) && !IsRecordType_1_2_3_2(m_pCharRecord))
        return false;
    if (g_charDependentDataView.strLocalName == m_strName)
        return true;
    return GetObjectKind() == KIND_DEFAULT || g_pLocalPlayer->GetObjectKind() == KIND_DEFAULT;
}

// 0x9D02C0 (slot 42)
bool CICharactor::CanAttack(int nUnused)
{
    if (!IsKindOf(this, &g_CICUserClassMeta) && !IsRecordType_1_2_3_2(m_pCharRecord)
        && !IsTypeId_1_2_3_3(m_pCharRecord))
        return false;

    // Never attack the local character itself.
    if (g_charDependentDataView.strLocalName == m_strName)
        return true;

    BYTE byLocalKind = g_pLocalPlayer->GetObjectKind();
    if (byLocalKind == 1 || g_pLocalPlayer->GetObjectKind() == 3)
    {
        if (GetObjectKind() == 2)
            return true;
        if (IsExactKindOf(this, &g_CICUserClassMeta) && (GetObjectKind() == 1 || GetObjectKind() == 3))
            return false;
    }
    if ((GetObjectKind() == 1 || GetObjectKind() == 3) && g_pLocalPlayer->GetObjectKind() == 2)
        return true;
    if (IsExactKindOf(this, &g_CICUserClassMeta) && g_pLocalPlayer->GetObjectKind() == 2
        && GetObjectKind() == 2)
        return false;
    if (m_byUnknown50C != 1 && m_byUnknown50C != 2)
        return false;
    if (!IsExactKindOf(this, &g_CICUserClassMeta))
        return true;

    // Users: not when both carry the war relation bits; not a member of a guild at war with ours.
    BYTE byLocalRelation = CICUser_GetCombatRelationFlags(g_pLocalPlayer);
    if (byLocalRelation & CICUser_GetCombatRelationFlags(this) & kGuildWarRelation)
        return false;
    SGuildView* pGuild = reinterpret_cast<SUserView*>(this)->pGuild;
    if (!pGuild)
        return true;
    LWString strLocalGuild = g_charDependentDataView.strLocalGuildName;
    if (!strLocalGuild.empty() && CheckWStringWithContext(&strLocalGuild, &pGuild->strName)
        && g_guildWarMap.find(pGuild->dwGuildId) != g_guildWarMap.end())
        return false;
    return true;
}

// 0x9C7A60 (slot 43)
BYTE CICharactor::GetObjectKind()
{
    return m_byObjectKind;
}

// 0x9C7A50 (slot 44)
BYTE CICharactor::SetObjectKind(BYTE byKind)
{
    m_byObjectKind = byKind;
    return byKind;
}

// 0x9CFA00 (slot 45)
void CICharactor::SetAnimation(LString* pName, int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags,
                               float fBlend, float fRange)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->PlayNamedAnimationWithFallback(pName, nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
    if (pRider)
        pRider->m_pAnimation->PlayNamedAnimationWithFallback(&g_strRiderAnimation, nIndex, dwMode, dwParam5,
                                                            dwFlags, fBlend, fRange);
    m_pAnimation->PlayNamedAnimationWithFallback(pName, nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
}

// 0x9CFAC0 (slot 46)
void CICharactor::SetAnimationState(LString* pName, int nIndex, DWORD dwParam)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->SetAnimationOnHandle(pName, nIndex, dwParam, 0);
    if (pRider)
        pRider->m_pAnimation->SetAnimationOnHandle(&g_strRiderAnimation, nIndex, dwParam, 0);
    m_pAnimation->SetAnimationOnHandle(pName, nIndex, dwParam, 0);
}

// 0x9CFB40 (slot 47)
void CICharactor::PlayAnimation(int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags, float fBlend,
                                float fRange)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->PlayDefaultAnimation(nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
    if (pRider && !IsKindOf(pRider, &g_CICUserClassMeta))
        pRider->m_pAnimation->PlayDefaultAnimation(nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
    m_pAnimation->PlayDefaultAnimation(nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
}

// 0x9CFC10 (slot 48)
void CICharactor::SetAnimationOption(int nIndex, DWORD dwParam)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->FindDefaultAnimation(nIndex, dwParam);
    if (pRider && !IsKindOf(pRider, &g_CICUserClassMeta))
        pRider->m_pAnimation->FindDefaultAnimation(nIndex, dwParam);
    m_pAnimation->FindDefaultAnimation(nIndex, dwParam);
}

// 0x9CFC80 (slot 49)
void CICharactor::SetAnimationSpeed(int nIndex, float fWeight)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->SetDefaultAnimationSpeed(nIndex, fWeight);
    if (pRider)
        pRider->m_pAnimation->SetDefaultAnimationSpeed(nIndex, fWeight);
    m_pAnimation->SetDefaultAnimationSpeed(nIndex, fWeight);
}

// 0x9CFCF0 (slot 50)
void CICharactor::ResetAnimation()
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->GetCompoundObj()->QueueFilteredStopCommand(-1, 1);
    if (pRider)
        pRider->GetCompoundObj()->QueueFilteredStopCommand(-1, 1);
    GetCompoundObj()->QueueFilteredStopCommand(-1, 1);
}

// 0x52EA30 (slot 51)
int CICharactor::HandleEvent()
{
    return 0;
}

// 0x9CA510 (slot 52)
void CICharactor::ResetReferenceData()
{
    m_dwUnknown450       = 100;
    m_dwUnknown454       = 100;
    moveDest.runFlag     = 1;
    moveDest.moveDestMode = 1;
    m_bySpawnVisibility  = 0;
    motionState          = 0;
    LoadReferenceModel(1);

    // The original builds an empty message buffer here that nothing reads (destroyed at the end).
    CMsgStreamBuffer msgUnused;
    m_pCharRecord = static_cast<SCharacterRecord*>(m_pRefObj);
    m_pLodData = FindInGlobalIdHashMap(&g_globalIdHashMap, m_dwRefObjId, m_pCharRecord);
    if (m_pLodData && (m_pLodData->byFlags & kLodFlagWorldOption))
        g_worldView.vfptr->SetOption(&g_worldView, kWorldOptionModelSfx, 1);
    if (m_pLodData)
        m_dwExtraRefData = m_pLodData->dwExtraRefData;
    ApplySpawnPosition();   // slot 27
}

// 0x52EA40 (slot 53)
void CICharactor::ReservedSlot53(void* pParam)
{
}

// Slot 54 (see the header).
void CICharactor::OnPendingStateLeft(DWORD dwStateBit)
{
}

// 0x9CB980 (CAnimationCallback slot 0)
int CICharactor::OnAnimationEvent(int nKind, int nParam, int nExtra)
{
    enum { EVENT_SOUND = 0, EVENT_LIGHT_ON = 5, EVENT_LIGHT_OFF = 6 };

    if (nKind == EVENT_SOUND)
    {
        // nParam: the narrow sound name (LString*).
        const LString* pSound = reinterpret_cast<const LString*>(nParam);
        LString strSound(pSound->c_str());
        LWString strWide = MultiToLWString(strSound);
        g_pSoundManager->vfptr->PlayEventSound(g_pSoundManager, strWide.c_str(), this, 0);
        return 0;
    }
    if (nKind == EVENT_LIGHT_ON)
    {
        if (!m_bPointLightActive)
            return 0;
        SModelRendererView* pRenderer = GetModelRenderer();
        pRenderer->vfptr->SetDynamicLight(pRenderer, &m_pointLight);
        return 1;
    }
    if (nKind == EVENT_LIGHT_OFF)
    {
        if (!m_bPointLightActive)
            return 0;
        SModelRendererView* pRenderer = GetModelRenderer();
        pRenderer->vfptr->SetDynamicLight(pRenderer, NULL);
        return 1;
    }

    // Everything else goes to the animation-event handlers of the active states (only events 1, 2
    // and 100 reach them).
    for (int i = 0; i < kStateCount; ++i)
    {
        if ((m_wActiveStates & (1 << i)) && g_aStateHandlers[i].pfnAnimEvent)
        {
            m_pCurrentStateSlot = &m_aStateSlot[i];
            if (nKind == 1 || nKind == 2 || nKind == 100)
                (this->*g_aStateHandlers[i].pfnAnimEvent)(0, nKind, nParam, nExtra);
        }
    }
    return 0;
}

// --- non-virtual members ported here -------------------------------------------------------------------

// 0x9C76D0
void CICharactor::ClearStatesByMask(WORD wMask)
{
    for (int i = 0; i < kStateCount; ++i)
    {
        WORD wBit = (WORD)(1 << i);
        if (m_wActiveStates & wBit & wMask)
        {
            m_wActiveStates ^= wBit;
            LeaveState((BYTE)i);
        }
    }
}

// 0x9C7670
void CICharactor::LeaveState(BYTE nState)
{
    m_pCurrentStateSlot = &m_aStateSlot[nState];
    if (!g_aStateHandlers[nState].pfnLeave)
        return;
    (this->*g_aStateHandlers[nState].pfnLeave)();
    WORD wBit = (WORD)(1 << nState);
    if (m_dwPendingStateMask && (wBit & (WORD)m_dwPendingStateMask))
        OnPendingStateLeft(wBit);   // slot 54
}

// 0x9CA320
void CICharactor::ApplyMovementState()
{
    if (!m_bMovementFrozen && (motionState == kMotionWalk || motionState == kMotionRun))
    {
        if (moveDest.moveDestMode == 1)
        {
            D3DXVECTOR3 vDest((float)moveDest.destX, (float)moveDest.destY, (float)moveDest.destZ);
            m_movement.BeginMoveToPosition(moveDest.destRegion, &vDest);
        }
        else if (moveDest.moveDestMode == 0)
        {
            m_movement.BeginMoveWithHeading(m_wSpawnRegionId, &m_vSpawnPos, m_fSpawnAngle);
        }
    }

    if (lifeState == kLifeDead)
    {
        TryEnterState(STATE_DEAD, 0);
        return;
    }
    TryEnterState(STATE_STAND, 0);
    if (m_byStance == kStanceStall)
    {
        TryEnterState(STATE_STALL, 0);
        CICUser_SetStallOpen(this, 1);
    }
    else if (motionState == kMotionSit)
    {
        TryEnterState(STATE_SIT, 0);
    }
    else
    {
        TryEnterState(STATE_MOVE, 0);
        if (m_movement.bMoving)
            TryEnterState(STATE_MOVING, 0);
    }
}

// 0x9C7740. No null check of m_pLodData (exact; see BUG(CL-1011)).
float CICharactor::GetScaledHeight()
{
    return m_pLodData->fHeight * m_fScale;
}

// 0x9C75C0
DWORD CICharactor::GetReferenceHeight()
{
    if (!m_pCharRecord)
        return 0;
    return m_pCharRecord->dwBCRadius;
}

// 0x9C7580
BYTE CICharactor::IsHidden()
{
    if (m_dwRenderFlags & RENDER_HIDDEN)
        return 1;
    return m_bHidden;
}

// 0x9CE910
CICharactor* CICharactor::GetRiderObject()
{
    if (!m_dwRiderEntityId)
        return NULL;
    return static_cast<CICharactor*>(FindMappedValueById(g_pEntityManager, m_dwRiderEntityId));
}

// 0x9CE930
CICharactor* CICharactor::GetRideObject()
{
    if (!m_dwRideEntityId)
        return NULL;
    return static_cast<CICharactor*>(FindMappedValueById(g_pEntityManager, m_dwRideEntityId));
}

// 0x9C87B0
void CICharactor::SetRiderGid(CIEntity* pRider)
{
    m_dwRiderEntityId = pRider ? pRider->m_dwEntityId : 0;
}

// 0x9C87E0
void CICharactor::SetRideGid(CIEntity* pRide)
{
    if (pRide)
    {
        m_dwRideEntityId = pRide->m_dwEntityId;
    }
    else
    {
        m_dwRideEntityId = 0;
        m_dwUnknown2A4   = 0;
    }
}

// 0x9C93E0
void CICharactor::SetOrientationTarget(const D3DXVECTOR3* pNormal)
{
    m_bNormalPending = 1;
    m_normalBlend.SetTarget(*pNormal);
}

// 0x9C9350
void CICharactor::SetScaleTarget(int nPreset)
{
    m_scaleBlend.SetTarget(m_avScalePreset[nPreset]);
}

// 0x9C78F0
void CICharactor::SetScaleFactors(float fX0, float fY0, float fX1, float fY1)
{
    m_avScalePreset[0].x = fX0;
    m_avScalePreset[0].y = fY0;
    m_avScalePreset[1].x = fX1;
    m_avScalePreset[1].y = fY1;
}

// 0x9D0560
int CICharactor::ShouldRenderInCapture()
{
    if (IsExactKindOf(this, &g_CICUserClassMeta))
        return 0;
    if (IsKindOf(this, &g_CICNonuserClassMeta))
    {
        if (IsKindOf(this, &g_CICCosClassMeta))
        {
            if (g_pLocalPlayer && g_pLocalPlayer->GetRideObject() != this)
                return 0;
        }
        else if (!IsKindOf(this, &g_CICATStructClassMeta) && !IsKindOf(this, &g_CICNPCClassMeta))
        {
            return 0;
        }
    }
    return 1;
}

// The current place as a NavPlace record (CIObject +0x74..+0x8B; the original passes their address).
NavPlace CICharactor::GetCurrentPlace() const
{
    NavPlace place;
    place.dw00      = m_dwUnknown74;
    place.dw04      = m_dwUnknown78;
    place.wRegionID = m_wRegionId;
    place.w0A       = m_wPad7E;
    place.x         = m_vLocalPos.x;
    place.y         = m_vLocalPos.y;
    place.z         = m_vLocalPos.z;
    return place;
}
