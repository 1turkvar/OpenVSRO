#include "NavMesh_new/RegionManagerBody.h"   // IRegionManager / g_pRegionManager (winsock2.h before windows.h)
#include "CICPlayer.h"
#include <new>                                  // placement new
#include <stdlib.h>                             // rand
#include <math.h>                               // sqrt
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "EngineCommon/MemPool.h"               // CMemPool (the absorption particle pool)
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CCObjAnimation.h"                     // m_pAnimation (SetAnimationBlendTime)
#include "ICompoundObj.h"                       // the engine model (opacity, bones, transform)
#include "CCOSDataMgr.h"                        // m_pCosDataMgr
#include "SQuestInfo.h"                         // the quest records of the spawn packet
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "stAbsorptionParticle.h"
#include "SQuestStateRecord.h"
#include "SQuestStateView.h"
#include "SQuestManagerView.h"
#include "SPlayerSkillLists.h"
#include "SSkillWndView.h"
#include "SFrPvpWndView.h"
#include "SCharDependentDataView.h"
#include "SGInterfaceView.h"
#include "SWorldView.h"
#include "SRenderContextView.h"
#include "SSoundManagerView.h"
#include "SNavCellView.h"
#include "SInteriorManagerView.h"
#include "SGameProcessView.h"
#include "SActiveContextView.h"
#include "SDistanceIndexView.h"

// --- module globals of ICPlayer.cpp (defined here) ---------------------------------------------------
CICPlayer* g_pLocalPlayer      = NULL;   // 0x00EEF5EC
DWORD      g_dwLocalPlayerGID  = 0;      // 0x00EEF5E8
// The absorption particle pool (tag "S10002").
CMemPool<0x5331303030320000ui64, stAbsorptionParticle, 100, 1> g_poolAbsorptionParticle;   // 0x00EF1AF0

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
extern BYTE  g_CICPlayerClassMeta;       // 0x00EF1B44  (slot 0, 0x9DA6B0)
extern DWORD g_CICPlayerClassId;         // 0x00EF1B50  (slot 1, 0x9DA6C0)
extern BYTE  g_CICharactorClassMeta;     // 0x00EF1A5C  CICharactor
extern BYTE  g_CICUserClassMeta;         // 0x00EF1BC0  CICUser
extern BYTE  g_CICNPCClassMeta;          // 0x00EF1AC4  CICNPC

extern SGInterfaceView*   g_pCGInterface;        // 0x0110F80C
extern SWorldView         g_worldView;           // 0x01101950 (inlined accessor 0x9EDD60)
extern SRenderContextView g_renderContextView;   // 0x01112FB0
extern DWORD g_dwAnimOwnerCtx;                   // 0x0110F7F8  elapsed milliseconds of this frame
extern float g_fFrameElapsed;                    // 0x0110F7FC  elapsed seconds of this frame
extern WORD  g_wOriginRegionId;                  // 0x00EEF68C  the region the world coordinates start in
extern void* g_pTerrainLightInfo;                // 0x0110F810  the terrain / region manager (unported)

class CEntityManager;
extern CEntityManager* g_pEntityManager;         // 0x0110F7D8

// The gold of the local character (read by LoadReferenceData, handed to the inventory).
extern ULONGLONG g_qwGold;                       // 0x00EF1AE8
// The name of the bone the absorption particles fly to (an LString global of the client).
extern LString g_strAbsorptionBone;              // 0x00EC4E0C
// Module statics of ICPlayer.cpp that OnDestroy / the constructor reset (no other reader in the dumps).
extern void* g_pPlayerScratch;                   // 0x00EF1B68  malloc'd; freed by OnDestroy
extern DWORD g_dwPlayerScratchSize;              // 0x00EF1B6C
extern WORD  g_wPlayerUnknownEF1B70;             // 0x00EF1B70
extern WORD  g_wPlayerUnknownEF1B72;             // 0x00EF1B72
extern WORD  g_wPlayerUnknownEF1B74;             // 0x00EF1B74
extern BYTE  g_byPlayerUnknownEF1B76;            // 0x00EF1B76
// The two distance indexes of OnTimer(TIMER_DISTANCE_INDEX) and the renderer's crowd flag (inlined
// setter 0xBBDB00).
extern SDistanceIndexView g_distanceToPlayerIndex;   // 0x00EC24C0
extern SDistanceIndexView g_distanceToCameraIndex;   // 0x00EC24E4
extern DWORD g_bManyCharacters;                      // 0x01113194

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
extern BYTE (__thiscall* IsKindOf)(CObj* pObject, const void* pClassMeta);                      // 0xB94B90
extern BYTE (__thiscall* IsExactKindOf)(CObj* pObject, const void* pClassMeta);                 // 0xB94B70
// The debug log (free, cdecl; owner '?').
extern void DebugLogPrintf(const char* pszFmt, ...);                                            // 0x49D640
// CSOItem (unported; CSOItem.h).
extern CSOItem* (__thiscall* CSOItem_Construct)(CSOItem* pItem);                                // 0x8BEF90
extern void (__thiscall* CSOItem_Destruct)(CSOItem* pItem);                                     // 0x8BEDD0
extern void (__thiscall* CSOItem_ScalarDeletingDestructor)(CSOItem* pItem, unsigned int nFlags); // 0x5D2CB0 (vtable slot 2)
extern void (__thiscall* CSOItem_Read)(CSOItem* pItem, CMsgStreamBuffer* pMsg, int nFlag);      // 0x8BE4F0
extern void* (__thiscall* CSOItem_GetRefObjData)(CSOItem* pItem);                               // 0x8BA440
// CQuestManager (unported; receiver = m_pQuestManager).
extern CQuestManager* (__thiscall* CQuestManager_Construct)(void* pMemory);                     // 0x8BA070
extern void (__thiscall* CQuestManager_ClearQuests)(CQuestManager* pMgr);                       // 0x8B8F00
extern void (__thiscall* CQuestManager_AddObjectiveId)(CQuestManager* pMgr, DWORD dwId);        // 0x8B9910
extern void (__thiscall* CQuestManager_AddQuest)(CQuestManager* pMgr, SQuestInfo* pInfo);       // 0x8BA1F0
extern void (__thiscall* CQuestManager_UpdateQuestState)(CQuestManager* pMgr, BYTE byKind, DWORD dwQuestId,
                                                         SQuestStateRecord* pRecord);           // 0x8B9B00
extern SQuestStateView* (__thiscall* CQuestManager_FindActiveQuest)(CQuestManager* pMgr, DWORD dwGID); // 0x8B9150
extern void (__thiscall* SQuestInfo_ReadFromPacket)(SQuestInfo* pInfo, CMsgStreamBuffer* pMsg); // 0x8B94D0
// CGlobalDataManager members (unported; receiver = g_GlobalDataManager).
extern void (__thiscall* CGlobalDataManager_AssignItemGroupIds)(CGlobalDataManager* pMgr);      // 0x941140
extern void (__thiscall* CGlobalDataManager_AssignShopIdsToItems)(CGlobalDataManager* pMgr);    // 0x9413F0
extern void (__thiscall* CGlobalDataManager_BuildSkillData)(CGlobalDataManager* pMgr, SPlayerSkillLists* pLists); // 0x9512E0 (index sub_9512E0)
extern void* (__thiscall* CGlobalDataManager_FindMasteryRecordByByteKey)(CGlobalDataManager* pMgr, DWORD dwId); // 0x937010
struct SSkillDataView;
extern SSkillDataView* (__thiscall* FindSkillDataOnDemand)(CGlobalDataManager* pMgr, DWORD dwSkillId); // 0x93F250
extern BYTE  (__thiscall* CGlobalDataManager_GetFlagBit0At1460)(CGlobalDataManager* pMgr, BYTE byFortress); // 0x939A60
extern LWString* (__thiscall* CGlobalDataManager_FindMapEntryTextByNames)(CGlobalDataManager* pMgr, LWString* pOut,
                                                                          WORD wAreaId, LWString strTable); // 0x938A70
extern BYTE  (__thiscall* CGlobalDataManager_FindMapCategoryIdByName)(CGlobalDataManager* pMgr, LWString strName); // 0x927350
extern void  (__thiscall* CGlobalDataManager_SetControllerFlags)(CGlobalDataManager* pMgr, DWORD dwLow, DWORD dwHigh); // 0x8CBC20
// CCharacterDependentData members (unported; receiver = g_charDependentDataView).
extern void (__thiscall* CCharacterDependentData_ClearReferenceFlags)(SCharDependentDataView* pData); // 0x998640
extern void (__thiscall* CCharacterDependentData_ClearAllGuildData)(SCharDependentDataView* pData);   // 0x9990F0
extern void (__thiscall* CCharacterDependentData_AppendReferenceFlagWord)(SCharDependentDataView* pData, DWORD dwKey,
                                                                          DWORD dwFlag);       // 0x99BFF0
