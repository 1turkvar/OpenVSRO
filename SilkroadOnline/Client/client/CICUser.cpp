#include "CICUser.h"
#include <new>                                  // placement new
#include <d3d9.h>                               // IDirect3DDevice9 (the render device)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // MultiToWide, MultiToLWString
#include "CCObjAnimation.h"                     // m_pAnimation / m_pStallModel
#include "ICompoundObj.h"                       // the engine model (transform, afterimages)
#include "CCOSDataMgr.h"                        // the local character's pets (SetStallOpen)
#include "CNGFontCharManager.h"                 // SNGFontVertex (the screen-space vertex)
#include "CBufRender.h"                         // g_pGfxDevice_1112428 (the render-state wrapper)
#include "Data/RefShopLookups.h"                // g_GlobalDataManager, SItemDataView
#include "Data/SObjectDefinition.h"             // GetEffectiveReferenceData()->byCountry
#include "SGuildView.h"
#include "SCharDependentDataView.h"
#include "SCICPlayerView.h"
#include "SDecoSkillView.h"
#include "SSkillRowView.h"
#include "SGameOptionsView.h"
#include "SDisplayConfigView.h"
#include "SWorldView.h"
#include "SCameraView.h"
#include "SRenderContextView.h"
#include "SFontTextureView.h"
#include "SScreenVertexBufferView.h"
#include "SEquipCooldownWndView.h"
#include "SGInterfaceView.h"

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class records (each class's slot 0 returns its record) and CICUser's class id.
extern BYTE  g_CICUserClassMeta;         // 0x00EF1BC0  (slot 0, 0x9DC100)
extern DWORD g_CICUserClassId;           // 0x00EF1BCC  (slot 1, 0x9DC110)
extern BYTE  g_CICPlayerClassMeta;       // 0x00EF1B44  CICPlayer (the local character's class)

// The local character, its GID, the capture mode and the two siege filters of the game options menu.
extern CICharactor* g_pLocalPlayer;      // 0x00EEF5EC
extern DWORD g_dwLocalPlayerGID;         // 0x00EEF5E8
extern BYTE  g_bCaptureMode;             // 0x00EEF5F4  only some characters are drawn while set
extern BYTE  g_bHideSiegeAllies;         // 0x00EEF5F6  no users of relation 201 / 203 are drawn
extern BYTE  g_bHideSiegeEnemies;        // 0x00EEF5F7  no users of relation 202 / 204 are drawn

extern SGameOptionsView   g_gameOptions;         // 0x00EED3C3 (inlined accessor 0x4F9D00)
extern SWorldView         g_worldView;           // 0x01101950 (inlined accessor 0x9EDD60)
extern SRenderContextView g_renderContextView;   // 0x01112FB0
extern SCameraView*       g_pCamera;             // 0x0110F7EC
extern SGInterfaceView*   g_pCGInterface;        // 0x0110F80C

// The guilds the local guild is at war with (map at 0x00EEDC04).
extern LMap<DWORD, DWORD>::Type g_guildWarMap;   // 0x00EEDC04

// The guild manager (CGuildManager, unported) that shares the guild records.
class CGuildManager;
extern CGuildManager g_guildManager;             // 0x00EEEF70

// The interface windows by id (CInterfaceResource, unported).
extern BYTE g_interfaceResource;                 // 0x0115DD40

// The global-id hash map (instance 0x0110AF80, unported): the skill rows by id.
struct SGlobalIdHashMapView;
extern SGlobalIdHashMapView g_globalIdHashMap;   // 0x0110AF80

// The text tables (unported): the name table.
extern char g_nameTextTable;                     // 0x00EEDE90

// The default animation-set name (entry 0 of the runtime LString table).
extern LString g_strDefaultAnimName;             // 0x00EC6280

// The 12 common icon textures (operator new 0x30 at 0x0110AB38): 0..2 the job icons (object kinds
// 1..3), 4 the name flag, 6..11 the siege authority icons.
extern IDirect3DBaseTexture9** g_ppCommonIconTextures;   // 0x0110AB38
// The icon of each siege fortress, by fortress id (map at 0x0110AF70; operator[] 0x9DE9B0).
extern LMap<DWORD, IDirect3DBaseTexture9*>::Type g_fortressIconTextures;   // 0x0110AF70

// The device texture / stage-state / FVF caches and frame statistics of the render-state wrapper.
extern IDirect3DBaseTexture9* g_pCurTexStage0;          // 0x01112830
extern int                    g_bTexBindCacheEnabled;   // 0x01112E48
extern DWORD                  g_tssColorOp_1112854;     // 0x01112854  stage 0 D3DTSS_COLOROP
extern DWORD                  g_tssColorArg1_1112858;   // 0x01112858  stage 0 D3DTSS_COLORARG1
extern DWORD                  g_dwCurFVF_111282C;       // 0x0111282C  the FVF set last
extern int                    g_bDeferStates_1112E58;   // 0x01112E58  nonzero: the FVF is applied later
extern int                    g_nTrianglesDrawn;        // 0x01112E50
extern int                    g_nDrawCalls;             // 0x01112E54

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
extern BYTE (__thiscall* IsKindOf)(CObj* pObject, const void* pClassMeta);                      // 0xB94B90
extern BYTE (__thiscall* IsExactKindOf)(CObj* pObject, const void* pClassMeta);                 // 0xB94B70
// CCObjCharacter (unported; the model of a user is one; receiver = m_pAnimation).
extern CCObjAnimation* (__thiscall* CCObjCharacter_Construct)(void* pMemory, CICharactor* pOwner); // 0xA61C90
extern void  (__thiscall* CCObjCharacter_SetBodyShape)(CCObjAnimation* pModel, BYTE byShape, int nZero); // 0xA5B960
extern DWORD (__thiscall* CCObjCharacter_GetEquipmentResourceId)(CCObjAnimation* pModel, int nSlot); // 0xA5BB50
extern void  (__thiscall* CCObjCharacter_SetEquipVisual)(CCObjAnimation* pModel, int nSlot, DWORD dwItemId,
                                                         int nPlus, int nZero);                 // 0xA61010
extern void  (__thiscall* CCObjCharacter_ApplyItemVisualChange)(CCObjAnimation* pModel, DWORD dwItemId); // 0xA60EF0
extern void  (__thiscall* CCObjCharacter_RemoveItemVisuals)(CCObjAnimation* pModel, DWORD dwItemId);  // 0xA60470
extern void  (__thiscall* CCObjCharacter_ResetEquipment)(CCObjAnimation* pModel);               // 0xA5FA50
extern int   (__thiscall* CCObjCharacter_GetEquipVisualItem)(CCObjAnimation* pModel, int nSlot); // 0xA5BBD0
extern BOOL  (__thiscall* CCObjCharacter_HasSelectedAttachment)(CCObjAnimation* pModel);        // 0xA5B9D0
extern void  (__thiscall* CCObjCharacter_SetSelectedAttachment)(CCObjAnimation* pModel, int nAttachment); // 0xA60F90
// CICPlayer members (unported; receiver = the local character).
extern BYTE  (__thiscall* CICPlayer_QuerySiegeFortress)(CICharactor* pPlayer);                  // 0x9D68F0
extern void  (__thiscall* CICPlayer_RefreshAllUserObjects)(CICharactor* pPlayer, int nOne);     // 0x9D5C10
extern void  (__thiscall* CICPlayer_NoOpWStringArg)(CICharactor* pPlayer, LWString strText);    // 0x9D6880
// CGuildManager members (unported; receiver = g_guildManager).
extern SGuildView* (__thiscall* CGuildManager_AcquireGuild)(CGuildManager* pMgr, const LWString* pName,
                                                            DWORD dwGuildId);                   // 0x9A4F40
extern void (__thiscall* CGuildManager_UpdateGuildEmblems)(CGuildManager* pMgr, const LWString* pName, DWORD dwGuildId,
                                                           DWORD dwCrestRevision, DWORD dwUnionId,
                                                           DWORD dwUnionCrestRevision);         // 0x9A4780
extern void (__thiscall* CGuildManager_ReleaseGuild)(CGuildManager* pMgr, SGuildView* pGuild);  // 0x9A4650
// CGlobalDataManager members (unported).
extern BYTE  (__thiscall* CGlobalDataManager_GetFlagBit0At1460)(CGlobalDataManager* pMgr, BYTE byFortress); // 0x939A60
extern DWORD (__thiscall* CGlobalDataManager_FindKeyByWStringAt1448)(CGlobalDataManager* pMgr, LWString strName); // 0x93A610
// CCharacterDependentData members (unported; receiver = g_charDependentDataView).
extern int  (__thiscall* CCharacterDependentData_GetGuildRelationshipCode)(SCharDependentDataView* pData, DWORD dwGuildId); // 0x998280
extern BYTE (__thiscall* CCharacterDependentData_ContainsKeyAt772)(SCharDependentDataView* pData, DWORD dwGuildId);  // 0x998230
extern BYTE (__thiscall* CCharacterDependentData_HasPartyMemberNamed)(SCharDependentDataView* pData, const LWString* pName); // 0x992940
extern BYTE (__thiscall* CCharacterDependentData_IsHostileGuildName)(SCharDependentDataView* pData, const LWString* pName);  // 0x992A90
extern void (__thiscall* CCharacterDependentData_CollectPartyObjects)(SCharDependentDataView* pData,
                                                                      LVector<CIGIDObject*>::Type* pOut); // 0x998F70
// CMsgStreamBuffer: read a WORD-length-prefixed narrow string (not yet a declared member).
extern void (__thiscall* MsgStream_ReadStringW16)(CMsgStreamBuffer* pMsg, LString* pOut);      // 0x4F7A70
// Guild-name test (free, cdecl).
extern bool (__cdecl* CheckWStringWithContext)(const LWString* pName, const LWString* pOther);  // 0x4E9530
// The interface window nId (CInterfaceResource::GetInterface; receiver = g_interfaceResource).
extern void* (__thiscall* CInterfaceResource_GetInterface)(void* pResource, int nId);          // 0x469020
// The skill decoration factory (data-section function pointer), the skill action starters on it.
extern CIEntity* (__cdecl* g_pfnCreateSkillDeco)();                                             // 0x110A820
extern void (__thiscall* StartSkillActionById)(CIEntity* pDeco, DWORD dwToken, CICharactor* pChar,
                                               DWORD dwEffectId, int nArg3, int nArg4, int nArg5); // 0xA54020
extern void (__thiscall* BeginSkillAction)(CIEntity* pDeco, DWORD dwToken, CIGIDObject* pTarget, DWORD dwEffectId,
                                           int nZero, CMsgStreamBuffer* pParams, int nZero2);   // 0xA54F00
// The id of a code name (free; pFound is an optional out-pointer, passed NULL).
extern int ResolveNameToId(const wchar_t* pszName, int* pFound);                                // 0xA950A0
// The skill row of an id, logging a miss (free; receiver = the global-id hash map).
extern const SSkillRowView* (__thiscall* FindInGlobalIdHashMapOrLog)(SGlobalIdHashMapView* pMap, int nId); // 0xA95DC0
// The text table lookups (free; receiver = the table).
extern const LWString* (__thiscall* TextTable_GetText)(void* pTable, const wchar_t* pszKey);    // 0x8C9C30
extern LWString* (__thiscall* WStringFromQuotedLine)(void* pTable, LWString* pOut, const wchar_t* pszSource); // 0x8C7110
// The current display configuration record (free).
extern SDisplayConfigView* GetCurrentDisplayConfig();                                           // 0x4F9CD0
// The record type predicates (free; receiver = the item record / its type word).
extern BOOL (__thiscall* IsShieldItemTypeId)(const WORD* pTypeId);                              // 0x56FAB0
extern BYTE (__thiscall* IsTypeId_3_1_7_Tier123)(const SItemDataView* pItem);                   // 0x666E60
extern BYTE (__thiscall* IsTypeId_3_1_7_1)(const SItemDataView* pItem);                         // 0x9C8440
extern BYTE (__thiscall* IsTypeId_3_1_7_2)(const SItemDataView* pItem);                         // 0x9C8480
// A filled screen rectangle (free, cdecl).
extern void DrawScreenFilledRect(int nLeft, int nTop, int nRight, int nBottom, DWORD dwColor);  // 0x842230
// The cached render-state getter / setter and the deferred-state flush of the device wrapper.
extern int (__thiscall* CachedRenderStateSet)(void* pWrapper, int nState, int nValue);           // 0x471360
extern int (__thiscall* CachedRenderStateGet)(void* pWrapper, int nState, DWORD* pValue);        // 0x478500
extern int (__thiscall* FlushRenderStates)(void* pWrapper);                                      // 0x4700A0
// CGFontTexture (unported; receiver = the font texture).
extern void (__thiscall* CGFontTexture_BuildBackgroundVertices)(void* font, const D3DXVECTOR3* pScreen,
                                                                SNGFontVertex* pOut);           // 0x8B2D30
extern void (__thiscall* CGFontTexture_SetTextWithDefaultFont)(void* font, const LWString* pText); // 0x8B3BD0
extern void (__thiscall* CGFontTexture_RenderBackground)(void* font, const D3DXVECTOR3* pScreen, int nAlpha); // 0x8B4D90
extern void (__thiscall* CGFontTexture_SetAllColorSlots)(void* font, DWORD dwColor);            // 0x8B2B70

// --- statics of ICUser.cpp ------------------------------------------------------------------------------
int   CICUser::s_nRenderCount     = 0;   // 0x00EF1BBC
BYTE  CICUser::s_bySpawnHwanLevel = 0;   // 0x00EF1BB8
BYTE  CICUser::s_bySpawnNameFlags = 0;   // 0x00EF1BB9
BYTE  CICUser::s_byCooldownTenths = 0;   // 0x00EF1C00
float CICUser::s_fCooldownShrink  = 0;   // 0x00EF1C04

namespace
{
    const DWORD  kCCObjCharacterSize    = 0x1A4;          // operator new of the user model
    const float  kModelHeightDefault    = 20.0f;          // the height blend starts here
    const WORD   kPendingStateMask      = CICUser::STATE_BIT_WEAPON_AURA | CICUser::STATE_BIT_SWORD_CHAIN
                                          | CICUser::STATE_BIT_8000;   // 0xA200 (inline 0x9C7B60)
    const BYTE   kNoTeam                = 0xFF;
    const BYTE   kVisibilityTranslucent = 4;
    const BYTE   kVisibilityStealthA    = 6;
    const BYTE   kVisibilityStealthB    = 7;
    const BYTE   kStanceStall           = 4;              // CICharactor::m_byStance of an open stall
    const int    kStateStand            = 3;
    const int    kStateStall            = 15;
    const int    kEquipSlotJobSuit      = 8;
    const int    kEquipSlotWeaponVisual = 6;
    const int    kCosStallAnimation     = 80;             // HasAnimation index of the pet stall pose
    const DWORD  kStallLabelColor       = 0xFFFEB5FF;
    const DWORD  kPlayerGuildLabelColor = 0xFFFEAD2E;
    const DWORD  kCooldownBarColor      = 0xFFFFEE1F;
    const DWORD  kHwanEffectPlain       = 0x80000000;     // the Hwan effect without a Hwan mode
    const DWORD  kEffectHostile         = 0x8000001E;
    const DWORD  kEffectGuildWar        = 0x80000028;
    const DWORD  kEffectWeaponAura      = 0x8000002A;     // + 1 while walking
    const DWORD  kEffectPvpCapeFirst    = 0x8000002C;     // + cape - 1
    const int    kWorldOptionHideLabels = 24;
    const int    kInterfaceEquipCooldown = 187;
    const double kLabelHeight           = 2.0;            // dbl_E1B898
    const double kLabelRideHeight       = 7.0;            // dbl_DA7C60
    const double kCooldownBarPerSecond  = 4.8f;           // dbl_DE2FA8
    const double kCooldownShrinkPerTenth = 0.48f;         // dbl_DE2FB0
    const double kCooldownBarLeft       = 24.0;           // dbl_D830A0
    const double kCooldownBarTop        = 10.0;           // dbl_E1B840
    const double kCooldownBarBottom     = 12.0;           // dbl_D89248
    const float  kIconSize              = 16.0f;          // dbl_E1B8E0
    const float  kIconStep              = 20.0f;          // dbl_E1B830
    const float  kSiegeIconSize         = 32.0f;          // dbl_D99A60
    const float  kSiegeIconRaise        = 44.0f;          // flt_DE3058
    const float  kSiegeIconRaiseGuild   = 64.0f;          // flt_DA0B68
    const float  kSiegeIconRaiseBars    = 16.0f;
    const float  kUnionEmblemOffset     = 36.0f;          // dbl_DE3048
    const float  kJobIconGap            = 4.0f;           // dbl_E1B860
    const int    kRenderStateZEnable    = 7;              // D3DRS_ZENABLE
    const int    kRenderStateAlphaTest  = 15;             // D3DRS_ALPHATESTENABLE
    const int    kRenderStateAlphaRef   = 24;             // D3DRS_ALPHAREF
    const int    kRenderStateAlphaFunc  = 25;             // D3DRS_ALPHAFUNC
    const int    kRenderStateFog        = 28;             // D3DRS_FOGENABLE
    const DWORD  kIconAlphaRef          = 128;
    const UINT   kQuadBytes             = 4 * sizeof(SNGFontVertex);

    // Common icon textures.
    enum
    {
        ICON_JOB_FIRST      = 0,    // + object kind - 1
        ICON_NAME_FLAG      = 4,
        ICON_SIEGE_ALLY_1   = 6,    // relation 201 / 203, authority 1 / 2
        ICON_SIEGE_ALLY_2   = 7,
        ICON_SIEGE_FOE_1    = 8,    // relation 204 of a non-defending local guild
        ICON_SIEGE_FOE_2    = 9,
        ICON_SIEGE_ENEMY_1  = 10,   // relation 202 (/ 204 of a defending local guild)
        ICON_SIEGE_ENEMY_2  = 11,
    };
    // Guild relations of CCharacterDependentData::GetGuildRelationshipCode.
    enum
    {
        RELATION_201 = 201,
        RELATION_202 = 202,
        RELATION_203 = 203,
        RELATION_204 = 204,
    };
    // Model attachments (CCObjCharacter::SetSelectedAttachment).
    enum
    {
        ATTACHMENT_NONE        = -1,
        ATTACHMENT_SIEGE_ALLY  = 0,
        ATTACHMENT_SIEGE_OTHER = 3,
        ATTACHMENT_TEAM_0      = 3,
        ATTACHMENT_TEAM_1      = 4,
        ATTACHMENT_SIEGE_ENEMY = 4,
    };
    // The model's equipment parts for slot 59 of the compound object (the geometry key of a part, -1
    // when none): the shield / second weapon and the weapon.
    enum
    {
        PART_WEAPON  = 6,
        PART_SHIELD  = 7,
    };

    // The packed item type word (SObjectDefinition TypeID bits): bit 1 bionic, bits 2-4 TID1, 5-6 TID2,
    // 7-10 TID3, 11-15 TID4.
    bool IsEquipItem(WORD wType)
    {
        return !(wType & 0x0002) && (wType & 0x001C) == 0x000C && (wType & 0x0060) == 0x0020;
    }
    int GetTid3(WORD wType) { return (wType >> 7) & 0xF; }
    int GetTid4(WORD wType) { return wType >> 11; }

    // 0x9DB460 / 0x9DB4B0 / 0x9DB500: an accessory (TID3 5 or 12) of TID4 1 / 2 / 3.
    bool IsAccessoryOfKind(WORD wType, int nTid4)
    {
        return IsEquipItem(wType) && (GetTid3(wType) == 5 || GetTid3(wType) == 12) && GetTid4(wType) == nTid4;
    }

    IDirect3DDevice9* Device()
    {
        // g_pGfxDevice_1112428 holds the D3D9 device.
        return reinterpret_cast<IDirect3DDevice9*>(g_pGfxDevice_1112428);
    }

    void* RenderStateWrapper()
    {
        return &g_pGfxDevice_1112428;
    }

    // The renderer behind the render context (0xBBDA90 -> 0xBC1030).
    SModelRendererView* GetModelRenderer()
    {
        return g_renderContextView.pRenderer;
    }

    // 0x4702D0 (stage 0): bind through the bind cache only (nothing is bound with the cache off).
    void SetIconTexture(IDirect3DBaseTexture9* pTexture)
    {
        if (g_pCurTexStage0 != pTexture && g_bTexBindCacheEnabled)
        {
            g_pCurTexStage0 = pTexture;
            Device()->SetTexture(0, pTexture);
        }
    }

    // 0x470310: the FVF through its cache.
    void SetFVF(DWORD dwFVF)
    {
        if (g_dwCurFVF_111282C == dwFVF)
            return;
        g_dwCurFVF_111282C = dwFVF;
        if (!g_bDeferStates_1112E58)
            Device()->SetFVF(dwFVF);
    }

    // A stage-0 texture stage state through its cache.
    void SetStage0State(DWORD* pCache, D3DTEXTURESTAGESTATETYPE eType, DWORD dwValue)
    {
        if (*pCache != dwValue)
        {
            *pCache = dwValue;
            Device()->SetTextureStageState(0, eType, dwValue);
        }
    }

    // Append the quad to the screen vertex buffer and draw it as a fan (0x470060).
    void DrawIconQuad(const SNGFontVertex* pQuad)
    {
        int nBaseVertex;
        if (!g_pScreenVertexBuffer->vfptr->AppendVertices(g_pScreenVertexBuffer, pQuad, kQuadBytes, &nBaseVertex))
            return;
        IDirect3DVertexBuffer9* pVB = g_pScreenVertexBuffer->vfptr->GetVertexBuffer(g_pScreenVertexBuffer);
        Device()->SetStreamSource(0, pVB, 0, sizeof(SNGFontVertex));
        FlushRenderStates(RenderStateWrapper());
        g_nTrianglesDrawn += 2;
        ++g_nDrawCalls;
        Device()->DrawPrimitive(D3DPT_TRIANGLEFAN, nBaseVertex, 2);
    }

    // The texture coordinates of a full icon.
    void SetIconUV(SNGFontVertex* pQuad)
    {
        pQuad[0].u = 0.0f; pQuad[0].v = 0.0f;
        pQuad[1].u = 1.0f; pQuad[1].v = 0.0f;
        pQuad[2].u = 1.0f; pQuad[2].v = 1.0f;
        pQuad[3].u = 0.0f; pQuad[3].v = 1.0f;
    }

    // A square icon of fSize with its top-left corner at (fLeft, fTop).
    void PlaceIcon(SNGFontVertex* pQuad, float fLeft, float fTop, float fSize)
    {
        pQuad[0].x = fLeft;
        pQuad[3].x = fLeft;
        pQuad[1].x = fLeft + fSize;
        pQuad[2].x = fLeft + fSize;
        pQuad[0].y = fTop;
        pQuad[1].y = fTop;
        pQuad[2].y = fTop + fSize;
        pQuad[3].y = fTop + fSize;
    }

    const SFontTextureView& FontExtent(const void* pFont)
    {
        return *static_cast<const SFontTextureView*>(pFont);
    }

    CICUser* AsUser(CICharactor* pChar)
    {
        return static_cast<CICUser*>(pChar);
    }

    // The local character's guild-war fortress flag (CICPlayer::QuerySiegeFortress, then the global
    // data flag of that fortress).
    bool IsLocalInSiegeFortress()
    {
        BYTE byFortress = CICPlayer_QuerySiegeFortress(g_pLocalPlayer);
        return CGlobalDataManager_GetFlagBit0At1460(&g_GlobalDataManager, byFortress) != 0;
    }

    bool IsPvpCapeWorn(BYTE byCape)
    {
        return byCape != CICUser::PVP_CAPE_NONE && byCape != 0;
    }
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9DBF50
CICUser::CICUser()
{
    // CICharactor base (0x9D2AD0); the four LWStrings are default-constructed.
    void* pModelMemory = operator new(kCCObjCharacterSize);
    m_pAnimation = pModelMemory ? CCObjCharacter_Construct(pModelMemory, this) : NULL;

    m_pStallModel       = NULL;
    m_dwStallItemId     = 0;
    m_dwUnknown2A4      = 0;
    m_byScrollMode      = 0;
    m_byInCombat        = 0;
    m_byJobType         = 0;
    m_byUnknown50E      = 0;
    m_pGuild            = NULL;
    m_byUnknown7B4      = 1;
    m_byJobLevel        = 1;

    // The model height blend starts finished at 20.
    m_blend22C.fDuration = 1.0f;
    m_blend22C.fRate     = 1.0f;
    m_blend22C.bDone     = 1;
    m_blend22C.vCurrent  = kModelHeightDefault;
    m_blend22C.vTarget   = kModelHeightDefault;
    m_blend22C.vStart    = kModelHeightDefault;
    m_blend22C.vDelta    = 0.0f;
    m_blend22C.fT        = 1.0f;

    m_byNameEffects        = 0;
    m_byAppliedNameEffects = 0;
    m_fUnknown218          = kModelHeightDefault;
    m_byEquipCooldownSeconds = 0;
    m_bySiegeAuthority     = 0;
    m_byEventTeam          = 0;
    m_bHwanMode            = 0;
    m_dwWeaponAuraEffect   = 0;
    m_dwPendingStateMask   = kPendingStateMask;
    m_byPvpCape            = PVP_CAPE_NONE;
    m_dwUnknown828         = 0;
}

// 0x9DC120; scalar deleting dtor 0x9DC380.
CICUser::~CICUser()
{
    SetRideGid(NULL);
    if (m_pStallModel)
    {
        delete m_pStallModel;   // scalar deleting destructor (slot 0, flags 1)
        m_pStallModel = NULL;
    }
    ReleaseGuildData();
    // The four strings, then ~CICharactor (0x9D2900).
}

// 0x9DC310
CICUser* CICUser::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICUser));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICUser();
}

