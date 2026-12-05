#include "CIFSlotWithHelp.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // Acquire / ReleaseCachedTextureByName
#include "CIFHelperBubbleWindow.h"              // SetTipText
#include "CGInterface.h"                        // g_pCGInterface: the two tooltip bubbles, the delay managers, GetMainPopup
#include "ItemReuseDelayManager.h"              // CItemReuseDelayManager
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.FindSkillDataOnDemand
#include "Data/CSkillData.h"                    // CSkillData (record, 'lnks' parameter)
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/ActionWndData.h"                 // SActionWndRecord
#include "CICPlayer.h"                          // g_pLocalPlayer, GetCosDataMgr
#include "CCOSDataMgr.h"                        // m_dwCurrentCosId
#include "CGame.h"                              // g_Game.GetCurrentServerTimeT
#include "SRentItemRecord.h"
#include "TypeID.h"                             // STypeID
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwFrameTime (0x0110F800)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CTextStringManager.h"                // g_TextStringManager (the UIIT_ / PARAM_ texts)
#include "CNInterfaceResource.h"               // g_NInterfaceResource.GetInterface (window 168)
#include "CPMLParser.h"                        // IsSml2Text
#include "CIFStatic.h"                         // g_CIFStaticRuntimeClass (the effect child)
#include "CObjChild.h"                         // g_CObjChildRuntimeClass
#include "Data/MasteryData.h"                   // CMasteryData / SMasteryRecord
#include "Data/LevelData.h"                     // SLevelRecord
#include <new>                                  // placement new
#include <stdio.h>                              // sprintf_s
#include <stdlib.h>                             // rand

// --- the main popup panels ---
class CIFAction;
// CIFMainPopup panels (unported).
extern CIFAction*    (__thiscall* CIFMainPopup_GetActionWnd)(CIFMainPopup* pPopup);           // 0x6A1DB0
extern CGWnd*        (__thiscall* CIFMainPopup_GetEquipmentWnd)(CIFMainPopup* pPopup);        // 0x6A1D50
// CIFAction (unported): the action slot of an action id, the running cool-down.
extern CIFWnd*       (__thiscall* CIFAction_FindActionSlot)(CIFAction* pAction, DWORD dwActionId); // 0x6A29E0
extern int           (__thiscall* CIFAction_GetCooldown)(CIFAction* pAction);                 // 0x6A2B60
// CIFEquipment (unported; receiver = the equipment window): its help overlay window, the skill list.
extern CGWnd*        (__thiscall* CIFEquipment_GetHelpOverlay)(CGWnd* pEquipmentWnd);         // 0x6ABA50
extern void          (__thiscall* CIFEquipment_ShowEquipSkills)(CGWnd* pEquipmentWnd, BYTE bShow); // 0x6ABA20
// CSkillRunTimeManager (unported; CGInterface +0x780): the running cool-down of a skill.
struct SSkillRunTime
{
    DWORD dw00;              // +0x00
    DWORD dwValue04;         // +0x04 OnTimer shows dwValue04 - dwValue08
    DWORD dwValue08;         // +0x08 SetHelpTarget shows dwValue08
};
extern SSkillRunTime* (__thiscall* CSkillRunTimeManager_FindSkill)(CSkillRunTimeManager* pManager, DWORD dwSkillId); // 0x9BFCB0
// CGlobalDataManager::GetActionWndRecord (unported member; the CActionWndData of an action id).
extern SActionWndRecord* (__thiscall* CGlobalDataManager_GetActionWndRecord)(CGlobalDataManager* pMgr,
                                                                              DWORD dwActionId); // 0x938090
// CIFCOSCommand (unported, free helpers): the icon path / tooltip of a pet command.
extern const char* CIFCOSCommand_GetCommandIconPath(DWORD dwCosId, DWORD dwCommandId);         // 0x7A0210
extern LWString    CIFCOSCommand_GetCommandTooltip(DWORD dwCosId, DWORD dwCommandId);          // 0x7A0F90

// --- the alchemy window (CNIFAlchemyWnd, interface window 168, unported) ---
// 0x00EB1428: the alchemy window's current tab (0 disjoint, 1 dismantle, 2 manufacture, 3 strengthen).
extern BYTE g_byAlchemyTab;
// 0x591500 (index GetByteField0x7A0, owner unresolved): the byte at +0x7A0 of the alchemy window.
extern BYTE (__thiscall* GetByteField0x7A0)(CNIFWnd* pWnd);
// --- the buff-status table (0x82F2B0 LookupBufStatusByName, free; stdcall, `retn 8`) ---
// The entry it returns: a parameter vector at +0x2C (the rest is not read here).
struct SBufStatusEntry
{
    BYTE              abHeader[0x2C];     // +0x00 .. +0x2B (not read)
    LVector<int>::Type vecParams;         // +0x2C the parameters ([0] = the pet inventory bonus)
};
C_ASSERT(offsetof(SBufStatusEntry, vecParams) == 0x2C);
// dwCode is not read by the function; pName is the map key.
extern SBufStatusEntry* __stdcall LookupBufStatusByName(DWORD dwCode, const LString* pName);   // 0x82F2B0
// 0x00EB7904: the key of the pet-inventory buff (a string built by a static initialiser, not read).
extern LString g_strPetInventoryBuffName;
// --- CGlobalDataManager members not ported yet ---
// 0x9371F0 (index FindRecordAt1644): the m_mapItemOptAbility record of dwId, NULL if none.
extern SItemOptAbilityRecord* (__thiscall* CGlobalDataManager_FindItemOptAbility)(CGlobalDataManager* pMgr,
                                                                                   DWORD dwId);
// 0x937F20 (index GetLevelData): the leveldata.txt row of byLevel.
extern SLevelRecord* (__thiscall* CGlobalDataManager_GetLevelData)(CGlobalDataManager* pMgr, BYTE byLevel);
// --- the skill window (CIFMainPopup's third panel, +0x7C4; unported) ---
// 0x6A1D80 (index GetThirdPanel).
extern CIFWnd* (__thiscall* CIFMainPopup_GetThirdPanel)(CIFMainPopup* pPopup);
// The skill window's progress of a mastery (the value of its map; +0x04 the mastery level).
struct SMasteryProgress
{
    DWORD dw00;             // +0x00
    BYTE  byLevel;          // +0x04 the mastery level
};
// The skill window's first own member: its masteries by id (find 0x9C1180).
class CIFSkillPanelView : public CIFWnd
{
public:
    LMap<BYTE, SMasteryProgress*>::Type m_mapMasteryProgress;   // +0x36C
};
C_ASSERT(offsetof(CIFSkillPanelView, m_mapMasteryProgress) == 0x36C);
// --- free helpers not ported yet ---
// 0x653A20 (index FormatWString, cdecl): *pOut = the formatted text; returns pOut.
extern LWString* __cdecl FormatWString(LWString* pOut, const wchar_t* pszFormat, ...);

namespace
{
    // The text of a UIIT_ / PARAM_ key (g_TextStringManager 0x8C9C30) as a C string.
    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
    // The text of a record key (0x8C9BB0) as a C string.
    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }

    const DWORD kColorWhite          = 0xFFFFFFFF;
    const DWORD kColorMagicCapacity  = 0xFFEFDAA4;
    const DWORD kColorSealRepair     = 0xFFFF75F2;    // a sealed item with a repair parameter
    const DWORD kColorSeal           = 0xFFFFD953;
    const DWORD kColorSetName        = 0xFF6CE675;
    const DWORD kColorUnusedSocket   = 0xFFC8C8C8;
    const DWORD kColorRequirement    = 0xFFEFDAA4;    // the next-level requirement lines
    const DWORD kColorUnmet          = 0xFFFF4A4A;    // a requirement the player does not meet

    const DWORD kPetInventoryBuffCode = 0x42435331;   // passed to LookupBufStatusByName (unused there)
}

// --- runtime-class record ---
// 0x00EE9B18 (registered at 0xD6BD80): "CIFSlotWithHelp", sizeof 0x6C8, base CIFWnd.
SGWndRuntimeClass g_CIFSlotWithHelpRuntimeClass("CIFSlotWithHelp", CIFSlotWithHelp::CreateObject,
                                                CIFSlotWithHelp::DestroyObject,
                                                &g_CIFWndRuntimeClass,
                                                sizeof(CIFSlotWithHelp), 0);