// CGInterface members (unported; receiver = g_pCGInterface).
class CIFMainPopup;
class CIFInventory;
class CIFAction;
class CNIFUnderMenuBar;
class CAutoPotion;
extern void (__thiscall* CGInterface_RefreshCameraAndWorldMap)(SGInterfaceView* pIface, int nArg, BYTE byArg); // 0x777A70
extern void (__thiscall* CGInterface_TranslateCameraTarget)(SGInterfaceView* pIface, const D3DXVECTOR3* pOffset); // 0x783610
extern void (__thiscall* CGInterface_SetFortressReviveCount)(SGInterfaceView* pIface, int nCount); // 0x781120
extern void (__thiscall* CGInterface_ToggleFrPvpWnd)(SGInterfaceView* pIface, BYTE bOpen);      // 0x799CC0
extern void (__thiscall* SetAutoFlagNotifyWnd11)(SGInterfaceView* pIface, BYTE byHwanCount, int nZero); // 0x778AE0
extern CIFMainPopup*     (__thiscall* CGInterface_GetMainPopup)(SGInterfaceView* pIface);       // 0x798D00 (window 25)
extern CNIFUnderMenuBar* (__thiscall* CGInterface_GetUnderMenuBar)(SGInterfaceView* pIface);    // 0x7994E0 (window 175)
extern SFrPvpWndView*    (__thiscall* CGInterface_GetFrPvpWnd)(SGInterfaceView* pIface);        // 0x799A10 (window 187)
// CIFMainPopup panels (each asserts its panel exists; IFMainPopup.cpp 282 / 294 / 300).
extern CIFInventory*  (__thiscall* CIFMainPopup_GetInventory)(CIFMainPopup* pPopup);            // 0x6A1D20
extern SSkillWndView* (__thiscall* CIFMainPopup_GetSkillWnd)(CIFMainPopup* pPopup);             // 0x6A1D80
extern CIFAction*     (__thiscall* CIFMainPopup_GetActionWnd)(CIFMainPopup* pPopup);            // 0x6A1DB0
extern void (__thiscall* CIFInventory_InitializeInventory)(CIFInventory* pInv, BYTE bySize, ULONGLONG qwGold); // 0x6B6620
extern void (__thiscall* ClearSkillData)(SPlayerSkillLists* pLists);                            // 0x6A98E0 (owner ?)
extern void (__thiscall* CIFSkill_RebuildMasteryCategories)(SSkillWndView* pSkill);             // 0x6AACF0
extern void (__thiscall* CIFAction_SetActionIcon)(CIFAction* pAction, int nIcon);               // 0x6A3FB0
extern void (__thiscall* CNIFUnderMenuBar_UpdateActionShortcutIcons)(CNIFUnderMenuBar* pBar, int nEvent); // 0x60C600
// The cape buttons of the free-PVP window (free; receiver = SFrPvpWndView::pCapeButtons).
extern void (__thiscall* SetGameMenuBtnState0)(void* pButtons, BYTE bOn);                       // 0x5A5330
extern void (__thiscall* SetGameMenuBtnState1)(void* pButtons, BYTE bOn);                       // 0x5A5350
extern void (__thiscall* SetGameMenuBtnState2)(void* pButtons, BYTE bOn);                       // 0x5A5370
extern void (__thiscall* SetGameMenuBtnState3)(void* pButtons, BYTE bOn);                       // 0x5A5390
extern void (__thiscall* SetGameMenuBtnState4)(void* pButtons, BYTE bOn);                       // 0x5A53B0
extern void (__thiscall* SetFiveButtonsState)(void* pButtons, BYTE bOn);                        // 0x5A54E0
// CMessageBoxManager::CreateMessageBox (unported; receiver = the CGInterface member +0x748).
extern void (__thiscall* CMessageBoxManager_CreateMessageBox)(void* pMgr, SGInterfaceView* pOwner, int nType,
                                                              BYTE byParam, DWORD dwGID, LWString strText); // 0x6EC5D0
// CAutoPotion::UpdatePotionThreshold (unported; nKind 0 = HP, 1 = MP).
extern void (__thiscall* CAutoPotion_UpdatePotionThreshold)(CAutoPotion* pPotion, int nKind);   // 0x82CDB0
// The movement-mode request (free, cdecl).
extern void SendPacket704F(BYTE byMode);                                                        // 0x81E750
// CEntityManager::DeferEntityRemoval (unported).
extern void (__thiscall* CEntityManager_DeferEntityRemoval)(CEntityManager* pManager, CIEntity* pEntity); // 0xBA3770
// The absorption trajectory (owner unresolved; STrajectory.h).
extern void (__thiscall* STrajectory_Initialize)(STrajectory* pTraj, const Vector3* pFrom, const Vector3* pTo,
                                                 float fAngle, float fArg4, float fArg5);       // 0x9EAAA0
extern int  (__thiscall* STrajectory_Update)(STrajectory* pTraj, DWORD dwElapsedMs);            // 0x9EAC50
extern void (__thiscall* STrajectory_Translate)(STrajectory* pTraj, const Vector3* pOffset);    // 0x9EB080
// The weather objects follow a region change (free; receiver = g_pGameProcess->pWeatherObjects).
extern void (__thiscall* TranslateWeatherObjects)(void* pWeather, const D3DXVECTOR3* pOffset);  // 0xA42D70
// Load a region and its neighbours (free in the index; receiver = g_pTerrainLightInfo).
extern void (__thiscall* RequestGlyphWithNeighbors)(void* pTerrain, WORD wRegionId, int nOne);  // 0xAA2190
// Insert a key into a distance index (lib code; returns the node, the caller stores its value).
extern SDistanceIndexNode* (__thiscall* DistanceIndex_Insert)(SDistanceIndexView* pIndex, const DWORD* pKey); // 0x84A350

namespace
{
    const char s_szPlayerFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\ICPlayer.cpp";
    // The IEntity.h assertion of ClearPlayerAttachedEntities (Korean, CP949): "wrong destructor call
    // (only entities created with CreateEntityIC may use DestroyEntityIC)".
    const char s_szEntityHeader[] = "d:\\vss-od\\jmx_library\\gfx\\gfxmainframe\\IEntity.h";
    const char s_szWrongDestroy[] =
        "\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xc4\xb1\xab\xc0\xda \xc8\xa3\xc3\xe2\xc0\xcc\xb4\xd9.\n"
        "(CreateEntityIC \xc0\xcc\xbf\xeb\xc7\xd1 \xbb\xfd\xbc\xba\xb8\xb8 DestroyEntityIC\xb8\xa6 "
        "\xbb\xe7\xbf\xeb\xc7\xd8\xbe\xdf\xc7\xd1\xb4\xd9.";
    // SetWorldPosition's logs (Korean, CP949): "crossed the region.[%d x %d]" and "cannot find the
    // cell in the dungeon".
    const char s_szRegionCrossed[] = "\xb8\xae\xc1\xaf \xb0\xc7\xb3\xd4\xb4\xd9.[%d x %d]";
    const char s_szNoDungeonCell[] =
        "\xb4\xf8\xc1\xaf\xbf\xa1\xbc\xad Cell \xc0\xbb \xc3\xa3\xc0\xbb\xbc\xf6 \xbe\xf8\xb4\xd9";
    // ReadSpawnData's log (Korean, CP949 "appeared").
    const char s_szSpawned[] = "(%s[%d]) \xb3\xaa\xc5\xb8\xb3\xb2 [%d x %d] [%f,%f,%f] [%f]";
    // The name of the preview character (L"\uC2E4\uD06C \uB85C\uB4DC", "Silk Road").
    const wchar_t s_szPreviewName[] = L"\xC2E4\xD06C \xB85C\xB4DC";