// 0x9DACF0
void CICUser::DestroyObject(CICUser* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICUser();
        MemCacheFree(pObject);
    }
}

// 0x9DC100 (slot 0)
void* CICUser::GetClassMetadataAddress()
{
    return &g_CICUserClassMeta;
}

// 0x9DC110 (slot 1)
int CICUser::GetClassMetadataValue()
{
    return (int)g_CICUserClassId;
}

// 0x9DB550 (slot 7)
void CICUser::OnCreate(void* /*pCreateParam*/)
{
}

// --- per frame -----------------------------------------------------------------------------------------

// 0x9DE6A0 (slot 9)
void CICUser::Update()
{
    // The ride of the spawn packet may spawn after its rider: mount it as soon as it exists.
    if (!GetRideObject() && m_dwUnknown2A4)
    {
        CICharactor* pRide = static_cast<CICharactor*>(GetGidObject(m_dwUnknown2A4));
        if (pRide)
        {
            ResetAnimation();
            m_movement.ApplyMovementPacket(&pRide->m_movement.serverPos.place);
            pRide->SetRiderGid(this);
            SetRideGid(pRide);
            RefreshModel();
            if (this == g_pLocalPlayer)
            {
                m_movement.SetActive(0);
                pRide->m_movement.SetActive(1);
            }
        }
    }

    if (m_pStallModel)
        m_pStallModel->SetAnimationBlendTime(1, 0.0f);

    // Without a PVP cape and the 0x828 override the effects follow every frame; otherwise only while
    // neither the hostile nor the guild-war bit is set.
    if ((!IsPvpCapeWorn(m_byPvpCape) && !m_dwUnknown828) || !(m_byNameEffects & (NAME_HOSTILE | NAME_GUILD_WAR)))
        UpdateNameEffects();

    CICharactor::Update();
}

