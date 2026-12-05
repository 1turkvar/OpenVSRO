#include "CIFSlotWithHelp.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // Acquire / ReleaseCachedTextureByName
#include "CIFHelperBubbleWindow.h"              // SetTipText
#include "SGInterfaceView.h"                    // the two tooltip bubbles, the delay managers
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
#include <new>                                  // placement new
#include <stdio.h>                              // sprintf_s
#include <stdlib.h>                             // rand

// --- the game interface (CGInterface, unported; g_pCGInterface 0x110F80C) ---
extern SGInterfaceView*   g_pCGInterface;       // 0x0110F80C
class CIFMainPopup;
class CIFAction;
// Window 25 of the interface (the main popup; inlined 0x798D00 = FindValueByKey(25, 1)).
extern CIFMainPopup* (__thiscall* CGInterface_GetMainPopup)(SGInterfaceView* pIface);          // 0x798D00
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
extern SSkillRunTime* (__thiscall* CSkillRunTimeManager_FindSkill)(void* pManager, DWORD dwSkillId); // 0x9BFCB0
// CGlobalDataManager::GetActionWndRecord (unported member; the CActionWndData of an action id).
extern SActionWndRecord* (__thiscall* CGlobalDataManager_GetActionWndRecord)(CGlobalDataManager* pMgr,
                                                                              DWORD dwActionId); // 0x938090
// CIFCOSCommand (unported, free helpers): the icon path / tooltip of a pet command.
extern const char* CIFCOSCommand_GetCommandIconPath(DWORD dwCosId, DWORD dwCommandId);         // 0x7A0210
extern LWString    CIFCOSCommand_GetCommandTooltip(DWORD dwCosId, DWORD dwCommandId);          // 0x7A0F90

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
        SSkillRunTime* pRunning = CSkillRunTimeManager_FindSkill(g_pCGInterface->pSkillRunTimeManager,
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
        CIFAction* pAction = CIFMainPopup_GetActionWnd(CGInterface_GetMainPopup(g_pCGInterface));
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
        CItemReuseDelayManager* pDelays = g_pCGInterface->pItemReuseDelayManager;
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
                CIFEquipment_ShowEquipSkills(CIFMainPopup_GetEquipmentWnd(CGInterface_GetMainPopup(g_pCGInterface)), 0);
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
        g_pCGInterface->pHelperBubble->SetVisible(0);
        g_pCGInterface->pHelperBubble2->SetVisible(0);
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
    CIFAction* pAction = CIFMainPopup_GetActionWnd(CGInterface_GetMainPopup(g_pCGInterface));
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
            SSkillRunTime* pRunning = CSkillRunTimeManager_FindSkill(g_pCGInterface->pSkillRunTimeManager,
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