    const DWORD kDeathMessageDelayMs = 3000;
    const DWORD kNameColorDelayMs    = 3000;
    const BYTE  kTranslucentAlpha    = 80;      // visibility mode 4 / stealth
    const BYTE  kOpaqueAlpha         = 255;
    const BYTE  kStateDeathBit       = 0x02;    // m_wActiveStates bit of state 1
    const BYTE  kStateSitBit         = 0x04;    // m_wActiveStates bit of state 2
    const int   kVisibilityTranslucent = 4;
    const int   kStateDeath          = 1;
    const int   kCrowdCharacterCount = 100;     // g_bManyCharacters from this many characters on
    const int   kDistanceIndexLimit  = 10000;
    const int   kIconFreePvpOff      = 84;
    const int   kIconFreePvpOn       = 85;
    const DWORD kAttachedEffectCape  = 0x8000002B;  // + cape 1..5
    const int   kFortressReviveCount = 15;
    const int   kInventoryEquipSlots = 13;      // the spawn's inventory size counts the 13 equipment slots
    const WORD  kRegionDungeonBit    = 0x8000;
    const float kAreaExtent          = 920.0f;
    const float kParticleRaise       = 10.0f;   // the target without a bone: the model position + 10 up
    const BYTE  kGameStateNoArea     = 6;
    const BYTE  kPreviewRegionX      = 70;
    const BYTE  kPreviewRegionY      = 70;

    float Distance(const D3DXVECTOR3& a, const D3DXVECTOR3& b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        float dz = a.z - b.z;
        return (float)sqrt(dy * dy + dx * dx + dz * dz);
    }

    CObjChild* GetInterfaceObject()
    {
        // CGInterface derives from CObjChild at +0 (the view only names its fields).
        return reinterpret_cast<CObjChild*>(g_pCGInterface);
    }

    ICompoundObj* ModelOf(CICharactor* pChar)
    {
        return pChar->m_pAnimation->m_pAnim;
    }

    // The slot-14 argument is the region-change offset (see CICPlayer.h).
    const Vector3* SlotArgToOffset(int nArg)
    {
        return reinterpret_cast<const Vector3*>(nArg);
    }
    int OffsetToSlotArg(const D3DXVECTOR3* pOffset)
    {
        return reinterpret_cast<int>(pOffset);
    }
}

// =====================================================================================================
// Lifecycle
// =====================================================================================================

// 0x9DA6D0
CICPlayer::CICPlayer()
{
    // CICUser base (0x9DBF50); the strings, maps, the buff list, the particle vector and the set are
    // default-constructed; the equipment items are CSOItem objects (eh vector constructor iterator).
    for (int i = 0; i < EQUIP_SLOT_COUNT; ++i)
        CSOItem_Construct(&m_aEquipItems[i]);

    DebugLogPrintf("CICPlayer::CICPlayer()");
    g_pLocalPlayer = this;
    m_dwUnknown848 = 0;
    ResetPendingAction();

    m_bFadeOut          = FADE_IN;
    m_fade.fUnknown18   = 0.5f;
    m_fade.fRate        = 2.0f;
    m_fade.nValue       = kOpaqueAlpha;
    m_fade.nEnd         = kOpaqueAlpha;
    m_fade.fT           = 1.0f;
    m_fade.nStart       = kOpaqueAlpha;
    m_fade.nRange       = 0;
    m_fade.bDone        = TRUE;
    m_dwUnknown20CC     = 0;

    void* pQuestMemory = operator new(0x40);
    m_pQuestManager = pQuestMemory ? CQuestManager_Construct(pQuestMemory) : NULL;
    m_pCosDataMgr = new CCOSDataMgr();

    for (int i = 0; i < EQUIP_SLOT_COUNT; ++i)
        m_abyEquipSlotIndex[i] = (BYTE)i;
    m_strCharName.clear();      // 0x4710A0
    m_strJobAlias.clear();
    m_dwJobData0        = 0;
    m_dwJobData1        = 0;
    m_dwJobData2        = 0;
    m_byMaxLevel        = 1;
    m_dwUnknown20DC     = 0;
    m_dwUnknown20E0     = 0;
    m_dwAccountId       = 0;
    g_wPlayerUnknownEF1B74 = 0;
    g_wPlayerUnknownEF1B72 = 0;
    g_wPlayerUnknownEF1B70 = 0;
    g_byPlayerUnknownEF1B76 = 0;
    m_byHwanOrbsInFlight = 0;
    m_byUnknown20D9     = 0;
    m_dwAreaId          = 0x00010001;
    m_dwUnknown20C0     = 0;
    m_dwUnknown20C4     = 0;
    m_dwUnknown20F8     = 0;
    m_dungeonState.byUnknown0 = 0;
    m_dungeonState.byUnknown1 = 0;
    m_dungeonState.byUnknown2 = 0;
    m_aDungeon[0].byUnknown0 = 0;
    m_aDungeon[0].dwUnknown1 = 0;
    m_aDungeon[0].byUnknown5 = 0;
    // The original zeroes the dungeon record once more as a dword + a word through g_pLocalPlayer
    // (which is this by now): no further effect.
    m_bFreePvpMode      = 0;
    m_byPvpCape         = PVP_CAPE_NONE;
}

// 0x9DA470
CICPlayer::~CICPlayer()
{
    ClearAvatarItems();
    DebugLogPrintf("CICPlayer::~CICPlayer()");
    ClearPlayerAttachedEntities();
    // The members tear themselves down (the particle vector frees only its buffer, the temporary
    // inventory map only its nodes); the equipment items are destroyed by the eh vector destructor
    // iterator; then ~CICUser (0x9DC120).
    for (int i = EQUIP_SLOT_COUNT - 1; i >= 0; --i)
        CSOItem_Destruct(&m_aEquipItems[i]);
}

// 0x9DAA40
CICPlayer* CICPlayer::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICPlayer));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICPlayer();
}

// 0x9D4910
void CICPlayer::DestroyObject(CICPlayer* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICPlayer();
        MemCacheFree(pObject);
    }
}

// 0x9D4990
bool CICPlayer::IsLocalPlayer(const CIGIDObject* pObject)
{
    return pObject == g_pLocalPlayer;
}

// 0x9DA6B0
void* CICPlayer::GetClassMetadataAddress()
{
    return &g_CICPlayerClassMeta;
}

// 0x9DA6C0
int CICPlayer::GetClassMetadataValue()
{
    return (int)g_CICPlayerClassId;
}

// 0x9D8450 (slot 8)
void CICPlayer::OnDestroy()
{
    DebugLogPrintf("CICPlayer::OnRelease()");
    g_pLocalPlayer = NULL;
    ClearTemporaryInventory();
    if (m_pQuestManager)
    {
        CQuestManager_ClearQuests(m_pQuestManager);
        SQuestManagerView* pQuests = SQuestManagerView::From(m_pQuestManager);
        pQuests->vfptr->DeletingDestructor(pQuests, 1);
        m_pQuestManager = NULL;
    }
    if (m_pCosDataMgr)
    {
        delete m_pCosDataMgr;   // scalar deleting destructor (slot 0, flags 1)
        m_pCosDataMgr = NULL;
    }
    if (g_pPlayerScratch)
    {
        free(g_pPlayerScratch);
        g_pPlayerScratch = NULL;
    }
    g_dwPlayerScratchSize   = 0;
    g_wPlayerUnknownEF1B74  = 0;
    g_wPlayerUnknownEF1B72  = 0;
    g_wPlayerUnknownEF1B70  = 0;
    g_byPlayerUnknownEF1B76 = 0;
    for (ParticleVector::iterator it = m_vecAbsorptionParticles.begin(); it != m_vecAbsorptionParticles.end(); ++it)
        g_poolAbsorptionParticle.Delete(*it);
    m_vecAbsorptionParticles.clear();
}

// =====================================================================================================
// Spawn
// =====================================================================================================

// 0x9D5A70 (slot 22)
void CICPlayer::LoadReferenceData(CMsgStreamBuffer* pMsg)
{
    CICUser::LoadReferenceData(pMsg);
    pMsg->ReadBytes(&m_byLevel, 1);
    pMsg->ReadBytes(&m_byMaxLevel, 1);
    pMsg->ReadBytes(&m_qwExpOffset, 8);
    pMsg->ReadBytes(&m_dwSkillExpOffset, 4);
    pMsg->ReadBytes(&g_qwGold, 8);
    pMsg->ReadBytes(&m_dwSkillPoints, 4);
    pMsg->ReadBytes(&m_wStatPoints, 2);
    pMsg->ReadBytes(&m_byHwanCount, 1);
    pMsg->ReadBytes(&m_dwGatheredExp, 4);
    pMsg->ReadBytes(&m_dwUnknown450, 4);
    pMsg->ReadBytes(&m_dwMana, 4);
    pMsg->ReadBytes(&CICUser::s_bySpawnNameFlags, 1);
    pMsg->ReadBytes(&m_byDailyPK, 1);
    pMsg->ReadBytes(&m_wTotalPK, 2);
    pMsg->ReadBytes(&m_dwPKPenaltyPoint, 4);
    m_byHwanCountTarget = m_byHwanCount;
    pMsg->ReadBytes(&CICUser::s_bySpawnHwanLevel, 1);
    pMsg->ReadBytes(&m_byPvpCape, 1);

    SetHealth(m_dwUnknown450);
    SetMaxHealth(g_charDependentDataView.dwMaxHealth);
    SetMaxMana(g_charDependentDataView.dwMaxMana);
    SetStrength(g_charDependentDataView.wStrength);
    SetIntellect(g_charDependentDataView.wIntellect);
}