// 0x9DD350 (slot 10)
void CICUser::Render()
{
    if (!ShouldDisplay())
        return;
    CICharactor::Render();
    if (!m_bVisible)
        return;
    ++s_nRenderCount;

    // The stall model stands where the user stands.
    if (m_pStallModel && !g_bCaptureMode)
    {
        ICompoundObj* pStall = m_pStallModel->m_pAnim;
        pStall->SetTransform(GetCompoundObj()->GetTransform());
        GetModelRenderer()->vfptr->SubmitModel(GetModelRenderer(), m_pStallModel->m_pAnim, 0);
    }

    // The equipment cooldown bar under the name: 4.8 px per second, shrinking by 0.48 px per tenth.
    if (!m_byEquipCooldownSeconds)
        return;
    int nElapsedMs = (int)(GetTickCount() - m_dwEquipCooldownStart);
    if (nElapsedMs > 1000 * m_byEquipCooldownSeconds)
    {
        m_byEquipCooldownSeconds = 0;
        s_fCooldownShrink  = 0.0f;
        s_byCooldownTenths = 0;
        // The cooldown gauge of interface window 187 (the original looks the window up at every step).
        SEquipCooldownWndView* pWnd = static_cast<SEquipCooldownWndView*>(
            CInterfaceResource_GetInterface(&g_interfaceResource, kInterfaceEquipCooldown));
        if (pWnd && pWnd->pGauge)
            pWnd->pGauge->dwValue = 0;
        return;
    }

    s_byCooldownTenths = (BYTE)(nElapsedMs / 100);
    s_fCooldownShrink  = (float)(s_byCooldownTenths * kCooldownShrinkPerTenth);
    if (g_worldView.vfptr->IsOptionEnabled(&g_worldView, kWorldOptionHideLabels))
        return;

    D3DXVECTOR3 vWorld = m_vWorldPos;
    double dHeight;
    if (m_bMovementFrozen && GetRideObject())
        dHeight = GetRideObject()->m_blend22C.vCurrent + kLabelRideHeight;
    else
        dHeight = m_blend22C.vCurrent + kLabelHeight;
    vWorld.y = (float)(dHeight + vWorld.y);
    D3DXVECTOR3 vScreen;
    g_pCamera->vfptr->ProjectToScreen(g_pCamera, 0, &vScreen, 0, &vWorld, 1);
    m_vLabelPos = vScreen;

    CachedRenderStateSet(RenderStateWrapper(), kRenderStateZEnable, 0);
    DWORD dwFog = 0;
    CachedRenderStateGet(RenderStateWrapper(), kRenderStateFog, &dwFog);
    if (dwFog)
        CachedRenderStateSet(RenderStateWrapper(), kRenderStateFog, 0);

    double dLeft = m_vLabelPos.x - kCooldownBarLeft;
    int nRight = (int)(m_byEquipCooldownSeconds * kCooldownBarPerSecond + dLeft - (int)s_fCooldownShrink);
    DrawScreenFilledRect((int)dLeft, (int)(m_vLabelPos.y + kCooldownBarTop), nRight,
                         (int)(m_vLabelPos.y + kCooldownBarBottom), kCooldownBarColor);

    if (dwFog)
        CachedRenderStateSet(RenderStateWrapper(), kRenderStateFog, 1);
    CachedRenderStateSet(RenderStateWrapper(), kRenderStateZEnable, 1);
}