int                 CIFSlotWithHelp::s_nInstanceCount = 0;      // 0x00EE9B0C
LList<DWORD>::Type* CIFSlotWithHelp::s_pSharedList    = NULL;   // 0x00EE9B08

namespace
{
    const DWORD FRONT_COLOR_UNUSABLE = 0x80004B7E;   // ApplySlotState 4

    // The shared overlay pictures in the order OnCreate acquires and the destructor releases them.
    struct SOverlayTexture
    {
        const char* pszName;
        int         nIndex;      // m_apOverlayTex index
    };
    const SOverlayTexture s_aOverlayTextures[CIFSlotWithHelp::OVERLAY_COUNT] =
    {
        { "interface\\ifcommon\\com_item_exchange.ddj", CIFSlotWithHelp::OVERLAY_EXCHANGE },
        { "interface\\skill\\skill_delay.ddj",          CIFSlotWithHelp::OVERLAY_SKILL_DELAY },
        { "interface\\skill\\skill_charge.ddj",         CIFSlotWithHelp::OVERLAY_SKILL_CHARGE },
        { "interface\\ifcommon\\com_item_select.ddj",   CIFSlotWithHelp::OVERLAY_SELECT },
        { "icon\\icon_item_broken.ddj",                 CIFSlotWithHelp::OVERLAY_ITEM_BROKEN },
        { "icon\\icon_disable.ddj",                     CIFSlotWithHelp::OVERLAY_DISABLE },
        { "icon\\icon_item_warning.ddj",                CIFSlotWithHelp::OVERLAY_ITEM_WARNING },
        { "icon\\icon_mall_repair.ddj",                 CIFSlotWithHelp::OVERLAY_MALL_REPAIR },
        { "icon\\icon_mall_transgender.ddj",            CIFSlotWithHelp::OVERLAY_MALL_TRANSGENDER },
        { "icon\\item\\etc\\icon_edge_rare.ddj",        CIFSlotWithHelp::OVERLAY_EDGE_RARE },
        { "interface\\pet\\pt_edge_effect.ddj",         CIFSlotWithHelp::OVERLAY_PET_EDGE },
        { "interface\\pet\\pt_life_effect.ddj",         CIFSlotWithHelp::OVERLAY_PET_LIFE },
        { "icon\\item\\etc\\icon_edge_nasrun.ddj",      CIFSlotWithHelp::OVERLAY_EDGE_NASRUN },
    };
    const char* const s_aszEffectTextures[CIFSlotWithHelp::EFFECT_COUNT] =
    {
        "effect\\icon\\int_effect.ddj",
        "effect\\icon\\int_effect_02.ddj",
        "effect\\icon\\icon_effect.ddj",
    };

    // The numbered picture names (sprintf_s into a 256-byte buffer as the original does).
    LString CoolTimeTextureName(int nIndex)
    {
        char szName[256];
        sprintf_s(szName, sizeof(szName), "effect\\icon\\cool_time_%d.ddj", nIndex);
        return LString(szName);
    }
    LString NumberTextureName(int nIndex)
    {
        char szName[256];
        sprintf_s(szName, sizeof(szName), "interface\\item_number\\item_number_%d.ddj", nIndex);
        return LString(szName);
    }
    LString AlchemyTextureName(int nIndex)   // nIndex 1 .. 20
    {
        char szName[256];
        sprintf_s(szName, sizeof(szName), "interface\\alchemy\\alcm_cha_%02d.ddj", nIndex);
        return LString(szName);
    }

    // The ms since the running timer last fired (the original's g_dwFrameTime - s_pCurrentTimer+8).
    int ElapsedSinceLastFire()
    {
        return (int)(g_dwFrameTime - CObjChild::s_pCurrentTimer->dwLastFireTime);
    }
}

// 0x673C80
CIFSlotWithHelp::CIFSlotWithHelp()   // : CIFWnd() (0x654520), m_slotItem (0x8BEF90), m_wstrHelpText
{
    m_pItem = NULL;
    m_pPackageObject = NULL;
    m_n378 = -1;
    m_n374 = -1;
    m_nIconWidth = 64;
    m_nIconHeight = 64;
    m_bSlotEnabled = 1;
    m_n658 = -1;
    m_dwHelpTargetId = (DWORD)-1;
    SetFlag64(1);
    SetPrimaryTextureName(LString(""), 0, 0);
    m_dwSubKind = 0;
    m_dwSlotKind = 0;
    m_bTooltipShown = 0;
    m_bBroken = 0;
    m_bExchangeMarked = 0;
    m_bSlotState = 0;
    m_nTooltipContext = 0;
    m_nFlashTick1 = 0;
    m_nFlashTick2 = 0;
    m_nSparkleFrame = 0;
    m_nEffectFrame = 0;
    m_nTick5 = 0;
    m_n674 = 0;
    m_b678 = 0;
    m_b596 = 0;
    m_nShownNumber = -1;
    m_bShowOverlapCount = 1;

    ++s_nInstanceCount;
    if ( !s_pSharedList )
        s_pSharedList = new LList<DWORD>::Type;

    m_nSlotIndex = -1;
    m_fOverlayAlpha = 0.0f;
    m_dw6B0 = 0;
    m_bGachaAnimating = 0;
    m_byGachaFrame = 0;
    m_pEffectWnd = NULL;
    m_bShowDegree = 1;
    m_pRelatedTooltip = NULL;
    m_dwSlotWindowKind = 0;
}

// 0x66ABC0
CIFSlotWithHelp::~CIFSlotWithHelp()
{
    // The shared pictures OnCreate acquired (the cache counts references).
    for ( int i = 0; i < OVERLAY_COUNT; ++i )
        ReleaseCachedTextureByName(LString(s_aOverlayTextures[i].pszName));
    for ( int i = 0; i < EFFECT_COUNT; ++i )
        ReleaseCachedTextureByName(LString(s_aszEffectTextures[i]));
    for ( int i = 0; i < COOLTIME_TEXTURE_COUNT; ++i )
        ReleaseCachedTextureByName(CoolTimeTextureName(i));

    --s_nInstanceCount;
    if ( s_pSharedList && s_nInstanceCount <= 0 )
    {
        s_pSharedList->clear();
        delete s_pSharedList;   // operator new(0xC) / free
        s_pSharedList = NULL;
    }

    for ( int i = 0; i < NUMBER_TEXTURE_COUNT; ++i )
        ReleaseCachedTextureByName(NumberTextureName(i));
    for ( int i = 1; i <= ALCHEMY_TEXTURE_COUNT; ++i )
        ReleaseCachedTextureByName(AlchemyTextureName(i));

    m_pItem = NULL;
    m_pPackageObject = NULL;
    if ( m_pEffectWnd )
    {
        CGWnd::ScheduleWindowDelete(m_pEffectWnd);
        m_pEffectWnd = NULL;
    }
    // m_wstrHelpText, m_slotItem (0x8BEDD0), then ~CIFWnd (0x653720) - implicit.
}

// 0x674A50
CIFSlotWithHelp* CIFSlotWithHelp::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSlotWithHelp));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSlotWithHelp();
}

// 0x666390
void CIFSlotWithHelp::DestroyObject(CIFSlotWithHelp* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSlotWithHelp();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x66B430)
void* CIFSlotWithHelp::GetClassMetadataAddress()
{
    return &g_CIFSlotWithHelpRuntimeClass;
}

// slot 1 (0x66B450): the dword at record+0x0C (0xEE9B24).
int CIFSlotWithHelp::GetClassMetadataValue()
{
    return (int)g_CIFSlotWithHelpRuntimeClass.pParent;
}