// 0x9D9A80 (slot 25)
void CICPlayer::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    LoadReferenceData(pMsg);
    CGlobalDataManager_AssignItemGroupIds(&g_GlobalDataManager);

    // The inventory: its size, then the equipment (slots 0..12) and the inventory items.
    BYTE byInventorySize;
    BYTE byItemCount;
    pMsg->ReadBytes(&byInventorySize, 1);
    pMsg->ReadBytes(&byItemCount, 1);
    m_byInventorySize = (BYTE)(byInventorySize - kInventoryEquipSlots);
    if (!m_mapTempInvenItem.empty() && !BSAssertDialog(487, s_szPlayerFile, "m_mapTempInvenItem.empty()"))
        __debugbreak();
    for (int i = 0; i < byItemCount; ++i)
    {
        BYTE bySlot;
        pMsg->ReadBytes(&bySlot, 1);
        if (bySlot < EQUIP_SLOT_COUNT)
        {
            CSOItem* pItem = &m_aEquipItems[bySlot];
            CSOItem_Read(pItem, pMsg, 1);
            SetEquipVisual(bySlot, pItem->dwRefItemId, pItem->byOptLevel);
        }
        else
        {
            void* pMemory = MemCacheAlloc(sizeof(CSOItem));
            CSOItem* pItem = pMemory ? CSOItem_Construct(static_cast<CSOItem*>(pMemory)) : NULL;
            CSOItem_Read(pItem, pMsg, 1);
            m_mapTempInvenItem.insert(ItemMap::value_type((BYTE)(bySlot - kInventoryEquipSlots), pItem));
        }
    }
    CIFMainPopup* pPopup = CGInterface_GetMainPopup(g_pCGInterface);
    CIFInventory_InitializeInventory(CIFMainPopup_GetInventory(pPopup), m_byInventorySize, g_qwGold);

    // The avatar items.
    if (!m_mapAvatarItem.empty() && !BSAssertDialog(511, s_szPlayerFile, "m_mapAvatarItem.empty()"))
        __debugbreak();
    BYTE byAvatarSize;
    BYTE byAvatarCount;
    pMsg->ReadBytes(&byAvatarSize, 1);   // not used
    pMsg->ReadBytes(&byAvatarCount, 1);
    for (int i = 0; i < byAvatarCount; ++i)
    {
        BYTE bySlot;
        pMsg->ReadBytes(&bySlot, 1);
        void* pMemory = MemCacheAlloc(sizeof(CSOItem));
        CSOItem* pItem = pMemory ? CSOItem_Construct(static_cast<CSOItem*>(pMemory)) : NULL;
        CSOItem_Read(pItem, pMsg, 1);
        CSOItem_GetRefObjData(pItem);   // result not used
        m_mapAvatarItem.insert(ItemMap::value_type(bySlot, pItem));
        ApplyItemVisualChange(pItem->dwRefItemId);
    }
    m_movement.SetActive(1);

    // The masteries and skills.
    SSkillWndView* pSkillWnd = CIFMainPopup_GetSkillWnd(CGInterface_GetMainPopup(g_pCGInterface));
    SPlayerSkillLists* pLists = &pSkillWnd->lists;
    ClearSkillData(pLists);
    ReadSkillLists(pLists, pMsg);
    CGlobalDataManager_BuildSkillData(&g_GlobalDataManager, pLists);
    CGlobalDataManager_AssignShopIdsToItems(&g_GlobalDataManager);
    CIFSkill_RebuildMasteryCategories(CIFMainPopup_GetSkillWnd(CGInterface_GetMainPopup(g_pCGInterface)));

    ReadQuestData(pMsg);

    // The reference flags: (key, unused, flag) triples.
    CCharacterDependentData_ClearReferenceFlags(&g_charDependentDataView);
    DWORD dwFlagCount;
    pMsg->ReadBytes(&dwFlagCount, 4);
    for (DWORD i = 0; i < dwFlagCount; ++i)
    {
        DWORD dwKey;
        DWORD dwUnused;
        DWORD dwFlag;
        pMsg->ReadBytes(&dwKey, 4);
        pMsg->ReadBytes(&dwUnused, 4);
        pMsg->ReadBytes(&dwFlag, 4);
        CCharacterDependentData_AppendReferenceFlagWord(&g_charDependentDataView, dwKey, dwFlag);
    }

    ReadSpawnPosition(pMsg);
    LString strName = GetNarrowName();
    DebugLogPrintf(s_szSpawned, strName.c_str(), m_byLevel, (BYTE)m_wSpawnRegionId, (BYTE)(m_wSpawnRegionId >> 8),
                   (double)m_vSpawnPos.x, (double)m_vSpawnPos.y, (double)m_vSpawnPos.z, (double)m_fSpawnAngle);

    g_worldView.vfptr->SetCurrentInterior(&g_worldView, 0);
    LoadReferenceModel(0);
    UpdateModelHeight();
    ApplyHostileAndNameFlags(CICUser::s_bySpawnNameFlags);
    for (DWORD dwTimer = 27; dwTimer <= 31; ++dwTimer)
        GetInterfaceObject()->KillTimer(dwTimer);
    SFrPvpWndView* pFrPvp = CGInterface_GetFrPvpWnd(g_pCGInterface);
    if (pFrPvp && pFrPvp->pCapeButtons)
        SetFiveButtonsState(CGInterface_GetFrPvpWnd(g_pCGInterface)->pCapeButtons, 1);

    // The free PVP state of the cape.
    if (m_byPvpCape == PVP_CAPE_NONE || m_byPvpCape == 0)
    {
        SetFreePvpIcons(kIconFreePvpOff);
        m_bFreePvpMode = 0;
    }
    else if (m_byPvpCape <= PVP_CAPE_YELLOW)
    {
        SetFreePvpIcons(kIconFreePvpOn);
        m_bFreePvpMode = 1;
        g_pLocalPlayer->SetAttachedEffect((int)(kAttachedEffectCape + m_byPvpCape));
        CGInterface_ToggleFrPvpWnd(g_pCGInterface, m_bFreePvpMode);
        SetCapeMenuButton(m_byPvpCape);
    }

    ModelOf(this)->SetPrimaryFlag(1);
    ApplySpawnPosition();
    SetCharName(m_strName);
    if (GetObjectKind() != KIND_DEFAULT)
    {
        LWString strAlias = GetJobAlias();
        SetName(&strAlias, 1);
    }
    RegisterNameMapping(m_strName);

    ULONGLONG qwControllerFlags = 0;
    pMsg->ReadBytes(&qwControllerFlags, 8);
    CGlobalDataManager_SetControllerFlags(&g_GlobalDataManager, (DWORD)qwControllerFlags,
                                          (DWORD)(qwControllerFlags >> 32));
    if ((qwControllerFlags & 1) == 0)
        m_byUnknown20D9 = 1;
    CCharacterDependentData_ClearAllGuildData(&g_charDependentDataView);
    pMsg->ReadBytes(&m_dwAccountId, 4);
    pMsg->ReadBytes(&m_byAccountFlags, 1);
    if (g_pCGInterface)
        SetAutoFlagNotifyWnd11(g_pCGInterface, m_byHwanCount, 0);
    KillTimer(TIMER_NAME_COLORS);
    AddTimer(TIMER_NAME_COLORS, kNameColorDelayMs);
}