// 0x9DEA30 (slot 15)
void CICUser::OnTransformChanged(int nKind, int nParam)
{
    if (nKind == TRANSFORM_STATUS)
    {
        // nParam is the screen position of the labels (CICharactor::DrawNameLabels). The icons are
        // alpha-tested textures.
        const D3DXVECTOR3* pScreen = reinterpret_cast<const D3DXVECTOR3*>(nParam);
        SetStage0State(&g_tssColorOp_1112854, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        SetStage0State(&g_tssColorArg1_1112858, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        CachedRenderStateSet(RenderStateWrapper(), kRenderStateAlphaTest, 1);
        CachedRenderStateSet(RenderStateWrapper(), kRenderStateAlphaFunc, D3DCMP_GREATEREQUAL);
        CachedRenderStateSet(RenderStateWrapper(), kRenderStateAlphaRef, kIconAlphaRef);
        DWORD dwFog = 0;
        CachedRenderStateGet(RenderStateWrapper(), kRenderStateFog, &dwFog);
        if (dwFog)
            CachedRenderStateSet(RenderStateWrapper(), kRenderStateFog, 0);

        // One quad over the name background, at the labels' depth, serves the name and siege icons.
        SNGFontVertex quad[4];
        CGFontTexture_BuildBackgroundVertices(m_abNameFont, pScreen, quad);
        for (int i = 0; i < 4; ++i)
            quad[i].z = m_vLabelPos.z;
        SetIconUV(quad);
        DrawNameIcons(quad);
        if (m_pGuild)
        {
            DrawSiegeIcon(quad, pScreen);
            DrawGuildLabel(pScreen);
        }

        if (dwFog)
            CachedRenderStateSet(RenderStateWrapper(), kRenderStateFog, 1);
        SetStage0State(&g_tssColorOp_1112854, D3DTSS_COLOROP, D3DTOP_MODULATE);
        CachedRenderStateSet(RenderStateWrapper(), kRenderStateAlphaTest, 0);
    }
    CICharactor::OnTransformChanged(nKind, nParam);
}

// Part of 0x9DEA30: the job icon right of the name, the name-flag icon left of it.
void CICUser::DrawNameIcons(SNGFontVertex* quad)
{
    float fRight = quad[1].x;   // right edge of the name background
    if (!g_gameOptions.bShowOwnName)
        return;

    // A title stands left of the name, centred over it: the icons go left of the title.
    float fLeft = quad[0].x;
    if (!m_strTitle.empty())
        fLeft = (float)(fLeft - (FontExtent(m_abTitleFont).nWidth * 0.5 + 2.0));
    PlaceIcon(quad, fLeft - kIconStep, quad[0].y, kIconSize);

    BYTE byKind = GetObjectKind();
    if (byKind >= 1 && byKind <= 3)
        SetIconTexture(g_ppCommonIconTextures[ICON_JOB_FIRST + byKind - 1]);
    if (GetObjectKind() != KIND_DEFAULT)
    {
        float fSavedLeft = quad[0].x;
        PlaceIcon(quad, fRight + kJobIconGap, quad[0].y, kIconSize);
        DrawIconQuad(quad);
        PlaceIcon(quad, fSavedLeft, quad[0].y, kIconSize);
    }
    if (HasNameFlag())
    {
        SetIconTexture(g_ppCommonIconTextures[ICON_NAME_FLAG]);
        DrawIconQuad(quad);
        // The original moves the quad another 20 px left; nothing draws after it.
    }
}

// Part of 0x9DEA30: the siege authority icon over a user of a siege guild.
void CICUser::DrawSiegeIcon(SNGFontVertex* quad, const D3DXVECTOR3* pScreen)
{
    if (!IsLocalInSiegeFortress() || !g_gameOptions.bShowSiegeIcons)
        return;
    int nRelation = CCharacterDependentData_GetGuildRelationshipCode(&g_charDependentDataView, m_pGuild->dwGuildId);
    if (!m_pGuild->dwGuildId)
        return;

    bool bLocalDefends = CCharacterDependentData_ContainsKeyAt772(&g_charDependentDataView,
                                                                  g_charDependentDataView.dwLocalGuildId) != 0;
    int nIcon = -1;
    switch (nRelation)
    {
    case RELATION_201:
    case RELATION_203:
        if (m_bySiegeAuthority == SIEGE_COMMANDER)
            nIcon = ICON_SIEGE_ALLY_1;
        else if (m_bySiegeAuthority == SIEGE_SUBCOMMANDER)
            nIcon = ICON_SIEGE_ALLY_2;
        break;
    case RELATION_202:
    case RELATION_204:
        if (nRelation == RELATION_204 && !bLocalDefends)
        {
            if (m_bySiegeAuthority == SIEGE_COMMANDER)
                nIcon = ICON_SIEGE_FOE_1;
            else if (m_bySiegeAuthority == SIEGE_SUBCOMMANDER)
                nIcon = ICON_SIEGE_FOE_2;
        }
        else if (m_bySiegeAuthority == SIEGE_COMMANDER)
            nIcon = ICON_SIEGE_ENEMY_1;
        else if (m_bySiegeAuthority == SIEGE_SUBCOMMANDER)
            nIcon = ICON_SIEGE_ENEMY_2;
        break;
    default:
        break;
    }
    if (nIcon < 0)
        return;

    SetIconTexture(g_ppCommonIconTextures[nIcon]);
    SetIconUV(quad);

    // Above the name, the guild label and the shown status bars.
    float fRaise = kSiegeIconRaise;
    if (g_gameOptions.bShowGuildNames)
        fRaise = kSiegeIconRaiseGuild;
    if (IsExactKindOf(this, &g_CICPlayerClassMeta) && g_gameOptions.bShowOwnBars && g_dwLocalPlayerGID == m_dwGID)
        fRaise = fRaise + kSiegeIconRaiseBars;
    if (CCharacterDependentData_HasPartyMemberNamed(&g_charDependentDataView, &m_strName)
        && g_gameOptions.bShowPartyBars && g_dwLocalPlayerGID != m_dwGID)
        fRaise = fRaise + kSiegeIconRaiseBars;
    PlaceIcon(quad, pScreen->x - kIconSize, pScreen->y - fRaise, kSiegeIconSize);
    SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    DrawIconQuad(quad);
}

// Part of 0x9DEA30: "[guild * grant(siege title)]" over the name, the two emblems left of it and the
// fortress icon right of it.
void CICUser::DrawGuildLabel(const D3DXVECTOR3* pScreen)
{
    if (GetObjectKind() != KIND_DEFAULT || !g_gameOptions.bShowGuildNames)
        return;

    m_vLabelPos.y = (float)(m_vLabelPos.y - kIconStep);
    LWString strLabel;
    if (!m_strGrantName.empty())
    {
        LWString strGrant(L" * ");
        strGrant.append(m_strGrantName);
        strLabel.assign(L"[");
        strLabel.append(m_strGuildName);
        strLabel.append(strGrant);
        if ((IsLocalInSiegeFortress()
             || CGlobalDataManager_FindKeyByWStringAt1448(&g_GlobalDataManager, m_strGuildName))
            && !m_strSiegeTitle.empty())
        {
            LWString strTitle(L"(");
            strTitle.append(m_strSiegeTitle);
            strTitle.append(L")");
            strLabel.append(strTitle);
        }
    }
    else
    {
        strLabel.assign(L"[");
        strLabel.append(m_strGuildName);
        if ((IsLocalInSiegeFortress()
             || CGlobalDataManager_FindKeyByWStringAt1448(&g_GlobalDataManager, m_strGuildName))
            && !m_strSiegeTitle.empty())
        {
            LWString strTitle(L" * ");
            strTitle.append(L"(");
            strTitle.append(m_strSiegeTitle);
            strTitle.append(L")");
            strLabel.append(strTitle);
        }
    }
    strLabel.append(L"]");
    CGFontTexture_SetTextWithDefaultFont(m_pGuild->pNameLabel, &strLabel);
    CGFontTexture_RenderBackground(m_pGuild->pNameLabel, &m_vLabelPos, 255);

    SNGFontVertex quad[4];
    if (m_pGuild->pGuildEmblem)
    {
        CGFontTexture_BuildBackgroundVertices(m_pGuild->pNameLabel, pScreen, quad);
        SetIconUV(quad);
        PlaceIcon(quad, quad[0].x - kIconStep, quad[0].y, kIconSize);
        SetIconTexture(m_pGuild->pGuildEmblem->vfptr->GetTexture(m_pGuild->pGuildEmblem));
        DrawIconQuad(quad);
    }
    if (m_pGuild->pUnionEmblem)
    {
        CGFontTexture_BuildBackgroundVertices(m_pGuild->pNameLabel, pScreen, quad);
        SetIconUV(quad);
        PlaceIcon(quad, quad[0].x - kUnionEmblemOffset, quad[0].y, kIconSize);
        SetIconTexture(m_pGuild->pUnionEmblem->vfptr->GetTexture(m_pGuild->pUnionEmblem));
        DrawIconQuad(quad);
    }

    // The fortress the guild holds: its icon right of the label.
    DWORD dwFortressId = CGlobalDataManager_FindKeyByWStringAt1448(&g_GlobalDataManager, m_pGuild->strName);
    if (!dwFortressId)
        return;
    CGFontTexture_BuildBackgroundVertices(m_pGuild->pNameLabel, pScreen, quad);
    SetIconUV(quad);
    int nLabelWidth = FontExtent(m_pGuild->pNameLabel).nWidth + 5;
    PlaceIcon(quad, nLabelWidth + quad[0].x, quad[0].y, kIconSize);
    SetIconTexture(g_fortressIconTextures[dwFortressId]);
    DrawIconQuad(quad);
}

// 0x9DB940 (slot 16)
void CICUser::RefreshModel()
{
    if (m_pAnimation->m_pAnim)
    {
        UpdateEquipmentColor();
        m_pAnimation->RefreshAnimation();
    }
}

// 0x9DAF10 (slot 19)
void CICUser::Despawn(int bImmediate)
{
    // An invisible / stealthed user disappears without the fade.
    BYTE byMode = m_byVisibilityMode;
    if (byMode == kVisibilityTranslucent || byMode == kVisibilityStealthA || byMode == kVisibilityStealthB)
        bImmediate = 1;
    RemoveNameMapping(m_strName);
    CIGIDObject::Despawn(bImmediate);
}

// 0x9DB140 (slot 20)
bool CICUser::IsVisible()
{
    return CICharactor::IsVisible() && ShouldDisplay();
}

// --- spawn ----------------------------------------------------------------------------------------------

// 0x9DBC30 (slot 22)
void CICUser::LoadReferenceData(CMsgStreamBuffer* pMsg)
{
    CICharactor::LoadReferenceData(pMsg);
    m_pAnimation->m_pResData = m_pCharRecord;
    pMsg->ReadBytes(&m_byBodyShape, 1);
    // The local character's reference block ends here.
    if (!IsExactKindOf(this, &g_CICPlayerClassMeta))
        pMsg->ReadBytes(&s_bySpawnHwanLevel, 1);
    if (!IsExactKindOf(this, &g_CICPlayerClassMeta))
        pMsg->ReadBytes(&m_byPvpCape, 1);
    if (!IsExactKindOf(this, &g_CICPlayerClassMeta))
        pMsg->ReadBytes(&s_bySpawnNameFlags, 1);
}

// 0x9DDC40 (slot 23)
void CICUser::ReadSpawnPosition(CMsgStreamBuffer* pMsg)
{
    CICharactor::ReadSpawnPosition(pMsg);
    BYTE bPlayer = IsKindOf(this, &g_CICPlayerClassMeta);

    LString strNarrow;
    MsgStream_ReadStringW16(pMsg, &strNarrow);
    m_strName = MultiToLWString(strNarrow);
    if (bPlayer)
    {
        LString strJobAlias;
        MsgStream_ReadStringW16(pMsg, &strJobAlias);
        LWString strJobAliasWide = MultiToLWString(strJobAlias);
        CICPlayer_NoOpWStringArg(this, strJobAliasWide);
    }

    BYTE abyJob[2];
    pMsg->ReadBytes(&abyJob[0], 1);
    pMsg->ReadBytes(&abyJob[1], 1);
    DWORD adwPlayerJob[3] = { 0, 0, 0 };
    if (bPlayer == 1)
    {
        pMsg->ReadBytes(&adwPlayerJob[0], 4);
        pMsg->ReadBytes(&adwPlayerJob[1], 4);
        pMsg->ReadBytes(&adwPlayerJob[2], 4);
    }
    SetJobType(abyJob[0]);
    SetJobLevel(abyJob[1]);
    if (bPlayer)
    {
        SCICPlayerView* pPlayer = reinterpret_cast<SCICPlayerView*>(this);
        pPlayer->dwUnknown20B4 = adwPlayerJob[0];
        pPlayer->dwUnknown20B8 = adwPlayerJob[1];
        pPlayer->dwUnknown20BC = adwPlayerJob[2];
    }

    pMsg->ReadBytes(&m_byPkState, 1);
    BYTE bRiding;
    pMsg->ReadBytes(&bRiding, 1);
    pMsg->ReadBytes(&m_byInCombat, 1);
    SetRideState(bRiding);
    if (m_bMovementFrozen == 1)
        pMsg->ReadBytes(&m_dwUnknown2A4, 4);   // GID of the ride (mounted by Update)

    if (!bPlayer)
    {
        pMsg->ReadBytes(&m_byScrollMode, 1);
        pMsg->ReadBytes(&m_byStance, 1);
        pMsg->ReadBytes(&m_byUnknown50E, 1);

        DWORD dwGuildId = 0;
        DWORD dwCrestRevision = 0;
        DWORD dwUnionId = 0;
        DWORD dwUnionCrestRevision = 0;
        LString strGuildNarrow;
        MsgStream_ReadStringW16(pMsg, &strGuildNarrow);
        m_strGuildName = MultiToLWString(strGuildNarrow);

        if (GetObjectKind() == KIND_DEFAULT)
        {
            LString strGrantNarrow;
            pMsg->ReadBytes(&dwGuildId, 4);
            MsgStream_ReadStringW16(pMsg, &strGrantNarrow);
            LWString strGrant = MultiToLWString(strGrantNarrow);
            pMsg->ReadBytes(&dwCrestRevision, 4);
            pMsg->ReadBytes(&dwUnionId, 4);
            pMsg->ReadBytes(&dwUnionCrestRevision, 4);
            BYTE byFriendly;
            pMsg->ReadBytes(&byFriendly, 1);
            // The guilds at war with the local one: listed while the flag is 0, removed with 1.
            if (dwGuildId && !byFriendly)
            {
                g_guildWarMap.insert(LMap<DWORD, DWORD>::Type::value_type(dwGuildId, dwUnionId));
            }
            else if (byFriendly == 1)
            {
                LMap<DWORD, DWORD>::Type::iterator it = g_guildWarMap.find(dwGuildId);
                if (it != g_guildWarMap.end())
                    g_guildWarMap.erase(it);
            }
            BYTE byAuthority;
            pMsg->ReadBytes(&byAuthority, 1);
            SetSiegeAuthority(byAuthority);
            if (!strGrantNarrow.empty())
                SetGrantName(strGrant);
        }
        if (!m_strGuildName.empty())
            SetGuildByName(&m_strGuildName, dwGuildId, dwCrestRevision, dwUnionId, dwUnionCrestRevision);

        if (m_byStance == kStanceStall)
        {
            DWORD dwStallItemId = 0;
            LString strStallNarrow;
            MsgStream_ReadStringW16(pMsg, &strStallNarrow);
            pMsg->ReadBytes(&dwStallItemId, 4);
            MultiToWide(strStallNarrow.c_str(), &m_strStallName);
            m_strStallName = L"[" + m_strStallName;
            m_strStallName.append(L"]", 1);
            m_dwStallItemId = dwStallItemId;
        }
        pMsg->ReadBytes(&m_byEquipCooldownSeconds, 1);
        StartEquipCooldown(m_byEquipCooldownSeconds);
    }

    pMsg->ReadBytes(&m_byEventTeam, 1);
    UpdateNameColor();
}

// 0x9DADE0 (slot 24)
void CICUser::LoadReferenceModel(int nFlags)
{
    CIGIDObject::LoadReferenceModel(nFlags);
    CCObjCharacter_SetBodyShape(m_pAnimation, m_byBodyShape, 0);
}

// 0x9DE2F0 (slot 25)
void CICUser::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    LoadReferenceData(pMsg);

    // The equipment: a slot count (not used), the item count, then per item its id and, for an equip
    // item, the plus value.
    BYTE byCount;
    pMsg->ReadBytes(&byCount, 1);
    pMsg->ReadBytes(&byCount, 1);
    for (int nLeft = byCount; nLeft > 0; --nLeft)
    {
        DWORD dwItemId;
        pMsg->ReadBytes(&dwItemId, 4);
        // BUG(CL-1024): unknown item ids are not checked.
        const SItemDataView* pItem = g_GlobalDataManager.GetItemData(dwItemId);
        if (IsEquipItem(pItem->wPackedTypeId))
        {
            int nSlot = GetEquipSlotFromTypeId(pItem->wPackedTypeId);
            BYTE byPlus;
            pMsg->ReadBytes(&byPlus, 1);
            if (nSlot >= 0)
                SetEquipVisual(nSlot, dwItemId, byPlus);
        }
    }
    SetObjectKind(GetJobKindFromItem(GetEquipmentItem(kEquipSlotJobSuit)));

    // The avatar items: a slot count (not used), the item count, then per item its id and, for an
    // avatar part (TID3 13 / 14), the plus value.
    pMsg->ReadBytes(&byCount, 1);
    pMsg->ReadBytes(&byCount, 1);
    for (int nLeft = byCount; nLeft > 0; --nLeft)
    {
        DWORD dwItemId;
        pMsg->ReadBytes(&dwItemId, 4);
        WORD wType = g_GlobalDataManager.GetItemData(dwItemId)->wPackedTypeId;   // BUG(CL-1024)
        if (IsEquipItem(wType) && (GetTid3(wType) == 13 || GetTid3(wType) == 14))
        {
            BYTE byPlus;
            pMsg->ReadBytes(&byPlus, 1);
            ApplyItemVisualChange(dwItemId);
        }
    }

    // The transform: the object, then (for a monster record) the items it shows.
    LList<DWORD>::Type transformItems;
    BYTE bTransformed;
    DWORD dwTransformId = 0;
    pMsg->ReadBytes(&bTransformed, 1);
    if (bTransformed)
    {
        pMsg->ReadBytes(&dwTransformId, 4);
        WORD wType = g_GlobalDataManager.FindObjectRecordById(dwTransformId)->wTypeBits;   // BUG(CL-1024)
        if ((wType & 0x0002) && (wType & 0x001C) == 0x0004 && (wType & 0x0060) == 0x0020)
        {
            BYTE byItemCount;
            pMsg->ReadBytes(&byItemCount, 1);
            pMsg->ReadBytes(&byItemCount, 1);
            for (int nLeft = byItemCount; nLeft > 0; --nLeft)
            {
                DWORD dwTransformItem;
                pMsg->ReadBytes(&dwTransformItem, 4);
                transformItems.push_back(dwTransformItem);
            }
        }
    }

    if (!IsExactKindOf(this, &g_CICPlayerClassMeta))
        ApplyHostileAndNameFlags(s_bySpawnNameFlags);
    ReadSpawnPosition(pMsg);
    LoadReferenceModel(0);
    UpdateModelHeight();
    if (m_byPvpCape >= 1 && m_byPvpCape <= PVP_CAPE_YELLOW)
        SetAttachedEffect(kEffectPvpCapeFirst + m_byPvpCape - 1);
    ApplySpawnPosition();
    RegisterNameMapping(m_strName);
    if (bTransformed)
        SetTransformObject(dwTransformId, &transformItems);
    RefreshModel();
}

// 0x9DBCC0 (slot 27)
void CICUser::ApplySpawnPosition()
{
    if (this == g_pLocalPlayer)
    {
        DWORD dwJobSuit = CCObjCharacter_GetEquipmentResourceId(m_pAnimation, kEquipSlotJobSuit);
        if (dwJobSuit)
            m_byObjectKind = GetJobKindFromItem(dwJobSuit);
    }
    else
    {
        RefreshModel();
    }
    SetHwanMode(s_bySpawnHwanLevel);
    CICharactor::ApplySpawnPosition();
}

// --- combat ----------------------------------------------------------------------------------------------

// 0x9DE780 (slot 42)
bool CICUser::CanAttack(int bForce)
{
    CICUser* pLocal = AsUser(g_pLocalPlayer);
    // In a team event only the other team.
    if (pLocal->m_byEventTeam != kNoTeam)
        return pLocal->m_byEventTeam != m_byEventTeam;
    if (CICharactor::CanAttack(bForce))
        return true;

    SGuildView* pGuild = m_pGuild;
    if (IsLocalInSiegeFortress() && pGuild)
    {
        switch (CCharacterDependentData_GetGuildRelationshipCode(&g_charDependentDataView, pGuild->dwGuildId))
        {
        case RELATION_201:
        case RELATION_203:
            return false;
        case RELATION_202:
        case RELATION_204:
            return true;
        default:
            break;
        }
    }

    DWORD dwJobSuit = GetEquipmentItem(kEquipSlotJobSuit);
    DWORD dwLocalJobSuit = pLocal->GetEquipmentItem(kEquipSlotJobSuit);
    const SItemDataView* pJobSuit = NULL;
    const SItemDataView* pLocalJobSuit = NULL;
    if (dwJobSuit && dwLocalJobSuit)
    {
        pJobSuit = g_GlobalDataManager.GetItemData(dwJobSuit);
        pLocalJobSuit = g_GlobalDataManager.GetItemData(dwLocalJobSuit);
    }

    // Two PVP capes: another colour, or the yellow one of the local character.
    BYTE byCape = m_byPvpCape;
    BYTE byLocalCape = pLocal->m_byPvpCape;
    if (IsPvpCapeWorn(byCape) && IsPvpCapeWorn(byLocalCape))
        return byCape != byLocalCape || byLocalCape == PVP_CAPE_YELLOW;

    // Two job suits of the job tiers never fight here.
    if (pJobSuit && pLocalJobSuit && IsTypeId_3_1_7_Tier123(pJobSuit) && IsTypeId_3_1_7_Tier123(pLocalJobSuit))
        return false;
    if (bForce)
        return true;
    if (!pGuild)
        return false;

    // Guild members at war: not the own guild.
    BYTE byRelation = pLocal->GetCombatRelationFlags() & GetCombatRelationFlags();
    if ((byRelation & RELATION_GUILD_WAR) && byRelation < RELATION_JOB)
    {
        LWString strLocalGuild = g_charDependentDataView.strLocalGuildName;
        if (!strLocalGuild.empty() && CheckWStringWithContext(&strLocalGuild, &pGuild->strName))
            return false;
    }
    return CCharacterDependentData_IsHostileGuildName(&g_charDependentDataView, &pGuild->strName) != 0;
}

// 0x9DB010 (slot 51)
int CICUser::HandleEvent()
{
    return CCObjCharacter_GetEquipVisualItem(m_pAnimation, kEquipSlotWeaponVisual);
}

// 0x9DB160 (slot 52)
void CICUser::ResetReferenceData()
{
    m_byJobType = 0;
    m_byJobLevel = 1;
    CICharactor::ResetReferenceData();
}

// 0x9DB9E0 (slot 53)
void CICUser::OnPendingStateEntered(DWORD dwStateBit)
{
    if (dwStateBit == STATE_BIT_WEAPON_AURA)
    {
        // The aura of visual 2 (running only) / 3 (walk or run).
        if (m_dwWeaponAuraEffect || !HasActionFlag(1))
            return;
        DWORD dwEffect;
        if (m_dwVisualId == 2)
        {
            if (m_movement.bRun != 1)
                return;
            dwEffect = kEffectWeaponAura;
        }
        else if (m_dwVisualId == 3)
        {
            dwEffect = kEffectWeaponAura + (m_movement.bRun != 1 ? 1 : 0);
        }
        else
        {
            return;
        }
        CIEntity* pDeco = g_pfnCreateSkillDeco();
        StartSkillActionById(pDeco, 0, this, dwEffect, 1, 0, 0);
        AddAttachedEntity(pDeco);
        m_dwWeaponAuraEffect = dwEffect;
    }
    else if (dwStateBit == STATE_BIT_SWORD_CHAIN)
    {
        // The sword afterimages of SKILL_CH_SWORD_CHAIN_A on the weapon and shield parts.
        if (!g_pCGInterface->byUnknown3CE)
            return;
        ICompoundObj* pModel = GetCompoundObj();
        int nShieldKey = pModel->ReturnZeroForRequestA(reinterpret_cast<void*>(PART_SHIELD));
        if (nShieldKey != -1)
        {
            const SSkillRowView* pRow = FindInGlobalIdHashMapOrLog(&g_globalIdHashMap,
                                                                   ResolveNameToId(L"SKILL_CH_SWORD_CHAIN_A", NULL));
            if (pRow)
                pModel->StartFirstAfterimage(nShieldKey, pRow->byAfterimageKey, pRow->dwAfterimage98,
                                             pRow->dwAfterimage8C, pRow->dwAfterimage90, 0);
        }
        int nWeaponKey = pModel->ReturnZeroForRequestA(reinterpret_cast<void*>(PART_WEAPON));
        if (nWeaponKey != -1)
        {
            const SSkillRowView* pRow = FindInGlobalIdHashMapOrLog(&g_globalIdHashMap,
                                                                   ResolveNameToId(L"SKILL_CH_SWORD_CHAIN_A", NULL));
            if (pRow)
                pModel->StartSecondAfterimage(nWeaponKey, pRow->byAfterimageKey, pRow->dwAfterimage98,
                                              pRow->dwAfterimage8C, pRow->dwAfterimage90, 0);
        }
    }
}

// 0x9DB180 (slot 54)
void CICUser::OnPendingStateLeft(DWORD dwStateBit)
{
    int nCurrentParam = m_pCurrentStateSlot ? m_pCurrentStateSlot->nParam : 0;
    ApplyActionFlagRule(3, 2, 0, NULL, 0, (int)(WORD)dwStateBit, nCurrentParam);
    if (dwStateBit == STATE_BIT_WEAPON_AURA)
    {
        if (m_dwWeaponAuraEffect)
        {
            RemoveAttachedEntitiesWithId(m_dwWeaponAuraEffect);
            m_dwWeaponAuraEffect = 0;
        }
    }
    else if (dwStateBit == STATE_BIT_SWORD_CHAIN)
    {
        GetCompoundObj()->ClearAllAfterimagePositions();
    }
}

// --- members ---------------------------------------------------------------------------------------------

// 0x9D4DE0
DWORD CICUser::GetGuildId()
{
    return m_pGuild ? m_pGuild->dwGuildId : 0;
}

// 0x9DAD50
bool CICUser::ShouldDisplay()
{
    if (IsExactKindOf(this, &g_CICPlayerClassMeta) || !m_pGuild)
        return true;
    int nRelation = CCharacterDependentData_GetGuildRelationshipCode(&g_charDependentDataView, m_pGuild->dwGuildId);
    if (g_bHideSiegeAllies && (nRelation == RELATION_201 || nRelation == RELATION_203))
        return false;
    if (g_bHideSiegeEnemies && (nRelation == RELATION_202 || nRelation == RELATION_204))
        return false;
    return true;
}

// 0x9DADB0
void CICUser::SetNameFlag(BYTE bOn)
{
    if (HasNameFlag() == bOn)
        return;
    if (bOn)
        m_byNameEffects |= NAME_FLAG;
    else
        m_byNameEffects &= ~NAME_FLAG;
}

// 0x9DB560
void CICUser::SetHostileFlag(BYTE bOn)
{
    // Bit 2 (guild war) forces the update even without a change.
    if ((BYTE)HasHostileFlag() == bOn && !(m_byNameEffects & NAME_GUILD_WAR))
        return;
    if (bOn)
    {
        m_byNameEffects |= NAME_HOSTILE;
        if (!IsPvpCapeWorn(m_byPvpCape) && !m_dwUnknown828)
            SetAttachedEffect(kEffectHostile);
    }
    else
    {
        m_byNameEffects &= ~NAME_HOSTILE;
        if (!IsPvpCapeWorn(m_byPvpCape) && !m_dwUnknown828)
            ClearAttachedEffect();
    }
}

// 0x9DB970
void CICUser::ApplyHostileAndNameFlags(BYTE byFlags)
{
    SetHostileFlag((byFlags & 2) != 0);
    SetNameFlag(byFlags & 1);
}

// 0x9DAFE0
void CICUser::StartEquipCooldown(BYTE bySeconds)
{
    m_byEquipCooldownSeconds = bySeconds;
    m_dwEquipCooldownStart = GetTickCount();
}

// 0x9DB110
void CICUser::ReleaseGuildData()
{
    if (m_pGuild)
    {
        CGuildManager_ReleaseGuild(&g_guildManager, m_pGuild);
        m_pGuild = NULL;
    }
}

// 0x9DB840
void CICUser::UpdateEquipmentColor()
{
    if (!m_pAnimation || !m_pAnimation->m_pAnim || !g_pLocalPlayer)
        return;
    if (AsUser(g_pLocalPlayer)->m_byEventTeam != kNoTeam)
    {
        ApplyEventTeamAttachment();
        return;
    }
    if (IsLocalInSiegeFortress())
    {
        ApplySiegeAttachment();
        return;
    }
    if (CCObjCharacter_HasSelectedAttachment(m_pAnimation))
        CCObjCharacter_SetSelectedAttachment(m_pAnimation, ATTACHMENT_NONE);
}

// 0x9DAE50 (chunk of 0x9DB840)
void CICUser::ApplyEventTeamAttachment()
{
    if (m_byEventTeam == 0)
        CCObjCharacter_SetSelectedAttachment(m_pAnimation, ATTACHMENT_TEAM_0);
    else if (m_byEventTeam == 1)
        CCObjCharacter_SetSelectedAttachment(m_pAnimation, ATTACHMENT_TEAM_1);
}

// 0x9DB750 (chunk of 0x9DB840)
void CICUser::ApplySiegeAttachment()
{
    if (GetCurrentDisplayConfig()->byUnknown0F == 1 || !IsInEventOrSiege())
    {
        CCObjCharacter_SetSelectedAttachment(m_pAnimation, ATTACHMENT_NONE);
        return;
    }
    SGuildView* pGuild = GetGuild();
    if (!pGuild || !AsUser(g_pLocalPlayer)->GetGuildId())
    {
        CCObjCharacter_SetSelectedAttachment(m_pAnimation, ATTACHMENT_SIEGE_ALLY);
        return;
    }

    int nAttachment = ATTACHMENT_SIEGE_OTHER;
    int nRelation = CCharacterDependentData_GetGuildRelationshipCode(&g_charDependentDataView, pGuild->dwGuildId);
    if (CCharacterDependentData_ContainsKeyAt772(&g_charDependentDataView, AsUser(g_pLocalPlayer)->GetGuildId()))
    {
        if (nRelation == RELATION_201)
            nAttachment = ATTACHMENT_SIEGE_ALLY;
    }
    else if (nRelation == RELATION_203)
    {
        nAttachment = ATTACHMENT_SIEGE_ALLY;
    }
    else if (nRelation == RELATION_204)
    {
        nAttachment = ATTACHMENT_SIEGE_ENEMY;
    }
    if (!g_charDependentDataView.dwUnknown30C)
        nAttachment = ATTACHMENT_SIEGE_ALLY;
    CCObjCharacter_SetSelectedAttachment(m_pAnimation, nAttachment);
}

// 0x9DC3A0
void CICUser::SetStallName(const LWString* pName)
{
    m_strStallName.assign(*pName);
    m_strStallName = L"[" + m_strStallName;
    m_strStallName.append(L"]", 1);
}

// 0x9DC460
void CICUser::SetGuildByName(const LWString* pName, DWORD dwGuildId, DWORD dwCrestRevision, DWORD dwUnionId,
                             DWORD dwUnionCrestRevision)
{
    SGuildView* pOldGuild = m_pGuild;
    m_pGuild = NULL;
    m_pGuild = CGuildManager_AcquireGuild(&g_guildManager, pName, dwGuildId);
    CGuildManager_UpdateGuildEmblems(&g_guildManager, pName, dwGuildId, dwCrestRevision, dwUnionId,
                                     dwUnionCrestRevision);
    m_strGuildName.assign(*pName);
    // BUG(CL-1023): the record is not null-checked for the local character.
    if (IsExactKindOf(this, &g_CICPlayerClassMeta))
        CGFontTexture_SetAllColorSlots(m_pGuild->pNameLabel, kPlayerGuildLabelColor);
    if (m_pGuild && pOldGuild != m_pGuild)
    {
        if (g_pLocalPlayer == this)
            CICPlayer_RefreshAllUserObjects(g_pLocalPlayer, 1);
        else
            RefreshModel();
    }
    if (pOldGuild)
        CGuildManager_ReleaseGuild(&g_guildManager, pOldGuild);
}

// 0x9DC520
void CICUser::SetGrantName(LWString /*strGrantName*/)
{
}

// 0x9DC590
void CICUser::SetSiegeAuthority(BYTE byAuthority)
{
    m_bySiegeAuthority = byAuthority;
    const wchar_t* pszKey;
    switch (byAuthority)
    {
    case 0:
        m_strSiegeTitle.assign(L"");
        return;
    case SIEGE_COMMANDER:      pszKey = L"UIIT_STT_FORT_GUILD_COMMANDER";      break;
    case SIEGE_SUBCOMMANDER:   pszKey = L"UIIT_STT_FORT_GUILD_SUBCOMMANDER";   break;
    case SIEGE_BATTLEMANAGER:  pszKey = L"UIIT_STT_FORT_GUILD_BATTLEMANAGER";  break;
    case SIEGE_PRODUCTMANAGER: pszKey = L"UIIT_STT_FORT_GUILD_PRODUCTMANAGER"; break;
    case SIEGE_TRAINERMANAGER: pszKey = L"UIIT_STT_FORT_GUILD_TRAINERMANAGER"; break;
    case SIEGE_ENGINEER:       pszKey = L"UIIT_STT_FORT_GUILD_ENGINEER";       break;
    default:
        return;
    }
    const LWString* pText = TextTable_GetText(&g_nameTextTable, pszKey);
    LWString strTitle;
    WStringFromQuotedLine(&g_nameTextTable, &strTitle, pText->c_str());
    m_strSiegeTitle.assign(strTitle);
}

// 0x9DD040
void CICUser::SetStallOpen(int bOpen)
{
    if (bOpen)
    {
        if (!m_pStallModel)
        {
            m_pStallModel = new CCObjAnimation();
            // The stall item's visual, else the stall of the race (0 Chinese, 1 European).
            SItemDataView* pItem = m_dwStallItemId ? g_GlobalDataManager.GetItemData(m_dwStallItemId) : NULL;
            if (pItem)
            {
                m_pStallModel->LoadAnimationByName(&pItem->strVisualName, 1);
            }
            else
            {
                LString strModel;
                BYTE byRace = GetEffectiveReferenceData()->byCountry;   // slot 36
                if (byRace == 0)
                    strModel = "res\\item\\china\\item\\cj_store.bsr";
                else if (byRace == 1)
                    strModel = "res\\item\\europe\\item\\euro_streetstall01.bsr";
                m_pStallModel->LoadAnimationByName(&strModel, 1);
            }
            m_pStallModel->PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);
        }
        TryEnterState(kStateStall, 0);
        SetLabelText(&m_strStallName, kStallLabelColor);

        // The local character's pets sit down with it.
        if (IsKindOf(this, &g_CICPlayerClassMeta))
        {
            CCOSDataMgr* pCosData = reinterpret_cast<SCICPlayerView*>(g_pLocalPlayer)->pCosDataMgr;
            if (pCosData)
            {
                for (CCOSDataMgr::CosMap::iterator it = pCosData->m_mapCos.begin(); it != pCosData->m_mapCos.end(); ++it)
                {
                    if (!it->second)
                        continue;
                    CICharactor* pCos = static_cast<CICharactor*>(GetGidObject(it->first));
                    if (pCos && pCos->m_pAnimation->HasAnimation(&g_strDefaultAnimName, kCosStallAnimation, 1))
                        pCos->TryEnterState(kStateStall, 0);
                }
            }
        }
    }
    else
    {
        delete m_pStallModel;   // scalar deleting destructor (slot 0, flags 1) when set
        m_pStallModel = NULL;
        TryEnterState(kStateStand, 0);
        static const LWString s_strEmpty(L"");   // 0x00EF1BE0 (guard 0x00EF1BFC)
        SetLabelText(&s_strEmpty, 0xFFFFFFFF);

        if (IsKindOf(this, &g_CICPlayerClassMeta))
        {
            CCOSDataMgr* pCosData = reinterpret_cast<SCICPlayerView*>(g_pLocalPlayer)->pCosDataMgr;
            if (pCosData)
            {
                for (CCOSDataMgr::CosMap::iterator it = pCosData->m_mapCos.begin(); it != pCosData->m_mapCos.end(); ++it)
                {
                    if (it->second && GetGidObject(it->first))
                        static_cast<CICharactor*>(GetGidObject(it->first))->TryEnterState(kStateStand, 0);
                }
            }
        }
    }
}