// slot 10 (0x66B460)
char CIFSlotWithHelp::OnCreate(int /*nParam*/)
{
    for ( int i = 0; i < OVERLAY_COUNT; ++i )
        m_apOverlayTex[s_aOverlayTextures[i].nIndex] =
            AcquireCachedTextureByName(LString(s_aOverlayTextures[i].pszName));
    for ( int i = 0; i < EFFECT_COUNT; ++i )
        m_apEffectTex[i] = AcquireCachedTextureByName(LString(s_aszEffectTextures[i]));
    for ( int i = 0; i < COOLTIME_TEXTURE_COUNT; ++i )
        m_apCoolTimeTex[i] = AcquireCachedTextureByName(CoolTimeTextureName(i));

    m_nFlashTick1 = 0;
    m_nFlashTick2 = 0;
    m_nSparkleFrame = 0;
    m_nEffectFrame = 0;
    m_nTick5 = 0;
    m_n674 = 0;
    m_b678 = 0;

    for ( int i = 0; i < NUMBER_TEXTURE_COUNT; ++i )
        m_apNumberTex[i] = AcquireCachedTextureByName(NumberTextureName(i));
    for ( int i = 0; i < ALCHEMY_TEXTURE_COUNT; ++i )
        m_apAlchemyTex[i] = AcquireCachedTextureByName(AlchemyTextureName(i + 1));

    const int aHitAdjust[4] = { -2, -2, 2, 2 };
    SetHitAdjust(aHitAdjust);
    return 1;
}

// slot 12 (0x666550)
void CIFSlotWithHelp::UpdateChildrenAndOrder()
{
}

// slot 5 (0x66BCF0)
void CIFSlotWithHelp::OnTimer(DWORD dwTimerId)
{
    switch ( dwTimerId )
    {
    case TIMER_FLASH_1:
        if ( --m_nFlashTick1 <= 0 )
        {
            m_nFlashTick1 = 0;
            KillTimer(dwTimerId);
        }
        return;

    case TIMER_FLASH_2:
        if ( --m_nFlashTick2 <= 0 )
        {
            m_nFlashTick2 = 0;
            KillTimer(dwTimerId);
        }
        return;

    case TIMER_SPARKLE:
        if ( --m_nSparkleFrame <= 0 )
            m_nSparkleFrame = 32;
        return;

    case TIMER_EFFECT:
    case TIMER_EFFECT_2:
        if ( --m_nEffectFrame <= 0 )
            m_nEffectFrame = 9;
        return;

    case TIMER_5:
        if ( --m_nTick5 <= 0 )
        {
            m_nTick5 = 0;
            KillTimer(dwTimerId);
        }
        return;

    case TIMER_REMAIN_TIME:
        if ( m_pItem )
        {
            if ( GetSlotKind() != SLOT_KIND_QUICKBAR && m_pItem->DecreaseRemainTime(ElapsedSinceLastFire()) == 0 )
                ApplySlotState(4);
            if ( CGWnd::s_pHoverWindow == this )
                ShowTooltip();
            if ( !m_pItem->IsRemainTimeRunning() )
                KillTimer(TIMER_REMAIN_TIME);
        }
        return;

    case TIMER_SKILL_LINK:
    {
        SSkillRunTime* pRunning = CSkillRunTimeManager_FindSkill(g_pCGInterface->m_pSkillRunTime,
                                                                 GetHelpTargetId());
        // BUG(CL-2114): the original tests the skill's parameter block (skill + 4), never NULL, so an
        // unknown skill id that is not running reads the 'lnks' pointer of a NULL skill.
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(GetHelpTargetId());
        if ( pRunning )
            SetShownNumber((int)(pRunning->dwValue04 - pRunning->dwValue08));
        else if ( pSkill && pSkill->m_params.pLnks )
            SetShownNumber((int)pSkill->m_params.pLnks[2]);
        return;
    }

    case TIMER_ACTION:
    {
        if ( GetSubKind() != SLOT_KIND_ACTION && GetSlotKind() != SLOT_KIND_ACTION )
        {
            KillTimer(TIMER_ACTION);
            return;
        }
        if ( CGWnd::s_pHoverWindow == this )
            ShowTooltip();
        else
            KillTimer(TIMER_ACTION);
        CIFAction* pAction = CIFMainPopup_GetActionWnd(g_pCGInterface->GetMainPopup());
        if ( CIFAction_GetCooldown(pAction) <= 0 )
        {
            KillTimer(TIMER_ACTION);
            ShowTooltip();
        }
        return;
    }

    case TIMER_REUSE_DELAY:
    {
        CSOItem* pItem = m_pItem;
        if ( !pItem )
            return;
        if ( GetSubKind() != SLOT_KIND_REUSE_ITEM && GetSlotKind() != SLOT_KIND_REUSE_ITEM )
        {
            KillTimer(TIMER_REUSE_DELAY);
            return;
        }
        if ( CGWnd::s_pHoverWindow == this )
            ShowTooltip();
        else
            KillTimer(TIMER_REUSE_DELAY);
        CItemReuseDelayManager* pDelays = g_pCGInterface->m_pItemReuseDelay;
        if ( pDelays->GetGroupRemainTime(pItem->GetRefObjData()->byCoolTime) <= 0
             && pDelays->GetItemRemainTime(pItem->GetRefItemId()) <= 0 )
        {
            KillTimer(TIMER_REUSE_DELAY);
            ShowTooltip();
        }
        return;
    }

    case TIMER_TIMED_EFFECT:
        if ( m_pItem )
        {
            m_pItem->UpdateTimedEffects(ElapsedSinceLastFire());
            if ( !m_pItem->IsRemainTimeRunning() )
                KillTimer(TIMER_TIMED_EFFECT);
        }
        return;

    case TIMER_SPARKLE_2:
        if ( --m_nSparkleFrame <= 0 )
            m_nSparkleFrame = 12;
        return;

    case TIMER_RENT_DURATION:
    {
        if ( !m_pItem )
            return;
        SRentItemRecord* pRent = m_pItem->GetRentInfo();
        if ( GetSlotKind() != SLOT_KIND_QUICKBAR && pRent->DecreaseDuration(ElapsedSinceLastFire()) == 0 )
            UpdateStateTimers(2);
        if ( !pRent->IsDurationRunning() )
            KillTimer(TIMER_RENT_DURATION);
        break;
    }

    case TIMER_GACHA:
        if ( m_bGachaAnimating == 1 )
        {
            if ( m_byGachaFrame == 6 )
                m_byGachaFrame = 0;
            char szName[256];
            sprintf_s(szName, sizeof(szName), "icon\\item\\etc\\gacha_question_%02d.ddj", m_byGachaFrame + 1);
            SetPrimaryTextureName(LString(szName), 0, 0);
            ++m_byGachaFrame;
        }
        else
        {
            KillTimer(TIMER_GACHA);
        }
        // the rental period check follows, as for timer 21
    case TIMER_RENT_PERIOD:
    {
        if ( !m_pItem )
            return;
        SRentItemRecord* pRent = m_pItem->GetRentInfo();
        __time32_t tNow = g_Game.GetCurrentServerTimeT();
        switch ( pRent->GetValue08() )
        {
        case 0:
            if ( tNow > *pRent->GetBeginTime() && (pRent->GetFlags() & 1) != 0 )
                UpdateStateTimers(1);
            break;
        case 1:
            if ( tNow > *pRent->GetEndTime() && (pRent->GetFlags() & 1) != 0 )
                UpdateStateTimers(2);
            break;
        case 2:
            KillTimer(TIMER_RENT_PERIOD);
            break;
        }
        break;
    }

    case TIMER_REMAIN_200:
    {
        CSOItem* pItem = m_pItem;
        if ( !pItem || !STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() )
        {
            KillTimer(TIMER_REMAIN_200);
            return;
        }
        if ( pItem->GetRemainTime() > 0 )
        {
            DWORD dwElapsed = g_dwFrameTime - pItem->m_dwRemainStamp;
            pItem->m_dwRemainStamp = g_dwFrameTime;
            __int64 n64Left = pItem->GetRemainTime() - dwElapsed;
            pItem->SetRemainTime(n64Left > 0 ? n64Left : 0);
        }
        else
        {
            KillTimer(TIMER_REMAIN_200);
            if ( GetSlotKind() == SLOT_KIND_RENT_ITEM )
                CIFEquipment_ShowEquipSkills(CIFMainPopup_GetEquipmentWnd(g_pCGInterface->GetMainPopup()), 0);
        }
        break;
    }

    default:
        return;
    }

    // timers 21, 22, 50 and 200: refresh a shown tooltip
    if ( CGWnd::s_pHoverWindow == this )
        ShowTooltip();
}