// 0x9D92B0
void CICPlayer::ReadSkillLists(SPlayerSkillLists* pLists, CMsgStreamBuffer* pMsg)
{
    // Each list: a byte (ignored), then entries while the next "more" byte is not 2.
    BYTE byMore;
    pMsg->ReadBytes(&byMore, 1);
    pMsg->ReadBytes(&byMore, 1);
    while (byMore != 2)
    {
        SSkillListEntry* pEntry = new SSkillListEntry;
        pEntry->pRecord = NULL;
        pEntry->dwId    = 0;
        pEntry->byLevel = 1;
        pMsg->ReadBytes(&pEntry->dwId, 4);
        pMsg->ReadBytes(&pEntry->byLevel, 1);
        pMsg->ReadBytes(&byMore, 1);
        pEntry->pRecord = CGlobalDataManager_FindMasteryRecordByByteKey(&g_GlobalDataManager, pEntry->dwId);
        pLists->masteries.insert(SPlayerSkillLists::EntryMap::value_type(pEntry->dwId, pEntry));
    }
    pMsg->ReadBytes(&byMore, 1);
    pMsg->ReadBytes(&byMore, 1);
    while (byMore != 2)
    {
        SSkillListEntry* pEntry = new SSkillListEntry;
        pEntry->pRecord = NULL;
        pEntry->dwId    = 0;
        pEntry->byLevel = 1;
        pMsg->ReadBytes(&pEntry->dwId, 4);
        pMsg->ReadBytes(&pEntry->byLevel, 1);
        pMsg->ReadBytes(&byMore, 1);
        pEntry->pRecord = FindSkillDataOnDemand(&g_GlobalDataManager, pEntry->dwId);
        pLists->skills.insert(SPlayerSkillLists::EntryMap::value_type(pEntry->dwId, pEntry));
    }
}

// 0x9D9830
void CICPlayer::ReadQuestData(CMsgStreamBuffer* pMsg)
{
    // The objective ids.
    WORD wObjectiveCount;
    pMsg->ReadBytes(&wObjectiveCount, 2);
    for (int i = 0; i < wObjectiveCount; ++i)
    {
        DWORD dwId;
        pMsg->ReadBytes(&dwId, 4);
        CQuestManager_AddObjectiveId(GetQuestManager(), dwId);
    }

    // The quests.
    BYTE byQuestCount;
    pMsg->ReadBytes(&byQuestCount, 1);
    for (int i = 0; i < byQuestCount; ++i)
    {
        SQuestInfo info;
        pMsg->ReadBytes(&info.m_questId, 4);
        SQuestInfo_ReadFromPacket(&info, pMsg);
        CQuestManager_AddQuest(m_pQuestManager, &info);
    }

    // The quest states.
    BYTE byStateCount;
    pMsg->ReadBytes(&byStateCount, 1);
    for (int i = 0; i < byStateCount; ++i)
    {
        SQuestStateRecord record;
        record.adwPosition[2] = 0;
        record.adwPosition[1] = 0;
        record.adwPosition[0] = 0;
        record.byFlags        = 0;
        record.dwExtra        = 0;
        DWORD dwQuestId;
        pMsg->ReadBytes(&dwQuestId, 4);
        pMsg->ReadBytes(&record.byFlags, 1);
        pMsg->ReadBytes(&record.byState, 1);
        pMsg->ReadBytes(&record.wValue, 2);
        if (m_wRegionId & kRegionDungeonBit)
        {
            pMsg->ReadBytes(&record.adwPosition[0], 2);
            pMsg->ReadBytes(&record.adwPosition[1], 2);
            pMsg->ReadBytes(&record.adwPosition[2], 2);
        }
        else
        {
            pMsg->ReadBytes(record.adwPosition, 12);
        }
        if (record.byFlags & SQuestStateRecord::FLAG_HAS_EXTRA)
            pMsg->ReadBytes(&record.dwExtra, 4);
        UpdateQuestState(0, dwQuestId, &record);
    }
}

// 0x9D8E00
void CICPlayer::UpdateQuestState(BYTE byKind, DWORD dwQuestId, SQuestStateRecord* pRecord)
{
    CQuestManager_UpdateQuestState(GetQuestManager(), byKind, dwQuestId, pRecord);

    // Characters showing a quest mark lose it when their quest is gone.
    typedef CClassLink<CICharactor> CharLink;
    for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
    {
        CICharactor* pChar = CONTAINING_RECORD(pLink, CICharactor, m_charLink);
        if (pChar->m_byQuestMarkState && !CQuestManager_FindActiveQuest(m_pQuestManager, pChar->m_dwGID))
            pChar->UpdateStateEffect(0);
    }

    // The NPCs of the quests show their mark.
    SQuestManagerView::NpcQuestMap& npcQuests = SQuestManagerView::From(m_pQuestManager)->npcQuests;
    for (SQuestManagerView::NpcQuestMap::iterator it = npcQuests.begin(); it != npcQuests.end(); ++it)
    {
        CIGIDObject* pObject = GetGidObject(it->first);
        if (pObject && IsKindOf(pObject, &g_CICharactorClassMeta))
            static_cast<CICharactor*>(pObject)->UpdateStateEffect(1);
    }
}

// 0x9D53D0 (slot 27)
void CICPlayer::ApplySpawnPosition()
{
    RequestGlyphWithNeighbors(g_pTerrainLightInfo, m_wSpawnRegionId, 1);
    if (g_pGameProcess->nState != kGameStateNoArea)
    {
        D3DXVECTOR3 vExtent(kAreaExtent, 0.0f, kAreaExtent);
        g_worldView.vfptr->PrepareRegionArea(&g_worldView, m_wSpawnRegionId, &vExtent);
    }

    NavPlace place;
    place.dw00      = 0;
    place.dw04      = 0;
    place.wRegionID = m_wSpawnRegionId;
    place.w0A       = 0;     // not set by the original (stack residue)
    place.x         = m_vSpawnPos.x;
    place.y         = m_vSpawnPos.y;
    place.z         = m_vSpawnPos.z;
    m_movement.ApplyMovementPacket(&place);

    g_wOriginRegionId = m_wSpawnRegionId;
    m_fYaw      = m_fSpawnAngle;
    m_vWorldPos = m_vSpawnPos;   // the region is the world origin: world = region-local
    CICUser::ApplySpawnPosition();
}

// 0x9D6700
void CICPlayer::InitializePreview()
{
    walkSpeed = 20.0f;
    runSpeed  = 60.0f;
    m_byAccountFlags   = 1;
    moveDest.runFlag   = 1;
    m_byLevel          = 1;
    m_byMaxLevel       = 1;
    m_qwExpOffset      = 1;
    m_dwSkillExpOffset = 0;
    m_dwSkillPoints    = 0;
    m_wStatPoints      = 0;
    m_byHwanCount      = 0;
    m_dwGatheredExp    = 0;
    m_dwUnknown450     = 100;
    m_dwMana           = 100;
    m_byBodyShape      = 0;
    SetMaxHealth(100);
    SetMaxMana(100);
    m_byNameEffects    = 0;
    m_byDailyPK        = 0;
    m_wTotalPK         = 0;
    m_dwPKPenaltyPoint = 0;
    m_byJobType        = 0;
    m_byJobLevel       = 1;
    m_bySpawnVisibility = 0;
    m_strName.assign(s_szPreviewName, 5);
    motionState        = 0;
    moveDest.moveDestMode = 1;

    // The original first stores the start region word of the client settings (0x4F9CA0) and then
    // overwrites both of its bytes.
    m_wSpawnRegionId = MAKEWORD(kPreviewRegionX, kPreviewRegionY);
    m_vSpawnPos.x    = 212.74001f;
    m_vSpawnPos.y    = 26.299999f;
    m_vSpawnPos.z    = 683.67999f;
    m_fSpawnAngle    = 0.0f;
    m_movement.SetActive(1);
    LoadReferenceModel(1);
    CICharactor::LoadReferenceData(NULL);
    ApplySpawnPosition();
}

// 0x9D49A0 (slot 18)
void CICPlayer::ChangeGID(DWORD dwNewGID)
{
    UnregisterGid();
    RegisterGid(dwNewGID);
    g_dwLocalPlayerGID = dwNewGID;
}

// =====================================================================================================
// Frame
// =====================================================================================================