// 0x9DD620
void CICUser::SetHwanEffect(int bOn, int nParam, BYTE byLink)
{
    if (!bOn)
    {
        if (!byLink && !m_bHwanMode)
        {
            RemoveAttachedEntitiesWithId(kHwanEffectPlain);
            return;
        }
        if (m_byUnknown2C3 == 0)
            RemoveAttachedEntitiesWithId(ResolveNameToId(L"SYSTEM_CH_HWAN2MODE", NULL));
        else if (m_byUnknown2C3 == 1)
            RemoveAttachedEntitiesWithId(ResolveNameToId(L"SYSTEM_CH_HWAN2LINKMODE", NULL));
        return;
    }

    CIEntity* pDeco = g_pfnCreateSkillDeco();
    SDecoSkillView::From(pDeco)->dwFlagsFC |= 1;
    if (!byLink)
    {
        if (!m_bHwanMode)
            StartSkillActionById(pDeco, 0, this, kHwanEffectPlain, nParam, 0, 0);
        else
            StartSkillActionById(pDeco, 0, this, ResolveNameToId(L"SYSTEM_CH_HWAN2MODE", NULL), nParam, 0, 0);
    }
    else
    {
        // Link mode: every other party member gets the link-start effect carrying this user's GID.
        LVector<CIGIDObject*>::Type partyObjects;
        CCharacterDependentData_CollectPartyObjects(&g_charDependentDataView, &partyObjects);
        DWORD dwOwnGID = m_dwGID;
        BYTE byZero = 0;
        for (BYTE byIndex = 0; byIndex < partyObjects.size(); ++byIndex)
        {
            CIGIDObject* pMember = partyObjects[byIndex];
            if (pMember->m_dwGID == dwOwnGID)
                continue;
            CMsgStreamBuffer params;
            params.BeginWrite();
            params.WriteBytes(&dwOwnGID, 4);
            params.WriteBytes(&byZero, 1);
            params.BeginRead();
            CIEntity* pLinkDeco = g_pfnCreateSkillDeco();
            BeginSkillAction(pLinkDeco, 0, pMember, ResolveNameToId(L"SYSTEM_CH_HWAN2LINK_START", NULL), 0, &params, 0);
        }
        StartSkillActionById(pDeco, 0, this, ResolveNameToId(L"SYSTEM_CH_HWAN2LINKMODE", NULL), nParam, 0, 0);
    }
    AddAttachedEntity(pDeco);
}