// slot 19 (0x667820)
void CIFSlotWithHelp::OnWndMessage(const MSG* pMsg)
{
    if ( (GetSlotKind() == SLOT_KIND_HOVER_TEXTURE || GetSlotKind() == SLOT_KIND_HOVER_TEXTURE_2)
         && m_auxCachedTexture )
    {
        if ( pMsg->message == 0x4009 )   // hover enter: the highlight picture
            m_currentPrimaryTexture = m_auxCachedTexture;
        else if ( pMsg->message == 0x400A && !ContainsPoint(pMsg->pt.x, pMsg->pt.y) )
            m_currentPrimaryTexture = m_savedPrimaryTexture;
    }

    if ( pMsg->message == 0x4009 )
    {
        if ( !m_pRelatedTooltip )
            ShowTooltip();
    }
    else if ( pMsg->message == 0x400A )
    {
        g_pCGInterface->m_pHelperBubble->SetVisible(0);
        g_pCGInterface->m_pWnd103->SetVisible(0);      // the second bubble (control 103)
    }
    CIFWnd::OnWndMessage(pMsg);
}

// slot 25 (0x667FA0)
char CIFSlotWithHelp::OnDragBegin(int /*nParam*/)
{
    if ( HasNoIcon() )
        return 0;
    return m_pParent->OnDragBegin((int)this);
}

// slot 26 (0x666590)
void CIFSlotWithHelp::OnDragEnd(int /*nParam*/)
{
    m_pParent->OnDragEnd((int)this);
}

// slot 28 (0x666560)
char CIFSlotWithHelp::DefaultReject(CGWnd* pSource, int /*arg2*/, int nDepth)
{
    return m_pParent->DefaultReject(pSource, (int)this, nDepth + 1);
}

// slot 32 (0x6665B0)
int CIFSlotWithHelp::StubReturnZero32(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    SetCapture();
    return 1;
}

// secondary slot 13 (0x670CE0)
void CIFSlotWithHelp::SetPrimaryTextureName(LString nameByValue, int option1, int option2)
{
    CTextBoard::SetPrimaryTextureName(nameByValue, option1, option2);
    if ( !nameByValue.empty() && !m_currentPrimaryTexture )
        CTextBoard::SetPrimaryTextureName(LString("icon\\icon_default.ddj"), 0, 0);
}

// 0x6665D0
void CIFSlotWithHelp::StartFlash1()
{
    m_nFlashTick1 = 20;
    AddTimer(TIMER_FLASH_1, 50);
}

// 0x6665F0
void CIFSlotWithHelp::StartFlash2()
{
    m_nFlashTick2 = 16;
    AddTimer(TIMER_FLASH_2, 50);
}

// 0x666610
void CIFSlotWithHelp::StartSparkle()
{
    m_nSparkleFrame = rand() % 32;
    AddTimer(TIMER_SPARKLE, 40);
}

// 0x666640
void CIFSlotWithHelp::StartSparkle2()
{
    m_nSparkleFrame = rand() % 12;
    AddTimer(TIMER_SPARKLE_2, 80);
}

// 0x666680
void CIFSlotWithHelp::SetEffectAnimation(BYTE bOn)
{
    if ( bOn )
    {
        m_nEffectFrame = rand() % 9;
        AddTimer(TIMER_EFFECT, 50);
    }
    else
    {
        m_nEffectFrame = 0;
        KillTimer(TIMER_EFFECT);
    }
}

// 0x6666D0
void CIFSlotWithHelp::StartTimer5()
{
    m_nTick5 = 8;
    AddTimer(TIMER_5, 80);
}

// 0x666890
char CIFSlotWithHelp::AppendHelpText(CIFHelperBubbleWindow* pBubble)
{
    return pBubble->SetTipText(m_wstrHelpText, 0, 0xFFFFFFFF, 1);
}

// 0x666920
void CIFSlotWithHelp::HideHelpOverlay()
{
    CIFEquipment_GetHelpOverlay(m_pParent)->SetVisible(0);
    m_pRelatedTooltip = NULL;
}

// 0x666A00
void CIFSlotWithHelp::UpdateStateTimers(DWORD dwState)
{
    if ( !m_pItem )
        return;
    SRentItemRecord* pRent = m_pItem->GetRentInfo();
    DWORD dwFlags = pRent->GetFlags();
    pRent->SetState(dwState);
    if ( HasTimer(TIMER_RENT_PERIOD) )
        KillTimer(TIMER_RENT_PERIOD);
    if ( HasTimer(TIMER_RENT_DURATION) )
        KillTimer(TIMER_RENT_DURATION);
    if ( (dwFlags & 1) != 0 )
        AddTimer(TIMER_RENT_PERIOD, 1000);
    if ( (dwFlags & 2) != 0 && pRent->IsDurationRunning() && !HasTimer(TIMER_RENT_DURATION) )
        AddTimer(TIMER_RENT_DURATION, 1000);
}

// 0x6678F0
void CIFSlotWithHelp::RefreshQuantityState()
{
    m_bTooltipShown = 1;
    m_bBroken = 0;

    bool bCheckDurability = false;
    switch ( GetSlotKind() )
    {
    case SLOT_KIND_QUICKBAR:
        bCheckDurability = GetSubKind() == SLOT_KIND_REUSE_ITEM || GetSubKind() == SLOT_KIND_REUSE_ITEM_2;
        break;
    case SLOT_KIND_ITEM_51:
    case SLOT_KIND_REUSE_ITEM:
    case SLOT_KIND_REUSE_ITEM_2:
    case SLOT_KIND_ITEM_167:
        bCheckDurability = true;
        break;
    case SLOT_KIND_HOVER_REFRESH:
        if ( CGWnd::s_pHoverWindow == this )
            ShowTooltip();
        return;
    default:
        return;
    }

    CSOItem* pItem = m_pItem;
    if ( !bCheckDurability || !pItem || HasNoIcon() )
        return;
    if ( (pItem->GetObjectFlags() & CSObject::OBJECT_FLAG_ITEM) == 0 || !pItem->m_bValid )
        return;
    STypeID type(pItem->GetRefObjData()->wTypeBits);
    if ( type.IsItem() && type.GetTID2() == 3 )   // consumables have no durability
        return;
    switch ( type.GetTID3() )
    {
    case 1:
    case 2:
    case 3:
    case 6:
        m_bBroken = pItem->GetDurability() <= 0;
        break;
    case 5:
        m_bBroken = 0;
        break;
    }
}

// 0x667AC0
void CIFSlotWithHelp::ApplySlotState(BYTE byState)
{
    CSOItem* pItem = m_pItem;
    if ( !pItem )
    {
        SetFrontColor(0);
        return;
    }
    if ( STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() )
        return;

    if ( pItem->GetState() == 2 )
        SetEffectAnimation(0);
    SetFrontColor(0);
    switch ( byState )
    {
    case 2:
        SetEffectAnimation(1);
        break;
    case 3:
        if ( pItem->GetState() == 4 )
            StartTimer5();
        break;
    case 4:
        SetFrontColor(FRONT_COLOR_UNUSABLE);
        break;
    }
    pItem->SetState(byState);
    if ( pItem->IsRemainTimeRunning() && !HasTimer(TIMER_REMAIN_TIME) )
        AddTimer(TIMER_REMAIN_TIME, 1000);
}

// 0x668F70
char CIFSlotWithHelp::LoadSlotIconAndTooltip()
{
    DWORD dwActionId = GetHelpTargetId();
    CIFAction* pAction = CIFMainPopup_GetActionWnd(g_pCGInterface->GetMainPopup());
    CIFWnd* pActionSlot = CIFAction_FindActionSlot(pAction, dwActionId);
    if ( !pActionSlot )
        return 0;
    SetPrimaryTextureName(pActionSlot->m_primaryTextureName, 0, 0);
    SetTooltipText(&pActionSlot->m_wstrTooltip);
    return 1;
}