// 0x9D6C80 (slot 5)
void CICPlayer::OnTimer(DWORD dwTimerId)
{
    typedef CClassLink<CICharactor> CharLink;
    if (dwTimerId == TIMER_DISTANCE_INDEX)
    {
        // Rebuild both distance indexes over every GID object; the distances are stored on the
        // objects too. The renderer's crowd flag follows the number of characters.
        g_distanceToCameraIndex.Reset();
        g_distanceToPlayerIndex.Reset();
        D3DXVECTOR3 vPlayer = m_vWorldPos;
        D3DXVECTOR3 vCamera = g_pActiveContextView->vCameraPos;
        typedef CClassLink<CIGIDObject> GidLink;
        for (GidLink* pLink = GidLink::IterFirst(); pLink; pLink = GidLink::IterNext())
        {
            CIGIDObject* pObject = CONTAINING_RECORD(pLink, CIGIDObject, m_gidLink);
            if (!pObject)
                continue;
            if (g_distanceToPlayerIndex.nCount >= kDistanceIndexLimit)
                break;
            pObject->m_fDistanceToPlayer = Distance(vPlayer, pObject->m_vWorldPos);
            DWORD dwKey = (DWORD)(__int64)(pObject->m_fDistanceToPlayer * 10.0);
            DistanceIndex_Insert(&g_distanceToPlayerIndex, &dwKey)->dwValue = pObject->m_dwEntityId;

            pObject->m_fLodDistance = Distance(vCamera, pObject->m_vWorldPos);
            dwKey = (DWORD)(__int64)(pObject->m_fLodDistance * 10.0);
            DistanceIndex_Insert(&g_distanceToCameraIndex, &dwKey)->dwValue = pObject->m_dwEntityId;
        }
        g_bManyCharacters = CharLink::ms_nCount >= kCrowdCharacterCount;
        return;
    }

    if (dwTimerId == TIMER_DEATH_MESSAGE)
    {
        if (m_wActiveStates & kStateDeathBit)
        {
            CMessageBoxManager_CreateMessageBox(g_pCGInterface->msgBoxManager, g_pCGInterface, 3,
                                                g_pCGInterface->byUnknown648, g_dwLocalPlayerGID, LWString(L""));
        }
        KillTimer(TIMER_DEATH_MESSAGE);
    }
    else if (dwTimerId == TIMER_NAME_COLORS)
    {
        BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
        if (CGlobalDataManager_GetFlagBit0At1460(&g_GlobalDataManager, byFortress))
        {
            for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
            {
                CICharactor* pChar = CONTAINING_RECORD(pLink, CICharactor, m_charLink);
                if (!IsExactKindOf(pChar, &g_CICNPCClassMeta))
                    pChar->UpdateNameColor();
            }
        }
        else
        {
            for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
            {
                CICharactor* pChar = CONTAINING_RECORD(pLink, CICharactor, m_charLink);
                if (IsExactKindOf(pChar, &g_CICUserClassMeta))
                    pChar->UpdateNameColor();
            }
        }
        UpdateNameColor();
    }
    CICharactor::OnTimer(dwTimerId);
}

// 0x9D70B0 (slot 35)
void CICPlayer::OnStateEntered(int nState)
{
    if (nState != kStateDeath)
        return;
    AddTimer(TIMER_DEATH_MESSAGE, kDeathMessageDelayMs);
    BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
    if (CGlobalDataManager_GetFlagBit0At1460(&g_GlobalDataManager, byFortress))
        CGInterface_SetFortressReviveCount(g_pCGInterface, kFortressReviveCount);
}

// 0x9D8D30 (slot 9)
void CICPlayer::Update()
{
    ICompoundObj* pModel = ModelOf(this);
    if (m_fade.bDone)
    {
        DWORD adwStealth[32];
        if (m_byVisibilityMode == kVisibilityTranslucent)
        {
            pModel->SetPackedOpacity(kTranslucentAlpha);
            CICharactor* pRide = GetRideObject();
            if (pRide)
                ModelOf(pRide)->SetPackedOpacity(kTranslucentAlpha);
        }
        else if (GetStealthLevels(adwStealth))
        {
            pModel->SetPackedOpacity(kTranslucentAlpha);
        }
        else if (m_fade.nValue > 0)
        {
            pModel->SetPackedOpacity(kOpaqueAlpha);
        }
    }
    else
    {
        m_fade.Update(g_fFrameElapsed);
        pModel->SetPackedOpacity((BYTE)m_fade.nValue);
    }
    CICUser::Update();
    UpdateAbsorptionParticles();
}

// 0x9D87C0 (slot 10)
void CICPlayer::Render()
{
    CICUser::Render();
    for (ParticleVector::iterator it = m_vecAbsorptionParticles.begin(); it != m_vecAbsorptionParticles.end(); ++it)
        (*it)->pEffect->vfptr->Render((*it)->pEffect);
}

// 0x9D8740 (slot 14)
void CICPlayer::SetModelOption(int nMode)
{
    CICharactor::SetModelOption(nMode);
    const Vector3* pOffset = SlotArgToOffset(nMode);
    for (ParticleVector::iterator it = m_vecAbsorptionParticles.begin(); it != m_vecAbsorptionParticles.end(); ++it)
    {
        stAbsorptionParticle* pParticle = *it;
        STrajectory_Translate(&pParticle->trajectory, pOffset);
        pParticle->pEffect->vfptr->Translate(pParticle->pEffect, pOffset);
    }
}

// 0x9D49C0 (slot 15)
void CICPlayer::OnTransformChanged(int nKind, int nParam)
{
    if (nKind == TRANSFORM_ANGLE && g_pCGInterface)
        CGInterface_RefreshCameraAndWorldMap(g_pCGInterface, 0, 1);
    CICUser::OnTransformChanged(nKind, nParam);
}

// 0x9D5900 (slot 37)
void CICPlayer::SetWorldPosition(const NavPlace* pPlace)
{
    D3DXVECTOR3 vOffset(0.0f, 0.0f, 0.0f);
    BOOL bRegionChanged = FALSE;
    if (pPlace->wRegionID != m_wRegionId)
    {
        bRegionChanged = TRUE;
        if (!(pPlace->wRegionID & kRegionDungeonBit))
        {
            g_worldView.vfptr->GetRegionOffset(&g_worldView, m_wRegionId, pPlace->wRegionID, &vOffset);
            DebugLogPrintf(s_szRegionCrossed, (BYTE)pPlace->wRegionID, (BYTE)(pPlace->wRegionID >> 8));
        }
        // The new region is the world origin: every object moves by the offset.
        g_worldView.vfptr->SetCurrentRegion(&g_worldView, pPlace->wRegionID);
        g_wOriginRegionId = pPlace->wRegionID;
        typedef CClassLink<CIObject> ObjectLink;
        for (ObjectLink* pLink = ObjectLink::IterFirst(); pLink; pLink = ObjectLink::IterNext())
        {
            CIObject* pObject = CONTAINING_RECORD(pLink, CIObject, m_link);
            pObject->SetModelOption(OffsetToSlotArg(&vOffset));
            pObject->UpdateWorldPosition(1);
        }
        TranslateWeatherObjects(g_pGameProcess->pWeatherObjects, &vOffset);
    }
    if (pPlace->wRegionID & kRegionDungeonBit)
    {
        if (pPlace->dw00)
        {
            SNavCellView* pCell = reinterpret_cast<SNavCellView*>(pPlace->dw00);
            int nInterior = pCell->vfptr->GetInteriorIndex(pCell, pPlace->dw04);
            g_worldView.vfptr->SetCurrentInterior(&g_worldView, nInterior);
        }
        else
        {
            DebugLogPrintf(s_szNoDungeonCell);
        }
    }
    CICharactor::SetWorldPosition(pPlace);
    if (bRegionChanged)
    {
        if (!g_pCGInterface)
            return;
        CGInterface_TranslateCameraTarget(g_pCGInterface, &vOffset);
    }
    if (g_pCGInterface)
        CGInterface_RefreshCameraAndWorldMap(g_pCGInterface, 1, 1);
}

// 0x9D4B60 (slot 39)
DWORD CICPlayer::SetMaxHealth(DWORD dwMaxHealth)
{
    m_dwMaxHealth = dwMaxHealth;
    if (g_pCGInterface && g_pCGInterface->pAutoPotion)
        CAutoPotion_UpdatePotionThreshold(g_pCGInterface->pAutoPotion, 0);
    return dwMaxHealth;
}

// 0x9D4B90 (slot 40)
DWORD CICPlayer::SetMaxMana(DWORD dwMaxMana)
{
    m_dwMaxMana = dwMaxMana;
    if (g_pCGInterface && g_pCGInterface->pAutoPotion)
        CAutoPotion_UpdatePotionThreshold(g_pCGInterface->pAutoPotion, 1);
    return dwMaxMana;
}

// =====================================================================================================
// Absorption particles
// =====================================================================================================

Vector3 CICPlayer::GetAbsorptionTarget(CICharactor* pChar)
{
    ICompoundObj* pModel = ModelOf(pChar);
    const Matrix44* pBone = static_cast<const Matrix44*>(pModel->FindNodeTransform(g_strAbsorptionBone));
    Vector3 vTarget;
    if (pBone)
    {
        Vector3 vBone = { pBone->_41, pBone->_42, pBone->_43 };
        Vector3::TransformCoord(&vTarget, &vBone, static_cast<const Matrix44*>(pModel->GetTransform()));   // 0x410C30
    }
    else
    {
        vTarget.x = pChar->m_vWorldPos.x + 0.0f;
        vTarget.y = pChar->m_vWorldPos.y + kParticleRaise;
        vTarget.z = pChar->m_vWorldPos.z + 0.0f;
    }
    return vTarget;
}