// 0x9DD8A0
bool CICUser::IsGuildAtWar()
{
    if (!m_pGuild || !m_pGuild->dwGuildId)
        return false;
    return g_guildWarMap.find(m_pGuild->dwGuildId) != g_guildWarMap.end();
}

// 0x9DD8F0
BYTE CICUser::GetCombatRelationFlags()
{
    BYTE byFlags = 0;
    if (CICPlayer_QuerySiegeFortress(g_pLocalPlayer) && IsLocalInSiegeFortress())
        byFlags = RELATION_SIEGE;
    if (IsPvpCapeWorn(m_byPvpCape))
        byFlags |= RELATION_PVP_CAPE;
    if (GetObjectKind() != KIND_DEFAULT)
        byFlags |= RELATION_JOB;
    if (IsGuildAtWar())
        byFlags |= RELATION_GUILD_WAR;
    return byFlags;
}

// 0x9DDB00
void CICUser::UpdateNameEffects()
{
    BYTE byEffects = m_byNameEffects;
    if (m_byAppliedNameEffects != byEffects)
    {
        m_byAppliedNameEffects = byEffects;
        if (byEffects & NAME_PVP_CAPE)
        {
            if (m_byPvpCape >= 1 && m_byPvpCape <= PVP_CAPE_YELLOW)
                SetAttachedEffect(kEffectPvpCapeFirst + m_byPvpCape - 1);
        }
        else if (byEffects & NAME_GUILD_WAR)
        {
            SetAttachedEffect(kEffectGuildWar);
        }
        else if (byEffects & NAME_HOSTILE)
        {
            SetAttachedEffect(kEffectHostile);
        }
        else if (!m_dwUnknown828)
        {
            ClearAttachedEffect();
        }
    }

    // The wanted bits for the next frame: a PVP cape outside a siege, else a guild at war.
    if (IsPvpCapeWorn(m_byPvpCape) && !IsLocalInSiegeFortress())
    {
        m_byNameEffects |= NAME_PVP_CAPE;
        return;
    }
    m_byNameEffects &= ~NAME_PVP_CAPE;
    if (!IsGuildAtWar())
    {
        m_byNameEffects &= ~NAME_GUILD_WAR;
        return;
    }
    if (GetObjectKind() == KIND_DEFAULT && !IsLocalInSiegeFortress())
        m_byNameEffects |= NAME_GUILD_WAR;
}