// 0x66C3C0
void CIFSlotWithHelp::SetHelpTarget(DWORD dwTargetId)
{
    m_dwHelpTargetId = dwTargetId;
    DWORD dwKind = (GetSlotKind() == SLOT_KIND_QUICKBAR) ? GetSubKind() : GetSlotKind();
    SetShownNumber(-1);
    KillTimer(TIMER_SKILL_LINK);

    switch ( dwKind )
    {
    case SLOT_KIND_SKILL:
    case SLOT_KIND_SKILL_2:
    {
        // Only a quick-bar slot shows a linked skill's cool-down number.
        if ( !dwTargetId || GetSlotKind() != SLOT_KIND_QUICKBAR )
            return;
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwTargetId);
        if ( !pSkill )
            return;
        SetPrimaryTextureName(pSkill->GetRecord()->strUIIconFile, 0, 0);
        const DWORD* pLinks = pSkill->m_params.pLnks;
        if ( pLinks && pLinks[2] )
        {
            SSkillRunTime* pRunning = CSkillRunTimeManager_FindSkill(g_pCGInterface->m_pSkillRunTime,
                                                                     dwTargetId);
            SetShownNumber(pRunning ? (int)pRunning->dwValue08 : (int)pLinks[2]);
            AddTimer(TIMER_SKILL_LINK, 1000);
        }
        return;
    }

    case SLOT_KIND_COS_COMMAND:
    {
        DWORD dwCosId = g_pLocalPlayer->GetCosDataMgr()->m_dwCurrentCosId;   // inlined 0x99DE40
        if ( dwCosId )
            SetPrimaryTextureName(LString(CIFCOSCommand_GetCommandIconPath(dwCosId, dwTargetId)), 0, 0);
        return;
    }

    case SLOT_KIND_ACTION:
    {
        SActionWndRecord* pRecord = CGlobalDataManager_GetActionWndRecord(&g_GlobalDataManager, dwTargetId);
        if ( pRecord )
            SetPrimaryTextureName(pRecord->strIconPath, 0, 0);
        return;
    }
    }
}

// 0x670BE0
void CIFSlotWithHelp::RefreshSlotIconFromPlayer()
{
    if ( !g_pLocalPlayer )
        return;
    DWORD dwCosId = g_pLocalPlayer->GetCosDataMgr()->m_dwCurrentCosId;   // inlined 0x99DE40
    DWORD dwCommandId = (BYTE)GetHelpTargetId();
    SetPrimaryTextureName(LString(CIFCOSCommand_GetCommandIconPath(dwCosId, dwCommandId)), 0, 0);
    LWString strTooltip = CIFCOSCommand_GetCommandTooltip(dwCosId, dwCommandId);
    SetTooltipText(&strTooltip);
}

// 0x6725E0
void CIFSlotWithHelp::RefreshItemOverlay()
{
    if ( m_pEffectWnd )
    {
        CGWnd::ScheduleWindowDelete(m_pEffectWnd);
        bool bNoItem = (m_pItem == NULL);
        m_pEffectWnd = NULL;
        if ( bNoItem )
            return;
    }
    if ( !m_pItem->IsExactKindOf(&g_CObjChildRuntimeClass) || m_pItem->IsRepairable() )
        return;

    SIZE size;
    RECT rc;
    rc.left = 0;
    rc.top = 0;
    GetSize(&size);
    rc.right = size.cx;
    GetSize(&size);
    rc.bottom = size.cy;
    CIFStatic* pFrame = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, 20, 0));
    m_pEffectWnd = pFrame;
    pFrame->SetPrimaryTextureName(LString("interface\\ifcommon\\window_all.ddj"), 0, 0);
    pFrame->SetUVRect(0.863281f, 0.324218f, 0.894531f, 0.324218f,
                      0.894531f, 0.386718f, 0.863281f, 0.386718f);
    m_pEffectWnd->SetVisible(1);
}

// 0x66E030
void CIFSlotWithHelp::AppendMagicOptionCapacity(CIFHelperBubbleWindow* pBubble)
{
    BYTE byMaxCount = m_pItem->GetRefObjData()->byExt534;   // the avatar's magic option capacity
    wchar_t szLine[256];
    swprintf_s(szLine, 256, L"%s: %d%s", Text(L"UIIT_STT_AVATAR_MAGICOPTION_MAXCOUNT"), byMaxCount,
               Text(L"UIIT_STT_UNIT"));
    pBubble->AddTextLine(LWString(szLine), 0, kColorMagicCapacity, 0, 1);
}

// 0x66EC40
void CIFSlotWithHelp::AppendAlchemyRondoYield(CIFHelperBubbleWindow* pBubble)
{
    if ( GetSlotKind() != 168 )
        return;
    CNIFWnd* pAlchemyWnd = g_NInterfaceResource.GetInterface(168);   // inlined 0x799580
    if ( GetByteField0x7A0(pAlchemyWnd) )
        return;
    // (the original also reads the window's +0x798 here, 0x5914E0, and drops the value)
    if ( g_byAlchemyTab > 1 )      // only the disjoint / dismantle tabs
        return;
    CSOItem* pItem = m_pItem;
    if ( !pItem )
        return;

    SItemRecord* pRecord = pItem->GetRefObjData();
    __int64 nRondo;
    const wchar_t* pszRondo;
    // 0x56FA00 (index IsTypeId3_1_7): equipment with TypeID3 7.
    if ( !pRecord->IsEquipment() || pRecord->GetTID3() == 7 )
    {
        if ( !STypeID(pRecord->wTypeBits).IsTypeId_3_3_11_4() )
            return;
        nRondo = (__int64)pRecord->qwPrice / 1000 + 1;
        pszRondo = Text(L"SN_ITEM_ETC_ARCHEMY_RONDO_01");
    }
    else
    {
        nRondo = (__int64)pRecord->qwPrice / 20000 + 1;
        pszRondo = Text(L"SN_ITEM_ETC_ARCHEMY_RONDO_02");
    }
    wchar_t szLine[256];
    swprintf_s(szLine, 256, L"%s %s: %d%s", pszRondo, Text(L"PARAM_CONSUME_AMOUNT"),
               (int)nRondo * (int)pItem->m_dwQuantity, Text(L"UIIT_STT_UNIT"));
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
}

// 0x66EEA0
void CIFSlotWithHelp::AppendFortressPortalCooldown(CIFHelperBubbleWindow* pBubble)
{
    if ( m_n658 != 100 || m_dwHelpTargetId != 1015 )
        return;
    CIFAction* pAction = CIFMainPopup_GetActionWnd(g_pCGInterface->GetMainPopup());
    int nCooldown = CIFAction_GetCooldown(pAction);
    SActionWndRecord* pRecord = CGlobalDataManager_GetActionWndRecord(&g_GlobalDataManager, 1015);
    LWString strName(pRecord->strUIITStrID);
    pBubble->AddTextLine(*g_TextStringManager.GetText(strName), 0, kColorWhite, 0, 1);
    if ( nCooldown )
    {
        wchar_t szRemain[256];
        wchar_t szLine[256];
        swprintf_s(szRemain, 256, Text(L"UIIT_STT_FORT_PORTALACTION_REMAINTIME"), nCooldown / 60, nCooldown % 60);
        swprintf_s(szLine, 256, L"%s: %s", Text(L"UIIT_STT_ITEM_FORMAT_COOLTIME"), szRemain);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        AddTimer(TIMER_ACTION, 1000);
    }
    pBubble->SetMarksVisible(0, 0, 0);
}

// 0x66F0C0
void CIFSlotWithHelp::AppendEquipmentClass(CIFHelperBubbleWindow* pBubble)
{
    BYTE byDegree = m_pItem->GetRefObjData()->byExt1D0;   // the degree
    if ( !byDegree )
        return;
    BYTE byClass = (BYTE)((byDegree - 1) / 3 + 1);
    wchar_t szLine[256];
    swprintf_s(szLine, 256, Text(L"UIIT_TOOLTIP_EQUIPMENT_CLASS"), byClass);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
}