// 0x9D9400
void CICPlayer::CreateAbsorptionParticles(const Vector3* pFrom, BYTE byGreen, BYTE byYellow, BYTE byViolet,
                                          BYTE byTargeted, DWORD dwTargetGID)
{
    Vector3 vTarget = GetAbsorptionTarget(this);
    LString strEffect;
    for (int nColor = 0; nColor < stAbsorptionParticle::COLOR_COUNT; ++nColor)
    {
        int   nCount    = 0;
        DWORD dwTarget  = 0;
        switch (nColor)
        {
        case stAbsorptionParticle::COLOR_GREEN:
            strEffect.assign("battle\\hwan_g.efp", 0x11);
            nCount = byGreen;
            break;
        case stAbsorptionParticle::COLOR_YELLOW:
            strEffect.assign("battle\\hwan_y.efp", 0x11);
            nCount = byYellow;
            break;
        case stAbsorptionParticle::COLOR_VIOLET:
            strEffect.assign("battle\\hwan_v.efp", 0x11);
            nCount = byViolet;
            break;
        default:
        {
            // Only towards a character; the original also computes the target's bone position here
            // but does not use it (the particles start aimed at this character and UpdateAbsorption-
            // Particles re-aims them at dwTargetGID).
            strEffect.assign("battle\\hwan_g.efp", 0x11);
            CIGIDObject* pTargetObject = GetGidObject(dwTargetGID);
            if (!pTargetObject || !IsKindOf(pTargetObject, &g_CICharactorClassMeta))
                continue;
            dwTarget = dwTargetGID;
            nCount   = byTargeted;
            break;
        }
        }

        for (int i = 0; i < nCount; ++i)
        {
            stAbsorptionParticle* pParticle = g_poolAbsorptionParticle.New();
            SEffectManagerView* pEffects = g_renderContextView.pEffectManager;
            pEffects->vfptr->CreateEffect(pEffects, &strEffect, &pParticle->pEffect);
            pParticle->pEffect->vfptr->SetLoop(pParticle->pEffect, 1);
            pParticle->pEffect->vfptr->SetPosition(pParticle->pEffect, pFrom);
            float fAngle = ((float)(rand() % 120) - 60.0f) * 0.01745329238474369f;   // +-60 degrees
            STrajectory_Initialize(&pParticle->trajectory, pFrom, &vTarget, fAngle, 1.0f, 1.0f);
            pParticle->byState     = stAbsorptionParticle::STATE_FLYING;
            pParticle->byColor     = (BYTE)nColor;
            pParticle->dwTargetGID = dwTarget;
            m_vecAbsorptionParticles.push_back(pParticle);
        }
    }
}

// 0x9D8820
void CICPlayer::UpdateAbsorptionParticles()
{
    if (m_vecAbsorptionParticles.empty())
        return;

    Vector3 vOwnTarget = GetAbsorptionTarget(this);
    ParticleVector::iterator it = m_vecAbsorptionParticles.begin();
    while (it != m_vecAbsorptionParticles.end())
    {
        stAbsorptionParticle* pParticle = *it;
        if (pParticle->byState == stAbsorptionParticle::STATE_FLYING)
        {
            // Re-aim: at the target character's bone, the current position when it is gone, or this
            // character.
            Vector3 vTarget = vOwnTarget;
            if (pParticle->dwTargetGID)
            {
                CIGIDObject* pTargetObject = GetGidObject(pParticle->dwTargetGID);
                if (pTargetObject && IsKindOf(pTargetObject, &g_CICharactorClassMeta))
                    vTarget = GetAbsorptionTarget(static_cast<CICharactor*>(pTargetObject));
                else
                    vTarget = pParticle->trajectory.vPos;
            }
            pParticle->trajectory.vTarget = vTarget;

            if (STrajectory_Update(&pParticle->trajectory, g_dwAnimOwnerCtx))
            {
                pParticle->pEffect->vfptr->SetPosition(pParticle->pEffect, &pParticle->trajectory.vPos);
                pParticle->pEffect->vfptr->Update(pParticle->pEffect, g_renderContextView.dwEffectTime);
                ++it;
                continue;
            }

            // Arrived: the indraft effect of the colour replaces the flight effect.
            pParticle->pEffect->vfptr->Release(pParticle->pEffect);
            pParticle->pEffect = NULL;
            LString strEffect;
            switch (pParticle->byColor)
            {
            case stAbsorptionParticle::COLOR_GREEN:
            case stAbsorptionParticle::COLOR_TARGET:
                strEffect.assign("battle\\hwn_blue_indraft.efp", 0x1B);
                break;
            case stAbsorptionParticle::COLOR_YELLOW:
                strEffect.assign("battle\\hwn_red_indraft.efp", 0x1A);
                break;
            case stAbsorptionParticle::COLOR_VIOLET:
                ConsumeHwanOrbs(1);
                strEffect.assign("battle\\hwn_violet_indraft.efp", 0x1D);
                break;
            default:
                break;
            }
            SEffectManagerView* pEffects = g_renderContextView.pEffectManager;
            pEffects->vfptr->CreateEffect(pEffects, &strEffect, &pParticle->pEffect);
            pParticle->pEffect->vfptr->SetPosition(pParticle->pEffect, &pParticle->trajectory.vPos);
            pParticle->byState = stAbsorptionParticle::STATE_ARRIVED;
            LString strSound("prim\\snd\\ui\\hyanget.wav", 0x17);
            g_pSoundManager->vfptr->PlaySoundAt(g_pSoundManager, &strSound, &pParticle->trajectory.vPos, 1.0f);
        }

        if (pParticle->byState == stAbsorptionParticle::STATE_ARRIVED
            && !pParticle->pEffect->vfptr->Update(pParticle->pEffect, g_renderContextView.dwEffectTime))
        {
            g_poolAbsorptionParticle.Delete(pParticle);
            it = m_vecAbsorptionParticles.erase(it);
            continue;
        }
        ++it;
    }
}