// --- the model forwarders -----------------------------------------------------------------------------

// 0x9DAF50
DWORD CICUser::GetEquipmentItem(int nSlot)
{
    return CCObjCharacter_GetEquipmentResourceId(m_pAnimation, nSlot);
}

// 0x9DAF70
void CICUser::SetEquipVisual(int nSlot, DWORD dwItemId, BYTE byPlus)
{
    CCObjCharacter_SetEquipVisual(m_pAnimation, nSlot, dwItemId, byPlus, 0);
}

// 0x9DAF80
void CICUser::ApplyItemVisualChange(DWORD dwItemId)
{
    CCObjCharacter_ApplyItemVisualChange(m_pAnimation, dwItemId);
}

// 0x9DAF90
void CICUser::RemoveItemVisuals(DWORD dwItemId)
{
    CCObjCharacter_RemoveItemVisuals(m_pAnimation, dwItemId);
}

// 0x9DAFA0
void CICUser::ResetEquipment()
{
    CCObjCharacter_ResetEquipment(m_pAnimation);
}

// --- module functions ------------------------------------------------------------------------------------

// 0x9DB5E0
int GetEquipSlotFromTypeId(WORD wTypeId)
{
    if (IsEquipItem(wTypeId))
    {
        // The armour classes (TID3 1, 2, 3, 9, 10, 11): the body part by TID4.
        int nTid3 = GetTid3(wTypeId);
        if (nTid3 == 2 || nTid3 == 3 || nTid3 == 1 || nTid3 == 10 || nTid3 == 11 || nTid3 == 9)
        {
            switch (GetTid4(wTypeId))
            {
            case 1: return 0;   // head
            case 2: return 2;   // shoulders
            case 3: return 1;   // chest
            case 4: return 4;   // legs
            case 5: return 3;   // hands
            case 6: return 5;   // feet
            default: break;
            }
        }
    }
    if (!(wTypeId & 0x0002) && (wTypeId & 0x001C) == 0x000C && (wTypeId & 0x0060) == 0x0020 && GetTid3(wTypeId) == 6)
        return 6;           // weapon
    if (IsShieldItemTypeId(&wTypeId))
        return 7;
    if (IsEquipItem(wTypeId) && GetTid3(wTypeId) == 7)
        return 8;           // job suit
    if (IsAccessoryOfKind(wTypeId, 1))
        return 9;           // earring
    if (IsAccessoryOfKind(wTypeId, 2))
        return 10;          // necklace
    return IsAccessoryOfKind(wTypeId, 3) ? 11 : -1;   // ring
}