// 0x66F210
void CIFSlotWithHelp::AppendItemCooldown(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    int nRemainMs;
    BYTE byGroup = pItem->GetRefObjData()->byCoolTime;
    if ( byGroup )
        nRemainMs = g_pCGInterface->m_pItemReuseDelay->GetGroupRemainTime(byGroup);   // 0x778BC0 inlined
    else
        nRemainMs = g_pCGInterface->m_pItemReuseDelay->GetItemRemainTime(pItem->GetRefItemId());
    if ( nRemainMs )
    {
        AddTimer(TIMER_REUSE_DELAY, 1000);
    }
    else
    {
        nRemainMs = (int)pItem->GetRefObjData()->dwCoolTimeParamId;   // the record's cool-down (ms)
        if ( !nRemainMs )
            return;
    }
    wchar_t szLine[256];
    swprintf_s(szLine, 256, L"%s %d%s", Text(L"UIIT_STT_ITEM_FORMAT_COOLTIME"), nRemainMs / 1000,
               Text(L"PARAM_SECOND"));
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
}

// 0x66F400
void CIFSlotWithHelp::AppendGodItemProperties(CIFHelperBubbleWindow* pBubble)
{
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    wchar_t szValue[32];
    wchar_t szLine[256];

    // Param3 .. Param4: the level range.
    swprintf_s(szValue, 32, L"%d - %d", pRecord->adwParamType[2], pRecord->adwParamType[3]);
    swprintf_s(szLine, 256, Text(L"UIIT_STT_GOD_LV_EXTENT"), szValue);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);

    // Param1: the class (any other value keeps the level range text, as the original does).
    switch ( pRecord->adwParamType[0] )
    {
    case 1: swprintf_s(szValue, 32, L"%s", Text(L"UIIT_STT_GOD_CLASS_1")); break;
    case 2: swprintf_s(szValue, 32, L"%s", Text(L"UIIT_STT_GOD_CLASS_2")); break;
    case 3: swprintf_s(szValue, 32, L"%s", Text(L"UIIT_STT_GOD_CLASS_3")); break;
    case 4: swprintf_s(szValue, 32, L"%s", Text(L"UIIT_STT_GOD_CLASS_4")); break;
    default: break;
    }
    swprintf_s(szLine, 256, Text(L"UIIT_STT_GOD_CLASS"), szValue);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);

    // Param5: the party summon count.
    swprintf_s(szLine, 256, Text(L"UIIT_STT_PARTY_SUMMON"), pRecord->adwParamType[4]);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);

    // The cool-down (the same code as 0x66F210, inlined by the original).
    AppendItemCooldown(pBubble);
}

// 0x66F850
char CIFSlotWithHelp::AppendItemDescription(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    if ( !pItem )
        return 0;
    LWString strKey(pItem->GetRefObjData()->strDescStrID);
    if ( STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() )
    {
        // The description of the highest plus level that has its own "<desc>_<n>" text.
        wchar_t szKey[260];
        memset(szKey, 0, sizeof(szKey));
        for ( int nLevel = pItem->GetOptLevel(); nLevel >= 0; --nLevel )
        {
            swprintf_s(szKey, 260, L"%s_%d", strKey.c_str(), nLevel);
            if ( !g_TextStringManager.GetText(szKey)->empty() )
            {
                strKey.assign(szKey, wcslen(szKey));
                break;
            }
        }
    }
    LWString strText(*g_TextStringManager.GetText(strKey));
    if ( strText.empty() )
        return 0;
    if ( CPMLParser::IsSml2Text(strText) )
        pBubble->SetPmlText(strText);
    else
        pBubble->AddTextLine(strText, 0, kColorWhite, 0, 1);
    return 1;
}

// 0x66FA60
char CIFSlotWithHelp::AppendItemRarity(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    if ( !pItem )
        return 0;
    LWString strBlank(L" ");
    char bAdded = 0;
    SItemRecord* pRecord = pItem->GetRefObjData();
    if ( CSOItem::IsRarity2Or6(pRecord) )
    {
        const wchar_t* pszGrade;
        switch ( CSOItem::GetDegreeStep(pRecord) )
        {
        case 0:
            pszGrade = Text(pRecord->byExt1D0 >= 31 ? L"PARAM_RARE_FIRST2" : L"PARAM_RARE_FIRST");
            break;
        case 1:
            pszGrade = Text(L"PARAM_RARE_SECOND");
            break;
        case 2:
            pszGrade = Text(L"PARAM_RARE_THIRD");
            break;
        default:
            return 0;
        }
        wchar_t szLine[256];
        swprintf_s(szLine, 255, L"%s", pszGrade);
        bAdded = 1;
        DWORD dwColor = pItem->HasRepairParam() ? kColorSealRepair : kColorSeal;
        pBubble->AddTextLine(LWString(szLine), 0, dwColor, 0, 3);
    }
    if ( pItem->GetRarity() >= 3 )
    {
        if ( !bAdded )
            pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
        LWString strSetName = pItem->GetSetItemName();
        pBubble->AddTextLine(*g_TextStringManager.GetText(strSetName), 0, kColorSetName, 0, 3);
        bAdded = 1;
    }
    return bAdded;
}

// 0x66FD60
char CIFSlotWithHelp::AppendSocketReinforcementStatus(CIFHelperBubbleWindow* pBubble)
{
    BYTE byLevel = m_pItem->m_byAdvancedLevel;
    if ( byLevel )
    {
        wchar_t szLine[128];
        swprintf_s(szLine, 128, Text(L"UIIT_STT_SOCKET_TIP_UPPER_REINFOREC_USED"), byLevel);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 3);
    }
    else
    {
        pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_SOCKET_TIP_UPPER_REINFOREC_UNUSE"), 0,
                             kColorUnusedSocket, 0, 3);
    }
    return 1;
}

// 0x66FEB0
char CIFSlotWithHelp::AppendItemQuantity(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    wchar_t szLine[256];
    if ( pItem->GetRefObjData()->dwMaxContain != (DWORD)-1 )
    {
        swprintf_s(szLine, 256, L"%s %u", Text(L"PARAM_MAX_CONTAIN"), pItem->GetRefObjData()->dwMaxContain);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }

    SItemRecord* pRecord = pItem->GetRefObjData();
    STypeID type(pRecord->wTypeBits);
    // A pet summon scroll with Param6 bit 1 shows no amount.
    if ( pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) )
        return 0;

    DWORD dwKind = GetSlotKind();
    int nAmount;
    if ( dwKind == 70 || dwKind == 19 || dwKind == 82 || dwKind == 122 || dwKind == 51 || dwKind == 33
      || dwKind == 145 || dwKind == 26 || (dwKind == 15 && GetSubKind() == 150)
      || (dwKind == SLOT_KIND_QUICKBAR && GetSubKind() == 70) )
    {
        // Gold-like 3/2/3/1 items count their dword amount (-1: none), the others their stack.
        if ( type.IsTypeId_3_2_3_1() )
            nAmount = pItem->m_dwGoldAmount != (DWORD)-1 ? (int)pItem->m_dwGoldAmount : 0;
        else
            nAmount = (int)pItem->m_dwQuantity;
    }
    else if ( dwKind == 69 )
    {
        nAmount = m_wOverlapCount;
    }
    else if ( dwKind == 71 && type.IsExpendable() )
    {
        nAmount = (int)pItem->m_dwQuantity;
    }
    else
    {
        return 0;
    }
    swprintf_s(szLine, 256, L"%s %d", Text(L"UIIT_STT_AMOUNT"), nAmount);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    return 1;
}

// 0x672740
void CIFSlotWithHelp::AppendSocketHelp(CIFHelperBubbleWindow* pBubble)
{
    LWString strBlank(L" ");
    pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
    for ( int i = 0; i < 3; ++i )
    {
        CSOItem::SMagicOptionSlot* pSocket = m_pItem->GetMagicOptionSlot(i);   // 0x6667C0 inlined
        if ( pSocket->dwId == (DWORD)-1 )
            continue;
        if ( pSocket->dwId )
        {
            SItemRecord* pStone = g_GlobalDataManager.GetItemData(pSocket->dwId);
            SSkillRecord* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(pSocket->dwValue)->GetRecord();
            wchar_t szLine[128];
            swprintf_s(szLine, 128, L"%s %s%d", Text(pStone->strNameStrID), Text(L"UIIT_STT_LEVEL_LV"),
                       pSkill->byBasicLevel);
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 3);
        }
        else
        {
            pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_SOCKET_EMPTY_SLOT"), 0, kColorWhite, 0, 3);
        }
    }
    pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
    pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_SOCKET_HELP_TIP"), 0, kColorWhite, 0, 1);
}