// 0x9D8610 (index name RemoveCompletedParticles; the test is on the colour byte +0x00, value 2)
void CICPlayer::RemoveVioletParticles()
{
    ParticleVector::iterator it = m_vecAbsorptionParticles.begin();
    while (it != m_vecAbsorptionParticles.end())
    {
        if ((*it)->byColor == stAbsorptionParticle::COLOR_VIOLET)
        {
            g_poolAbsorptionParticle.Delete(*it);
            it = m_vecAbsorptionParticles.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

// 0x9D4AD0
void CICPlayer::ConsumeHwanOrbs(int nCount)
{
    if (nCount <= 0)
        return;
    if ((int)m_byHwanOrbsInFlight < nCount)
    {
        m_byHwanOrbsInFlight = 0;
        SetAutoFlagNotifyWnd11(g_pCGInterface, m_byHwanCountTarget, 0);
        return;
    }
    m_byHwanOrbsInFlight = (BYTE)(m_byHwanOrbsInFlight - nCount);
    if (m_byHwanOrbsInFlight == 0)
    {
        SetAutoFlagNotifyWnd11(g_pCGInterface, m_byHwanCountTarget, 0);
        return;
    }
    BYTE byShown = (BYTE)(m_byHwanCount + nCount);
    if (byShown > HWAN_COUNT_MAX)
        byShown = HWAN_COUNT_MAX;
    if (byShown > m_byHwanCountTarget)
        byShown = m_byHwanCountTarget;
    SetAutoFlagNotifyWnd11(g_pCGInterface, byShown, 0);
}

// =====================================================================================================
// Inventory / entities
// =====================================================================================================

// 0x9D7F30
void CICPlayer::ClearTemporaryInventory()
{
    if (m_mapTempInvenItem.empty())
        return;
    for (ItemMap::iterator it = m_mapTempInvenItem.begin(); it != m_mapTempInvenItem.end(); ++it)
    {
        if (it->second)
            CSOItem_ScalarDeletingDestructor(it->second, 1);
    }
    m_mapTempInvenItem.clear();
}

// 0x9D8000
void CICPlayer::ClearAvatarItems()
{
    if (m_mapAvatarItem.empty())
        return;
    for (ItemMap::iterator it = m_mapAvatarItem.begin(); it != m_mapAvatarItem.end(); ++it)
    {
        if (it->second)
            CSOItem_ScalarDeletingDestructor(it->second, 1);
    }
    m_mapAvatarItem.clear();
}

// 0x9D8F40
void CICPlayer::ClearPlayerAttachedEntities()
{
    for (LSet<CIEntity*>::Type::iterator it = m_playerAttachedEntities.begin(); it != m_playerAttachedEntities.end(); ++it)
    {
        CIEntity* pEntity = *it;
        // IEntity.h:114: only an entity without a manager id may be destroyed this way.
        if (pEntity->m_dwEntityId)
        {
            if (!BSAssertDialog(114, s_szEntityHeader, s_szWrongDestroy))
                __debugbreak();
        }
        else
        {
            CEntityManager_DeferEntityRemoval(g_pEntityManager, pEntity);
        }
    }
    m_playerAttachedEntities.clear();
}

// 0x9D5C10
void CICPlayer::RefreshAllUserObjects(int bCheck)
{
    // The original pushes the region id as an argument; IsInEventOrSiege does not read it.
    if (bCheck && !CICUser::IsInEventOrSiege())
        return;
    typedef CClassLink<CICharactor> CharLink;
    for (CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext())
    {
        CICharactor* pChar = CONTAINING_RECORD(pLink, CICharactor, m_charLink);
        if (!IsKindOf(pChar, &g_CICUserClassMeta))
            continue;
        pChar->RefreshModel();
        if (pChar->m_bAnimationStopped)
            pChar->m_pAnimation->SetAnimationBlendTime(1, 0.0f);
    }
}

// =====================================================================================================
// Small members
// =====================================================================================================

// 0x9D4A00
void CICPlayer::RequestMotionToggle()
{
    if (moveDest.runFlag)
        SendPacket704F(2);
    else
        SendPacket704F(3);
}

// 0x9D4A20
void CICPlayer::RequestSitToggle()
{
    if (!(m_wActiveStates & kStateSitBit) && !m_pStallModel)
        SendPacket704F(4);
}

// 0x9D4A90
int CICPlayer::ResetPendingAction()
{
    m_adwPendingAction[1] = 0;
    m_adwPendingAction[2] = 0;
    m_adwPendingAction[0] = 0;
    return 0;
}

// 0x9D4CD0
void CICPlayer::UpdateJobLevel(BYTE byJobLevel, DWORD dwJobData0)
{
    m_byJobLevel = byJobLevel;
    m_dwJobData0 = dwJobData0;
}

// 0x9D4D50
BYTE CICPlayer::UpdateMaxLevel()
{
    BYTE byPrevious = m_byMaxLevel;
    if (byPrevious <= m_byLevel)
        m_byMaxLevel = m_byLevel;
    return byPrevious;
}

// 0x9D4E20
BYTE CICPlayer::SetDungeonState(BYTE by0, BYTE by1, BYTE by2)
{
    m_dungeonState.byUnknown0 = by0;
    m_dungeonState.byUnknown2 = by2;
    m_dungeonState.byUnknown1 = by1;
    return by1;
}

// 0x9D54C0
void CICPlayer::SetFadeMode(int bFadeOut)
{
    if (m_bFadeOut == bFadeOut)
        return;
    m_bFadeOut     = bFadeOut;
    m_fade.fT      = 0.0f;
    m_fade.bDone   = FALSE;
    m_fade.nStart  = m_fade.nValue;
    if (bFadeOut)
    {
        m_fade.nEnd   = 0;
        m_fade.nRange = -m_fade.nValue;
    }
    else
    {
        m_fade.nEnd   = kOpaqueAlpha;
        m_fade.nRange = kOpaqueAlpha - m_fade.nValue;
    }
}

// 0x9D5520
BOOL CICPlayer::IsSameInterior(short wRegionId, const Vector3* pPos)
{
    if (wRegionId >= 0 && (short)m_wRegionId >= 0)
        return TRUE;
    if (!g_pInteriorManager)
        return FALSE;
    if (wRegionId >= 0 || (WORD)wRegionId != m_wRegionId)
        return FALSE;

    SNavCellView* pOwnCell = reinterpret_cast<SNavCellView*>(m_dwUnknown74);
    int nOwnInterior = pOwnCell->vfptr->GetInteriorIndex(pOwnCell, m_dwUnknown78);
    SInteriorObjectView* pOwnObject = g_pInteriorManager->vfptr->GetInteriorObject(g_pInteriorManager, nOwnInterior);
    int nOwnDungeon = pOwnObject->vfptr->GetDungeonId(pOwnObject);

    NavPlace place;
    place.dw00      = 0;
    place.dw04      = 0;
    place.wRegionID = (WORD)wRegionId;
    place.w0A       = 0;     // not set by the original (stack residue)
    place.x         = pPos->x;
    place.y         = pPos->y;
    place.z         = pPos->z;
    // The client's region manager (0x0111A02C) is the shared NavMesh_new one (slot 11).
    g_pRegionManager->ResolveCell(&place, NULL);
    if (!place.dw00 || !place.dw04)
        return FALSE;
    SNavCellView* pCell = reinterpret_cast<SNavCellView*>(place.dw00);
    int nInterior = pCell->vfptr->GetInteriorIndex(pCell, place.dw04);
    SInteriorObjectView* pObject = g_pInteriorManager->vfptr->GetInteriorObject(g_pInteriorManager, nInterior);
    return nOwnDungeon == pObject->vfptr->GetDungeonId(pObject);
}

// 0x9D6580
LWString CICPlayer::GetCharName() const
{
    return m_strCharName;
}

// 0x9D6690
void CICPlayer::SetCharName(LWString strName)
{
    m_strCharName.assign(strName, 0, LWString::npos);
}

// 0x9D65C0
LWString CICPlayer::GetJobAlias() const
{
    return m_strJobAlias;
}

// 0x9D6880
void CICPlayer::SetJobAlias(LWString strAlias)
{
    m_strJobAlias.assign(strAlias, 0, LWString::npos);
}

// 0x9D68F0
BYTE CICPlayer::QuerySiegeFortress()
{
    LWString strText;
    CGlobalDataManager_FindMapEntryTextByNames(&g_GlobalDataManager, &strText, (WORD)m_dwAreaId,
                                               LWString(L"REF_SIEGE_FORTRESS"));
    return CGlobalDataManager_FindMapCategoryIdByName(&g_GlobalDataManager, strText);
}

void CICPlayer::SetFreePvpIcons(int nIcon)
{
    CIFAction_SetActionIcon(CIFMainPopup_GetActionWnd(CGInterface_GetMainPopup(g_pCGInterface)), nIcon);
    if (CGInterface_GetUnderMenuBar(g_pCGInterface))
        CNIFUnderMenuBar_UpdateActionShortcutIcons(CGInterface_GetUnderMenuBar(g_pCGInterface), nIcon);
}

void CICPlayer::SetCapeMenuButton(BYTE byCape)
{
    void* pButtons = CGInterface_GetFrPvpWnd(g_pCGInterface)->pCapeButtons;
    switch (byCape)
    {
    case 1: SetGameMenuBtnState0(pButtons, 1); break;
    case 2: SetGameMenuBtnState1(pButtons, 1); break;
    case 3: SetGameMenuBtnState2(pButtons, 1); break;
    case 4: SetGameMenuBtnState3(pButtons, 1); break;
    case 5: SetGameMenuBtnState4(pButtons, 1); break;
    default: break;
    }
}

// 0x9D7100
void CICPlayer::ToggleFreePvpMode()
{
    if (m_bFreePvpMode == 1)
    {
        SFrPvpWndView* pFrPvp = CGInterface_GetFrPvpWnd(g_pCGInterface);
        if (!pFrPvp || !CGInterface_GetFrPvpWnd(g_pCGInterface)->pCapeButtons)
            return;
        m_bFreePvpMode = 0;
        CIFAction_SetActionIcon(CIFMainPopup_GetActionWnd(CGInterface_GetMainPopup(g_pCGInterface)), kIconFreePvpOff);
        // BUG(CL-1025): unlike every other caller, no null check of the under-menu bar.
        CNIFUnderMenuBar_UpdateActionShortcutIcons(CGInterface_GetUnderMenuBar(g_pCGInterface), kIconFreePvpOff);
        CGInterface_ToggleFrPvpWnd(g_pCGInterface, m_bFreePvpMode);
        return;
    }

    BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
    if (CGlobalDataManager_GetFlagBit0At1460(&g_GlobalDataManager, byFortress))
        return;
    SetFreePvpIcons(kIconFreePvpOn);
    m_bFreePvpMode = 1;
    CGInterface_ToggleFrPvpWnd(g_pCGInterface, 1);
    if (g_pLocalPlayer->GetEquipCooldownSeconds())
        return;
    SetCapeMenuButton(g_pLocalPlayer->GetPvpCape());
}