// 0x9DB8B0
BYTE CICUser::GetJobKindFromItem(DWORD dwItemId)
{
    if (!dwItemId)
        return KIND_DEFAULT;
    const SItemDataView* pItem = g_GlobalDataManager.GetItemData(dwItemId);
    WORD wType = pItem->wPackedTypeId;   // BUG(CL-1024): not null-checked
    if (IsEquipItem(wType) && GetTid3(wType) == 7 && GetTid4(wType) == 3)
        return 3;
    if (IsTypeId_3_1_7_1(pItem))
        return 1;
    return IsTypeId_3_1_7_2(pItem) ? 2 : KIND_DEFAULT;
}

// 0x9DAE10
bool CICUser::IsInEventOrSiege()
{
    // The original takes the region id of the asking character and does not use it.
    if (!g_pLocalPlayer)
        return false;
    if (AsUser(g_pLocalPlayer)->m_byEventTeam != kNoTeam)
        return true;
    return IsLocalInSiegeFortress();
}

// 0x9DBD10
void CICUser::UpdateAllUserNameColors()
{
    typedef CClassLink<CICharactor> CharLink;
    for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
    {
        CICharactor* pChar = CONTAINING_RECORD(pLink, CICharactor, m_charLink);
        if (IsKindOf(pChar, &g_CICUserClassMeta))
            pChar->UpdateNameColor();
    }
}

// 0x9DB020 / 0x9DB040
void CICUser::UpdateNameColorByName(const LWString& strName)
{
    CICharactor* pChar = static_cast<CICharactor*>(GetGidObjectByName(strName));
    if (pChar)
        pChar->UpdateNameColor();
}

// 0x9DCEB0
void CICUser::UpdateListedNameColors()
{
    LList<LWString>::Type& names = g_charDependentDataView.listedNames;
    for (LList<LWString>::Type::iterator it = names.begin(); it != names.end(); ++it)
    {
        CICharactor* pChar = static_cast<CICharactor*>(GetGidObjectByName(*it));
        if (pChar)
            pChar->UpdateNameColor();
    }
}

// 0x9DCF00
void CICUser::UpdateListedNameColorsAndReset()
{
    LList<LWString>::Type& names = g_charDependentDataView.listedNames;
    for (LList<LWString>::Type::iterator it = names.begin(); it != names.end(); ++it)
    {
        CICharactor* pChar = static_cast<CICharactor*>(GetGidObjectByName(*it));
        if (!pChar)
            continue;
        pChar->UpdateNameColor();
        if (!pChar->m_byPkState && !pChar->CanAttack(0))
            pChar->SetNameColor(0xFFFFFFFF);
    }
}