// 0x673E80
void CIFSlotWithHelp::AppendPetInventoryHelp(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    SItemRecord* pRecord = pItem->GetRefObjData();
    g_GlobalDataManager.FindItemDataOnDemand(pItem->GetRefItemId());   // read on demand (result unused)
    wchar_t szLine[512];

    // Param6 bit 1: the scroll extends the pet inventory for a while.
    if ( pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) )
    {
        SBufStatusEntry* pBuff = LookupBufStatusByName(kPetInventoryBuffCode, &g_strPetInventoryBuffName);
        if ( !pBuff )
            return;
        int nBonus = pBuff->vecParams[0];
        swprintf_s(szLine, 511, L"%s %d%s", Text(L"UIIT_STT_COS_INVENTORY"), nBonus, Text(L"PARAM_INCREASE"));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);

        // The stack count is the duration in minutes.
        int nTotal   = (int)pItem->m_dwQuantity;
        int nDays    = nTotal / 1440;
        int nHours   = (nTotal - 1440 * nDays) / 60;
        int nMinutes = nTotal - 60 * nHours - 1440 * nDays;
        const wchar_t* pszMinute = Text(L"PARAM_MINUTE");
        if ( nDays )
            swprintf_s(szLine, 511, L"%d%s %d%s %d%s", nDays, Text(L"PARAM_DAY"), nHours, Text(L"PARAM_HOUR"),
                       nMinutes, pszMinute);
        else if ( nHours )
            swprintf_s(szLine, 511, L"%d%s %d%s", nHours, Text(L"PARAM_HOUR"), nMinutes, pszMinute);
        else
            swprintf_s(szLine, 511, L"%d%s", nMinutes, pszMinute);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }

    // Param6 bit 0: Param1 is the summon duration in seconds.
    if ( pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 1) )
    {
        int nSeconds = (int)pRecord->adwParamType[0];
        if ( nSeconds > 0 )
        {
            swprintf_s(szLine, 511, L"%d%s", nSeconds, Text(L"PARAM_SECOND"));
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        }
    }
}

// 0x66E220
void CIFSlotWithHelp::AppendConsumableEffects(CIFHelperBubbleWindow* pBubble)
{
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    const DWORD* adwParam = pRecord->adwParamType;   // Param1 .. Param6
    STypeID type(pRecord->wTypeBits);
    wchar_t szLine[512];

    if ( type.IsTypeId_3_3_1() )
    {
        // A potion (consumable TypeID3 1), by TypeID4.
        BYTE byTid4 = pRecord->GetTID4();
        if ( byTid4 == 9 )
        {
            if ( (int)adwParam[0] > 0 )
            {
                LWString strLine(*g_TextStringManager.GetText(L"PARAM_HEAL_HGP"));
                swprintf_s(szLine, 512, L"[%d%%]", adwParam[0]);
                strLine.append(szLine, wcslen(szLine));
                pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
            }
        }
        else if ( byTid4 == 10 )
        {
            // The cool-down of its group, or the record's cool-down when none runs.
            int nRemainMs = g_pCGInterface->m_pItemReuseDelay->GetGroupRemainTime(pRecord->byCoolTime);
            if ( nRemainMs )
            {
                AddTimer(TIMER_REUSE_DELAY, 1000);
            }
            else
            {
                nRemainMs = (int)pRecord->dwCoolTimeParamId;
                if ( !nRemainMs )
                    return;
            }
            swprintf_s(szLine, 512, L"%s %d%s", Text(L"UIIT_STT_ITEM_FORMAT_COOLTIME"), nRemainMs / 1000,
                       Text(L"PARAM_SECOND"));
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        }
        else if ( byTid4 != 6 && byTid4 != 8 )
        {
            // Param1 / Param2: HP amount / percent, Param3 / Param4: MP amount / percent.
            static const wchar_t* const s_apszHealKey[4] = { L"PARAM_HEAL_HP", L"PARAM_HEAL_HP",
                                                             L"PARAM_HEAL_MP", L"PARAM_HEAL_MP" };
            static const wchar_t* const s_apszHealFormat[4] = { L"[%d]", L"[%d]%%", L"[%d]", L"[%d]%%" };
            for ( int i = 0; i < 4; ++i )
            {
                if ( (int)adwParam[i] <= 0 )
                    continue;
                LWString strLine(*g_TextStringManager.GetText(s_apszHealKey[i]));
                swprintf_s(szLine, 512, s_apszHealFormat[i], adwParam[i]);
                strLine.append(szLine);
                pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
            }
        }
        return;
    }

    if ( type.IsExpendable() && type.GetTID3() == 2 )
    {
        // A cure pill (consumable TypeID3 2): TypeID4 1 lists the cured state groups of the Param1
        // mask at grade Param2.
        if ( pRecord->GetTID4() != 1 )
            return;
        static const DWORD          s_adwCureMask[3] = { 0x1E2800, 0x1C0, 0x1E18600 };
        static const wchar_t* const s_apszCureKey[3] = { L"PARAM_WEAKLY", L"PARAM_RESTRICTION", L"PARAM_CURSING" };
        for ( int i = 0; i < 3; ++i )
        {
            if ( !(adwParam[0] & s_adwCureMask[i]) )
                continue;
            swprintf_s(szLine, 512, L"%s%s %d%s", Text(s_apszCureKey[i]), Text(L"PARAM_CURE"), adwParam[1],
                       Text(L"UIIT_STT_GRADE"));
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        }
        return;
    }

    // The other items: the cure levels of the abnormal states (Param1 .. Param6); all six set reads
    // as one "cure all states" line.
    if ( (int)adwParam[0] > 0 )
    {
        if ( (int)adwParam[1] > 0 && (int)adwParam[2] > 0 && (int)adwParam[3] > 0 && (int)adwParam[4] > 0
          && (int)adwParam[5] > 0 )
        {
            swprintf_s(szLine, 512, L"%s %d", Text(L"PARAM_CURE_STATE"), adwParam[0]);
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
            return;
        }
    }
    static const wchar_t* const s_apszCureLevelKey[6] = { L"PARAM_CURE_FROZEN_LV", L"PARAM_CURE_FROSTBITE_LV",
                                                          L"PARAM_CURE_BURN_LV", L"PARAM_CURE_ESHOCK_LV",
                                                          L"PARAM_CURE_POISON_LV", L"PARAM_CURE_ZOMBIE_LV" };
    for ( int i = 0; i < 6; ++i )
    {
        if ( (int)adwParam[i] <= 0 )
            continue;
        swprintf_s(szLine, 512, L"%s %d", Text(s_apszCureLevelKey[i]), adwParam[i]);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }
}

// 0x6703A0
void CIFSlotWithHelp::AppendMasteryHelp(CIFHelperBubbleWindow* pBubble)
{
    DWORD dwMasteryId = GetHelpTargetId();
    if ( CGlobalDataManager_FindItemOptAbility(&g_GlobalDataManager, dwMasteryId) )
        return;

    // The mastery level the skill window keeps (the original reads through a NULL entry when the
    // mastery is missing).
    CIFSkillPanelView* pSkillPanel =
        static_cast<CIFSkillPanelView*>(CIFMainPopup_GetThirdPanel(g_pCGInterface->GetMainPopup()));
    LMap<BYTE, SMasteryProgress*>::Type::iterator it = pSkillPanel->m_mapMasteryProgress.find((BYTE)dwMasteryId);
    SMasteryProgress* pProgress = it != pSkillPanel->m_mapMasteryProgress.end() ? it->second : NULL;
    BYTE byLevel = pProgress->byLevel;
    SMasteryRecord* pMastery = g_GlobalDataManager.FindMasteryData(dwMasteryId)->GetData();

    LWString strLine(L"");
    LWString strBonus;
    wchar_t szText[2048];

    swprintf_s(szText, 2048, L"%s %s %s %d\n ", Text(pMastery->strNameCode), Text(L"PARAM_MASTERY"),
               Text(L"UIIT_STT_LEVEL_LV"), byLevel);
    strLine.assign(szText, wcslen(szText));
    pBubble->SetTipText(strLine, 0, kColorWhite, 3);

    swprintf_s(szText, 2048, L"%s", Text(pMastery->strDescriptionID));
    strLine.assign(szText, wcslen(szText));
    pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);

    if ( pMastery->bySkillToolTipType == 0 )
    {
        // The weapons the mastery strengthens (up to three).
        wchar_t aszWeapon[3][128];
        for ( int i = 0; i < 3; ++i )
        {
            const wchar_t* pszKey = NULL;
            switch ( pMastery->byWeaponType[i] )
            {
            case 2: pszKey = L"PARAM_WEAPON_SWORD";  break;
            case 3: pszKey = L"PARAM_WEAPON_BLADE";  break;
            case 4: pszKey = L"PARAM_WEAPON_SPEAR";  break;
            case 5: pszKey = L"PARAM_WEAPON_TBLADE"; break;
            case 6: pszKey = L"PARAM_WEAPON_BOW";    break;
            }
            if ( pszKey )
                swprintf_s(aszWeapon[i], 128, L"%s", Text(pszKey));
            else
                aszWeapon[i][0] = L'\0';
        }
        if ( wcslen(aszWeapon[0]) )
        {
            wchar_t szWeapons[128];
            if ( !wcslen(aszWeapon[1]) )
                swprintf_s(szWeapons, 128, L"%s ", aszWeapon[0]);
            else if ( !wcslen(aszWeapon[2]) )
                swprintf_s(szWeapons, 128, L"%s/%s ", aszWeapon[0], aszWeapon[1]);
            else
                swprintf_s(szWeapons, 128, L"%s/%s/%s ", aszWeapon[0], aszWeapon[1], aszWeapon[2]);
            strBonus.append(szWeapons, wcslen(szWeapons));
            swprintf_s(szText, 2048, Text(L"PARAM_MASTERY_WEAPON_ATT_INCREASE"), byLevel);
            strBonus.append(szText, wcslen(szText));
        }
    }
    else if ( pMastery->bySkillToolTipType == 1 )
    {
        swprintf_s(szText, 2048, L"%s ", Text(pMastery->strNameCode));
        strBonus.append(szText, wcslen(szText));
        swprintf_s(szText, 2048, Text(L"PARAM_MASTERY_ATT_INCREASE"), byLevel);
        strBonus.append(szText, wcslen(szText));
    }
    if ( !strBonus.empty() )
        pBubble->AddTextLine(strBonus, 0, kColorRequirement, 0, 1);
    strBonus.assign(L"", 0);

    if ( byLevel < 120 )
    {
        // The next level's requirements.
        strBonus.assign(1, L'\n');
        pBubble->AddTextLine(strBonus, 0, kColorWhite, 0, 1);
        swprintf_s(szText, 2048, Text(L"PARAM_CONDITION_OF_NEXT_LEVEL"));
        strBonus.assign(szText, wcslen(szText));
        pBubble->AddDiamondTextLine(strBonus, 0, kColorRequirement, 1, 1);

        DWORD dwColor = g_pLocalPlayer->m_byLevel < byLevel + 1 ? kColorUnmet : kColorRequirement;
        swprintf_s(szText, 2048, L"%s: %d", Text(L"PARAM_CHARACTER_LEVEL"), byLevel + 1);
        strBonus.assign(szText, wcslen(szText));
        pBubble->AddTextLine(strBonus, 0, dwColor, 0, 1);

        int nRequiredSp = 0;
        if ( byLevel )
            nRequiredSp = CGlobalDataManager_GetLevelData(&g_GlobalDataManager, byLevel)->nExp_M;
        dwColor = g_pLocalPlayer->m_dwSkillPoints < (DWORD)nRequiredSp ? kColorUnmet : kColorRequirement;
        swprintf_s(szText, 2048, L"%s : %d", Text(L"PARAM_REQ_SP"), nRequiredSp);
        strBonus.assign(szText, wcslen(szText));
        pBubble->AddTextLine(strBonus, 0, dwColor, 0, 1);
    }
}

// 0x672990
void CIFSlotWithHelp::AppendRentalInfo(CIFHelperBubbleWindow* pBubble)
{
    LWString strBlank(L" ");
    LWString strLine;
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    SRentItemRecord* pRent = m_pItem->GetRentInfo();
    DWORD dwState = pRent->GetState();
    DWORD dwFlags = pRent->GetFlags();
    WORD  wDeleteWhenOver = pRent->GetValue08();
    WORD  wRenewable = pRent->GetValue0A();
    // 0x666F80 (index IsTypeId_3_3_12_7): consumable TypeID3 12, TypeID4 7.
    STypeID type(pRecord->wTypeBits);
    bool bTimedItem = type.IsItem() && type.GetTID2() == 3 && type.GetTID3() == 12 && type.GetTID4() == 7;
    wchar_t szLine[256];

    if ( !dwFlags )
        return;
    pBubble->AddTextLine(strBlank, 0, 0, 0, 1);

    if ( dwState == SRentItemRecord::RENT_STATE_NOT_YET )
    {
        if ( dwFlags & SRentItemRecord::RENT_FLAG_PERIOD )
        {
            struct tm tmBegin = *pRent->GetBeginTm();
            struct tm tmEnd = *pRent->GetEndTm();
            swprintf_s(szLine, 255, L"%s", Text(L"UIIT_STT_RENT_USED_TIME"));
            strLine.assign(szLine, wcslen(szLine));
            pBubble->AddTextLine(strLine, 0, kColorRequirement, 0, 2);
            swprintf_s(szLine, 256, L"%d%s %d%s %d%s ~ %d%s %d%s %d%s",
                       tmBegin.tm_year + 1900, Text(L"PARAM_YEAR"), tmBegin.tm_mon + 1, Text(L"PARAM_MONTH"),
                       tmBegin.tm_mday, Text(L"PARAM_DAY"),
                       tmEnd.tm_year + 1900, Text(L"PARAM_YEAR"), tmEnd.tm_mon + 1, Text(L"PARAM_MONTH"),
                       tmEnd.tm_mday, Text(L"PARAM_DAY"));
            strLine.assign(szLine, wcslen(szLine));
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        }
    }
    else if ( dwState == SRentItemRecord::RENT_STATE_ACTIVE )
    {
        if ( dwFlags & SRentItemRecord::RENT_FLAG_DURATION )
        {
            swprintf_s(szLine, 255, L"%s", Text(bTimedItem ? L"UIIT_STT_REMAIN_TIME" : L"UIIT_STT_RENT_USED_TIME"));
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kColorRequirement, 0, 2);
            __int64 n64Left = pRent->GetDuration();
            int nDays = (int)(n64Left / 86400000);
            DWORD dwRest = (DWORD)(n64Left % 86400000);
            swprintf_s(szLine, 255, L"%d%s %d%s %d%s", nDays, Text(L"PARAM_DAY"), dwRest / 3600000,
                       Text(L"PARAM_HOUR"), dwRest % 3600000 / 60000, Text(L"PARAM_MINUTE"));
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        }
        if ( dwFlags & SRentItemRecord::RENT_FLAG_PERIOD )
        {
            struct tm tmEnd = *pRent->GetEndTm();
            swprintf_s(szLine, 256, L"%s ", Text(L"UIIT_STT_RENT_USED_TIME"));
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kColorRequirement, 0, 2);
            LWString strEnd;
            FormatWString(&strEnd, Text(L"UIIT_STT_RENT_END_TIME"), tmEnd.tm_year + 1900, tmEnd.tm_mon + 1,
                          tmEnd.tm_mday);
            strLine = strEnd;
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        }
    }
    else if ( dwState == SRentItemRecord::RENT_STATE_EXPIRED )
    {
        swprintf_s(szLine, 256, L"%s", Text(L"UIIT_STT_RENT_USED_TIME_OVER"));
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
    }

    if ( wDeleteWhenOver == 1 )
    {
        if ( bTimedItem )
            return;
        swprintf_s(szLine, 256, L"%s", Text(L"UIIT_STT_RENT_TIME_OVER_DEL"));
        strLine.assign(szLine, wcslen(szLine));
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
    }
    if ( wRenewable == 1 )
    {
        swprintf_s(szLine, 256, L"%s", Text(L"UIIT_STT_RENT_RENEW_POSSIBLE"));
        strLine.assign(szLine, wcslen(szLine));
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
    }
}
