#include "CIFMagicStateBoard.h"
#include "CIFStateSlot.h"
#include "CIFGauge.h"
#include "CIFBuffViewer.h"                      // GetStateIconPath
#include "CIFMessageBox.h"
#include "CIFHelperBubbleWindow.h"
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID
#include "CGInterface.h"                        // g_pCGInterface
#include "CMessageBoxManager.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SInterfaceNetSenderView.h"            // g_InterfaceNetSender
#include "SAbnormalState.h"
#include "SAttachedEffectInfo.h"
#include "StringConvert.h"                      // WideToLString
#include "Data/CSkillData.h"
#include "Data/CItemData.h"
#include "EngineCommon/EngineMath.h"            // Vector3
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEC928 (registered at 0xD73C50): "CIFMagicStateBoard", sizeof 0x3A0, base CIFWnd.
SGWndRuntimeClass g_CIFMagicStateBoardRuntimeClass("CIFMagicStateBoard", CIFMagicStateBoard::CreateObject,
                                                   CIFMagicStateBoard::DestroyObject, &g_CIFWndRuntimeClass,
                                                   sizeof(CIFMagicStateBoard), 0);

// --- unported callees ---
// 0x800A10 (12790 bytes, not ported yet): the tooltip text of the hovered icon into the bubble.
extern CIFWnd* (__thiscall* CIFMagicStateBoard_BuildHoveredStateTooltip)(CIFMagicStateBoard* pBoard,
                                                                          CIFHelperBubbleWindow* pBubble); // 0x800A10
// 0x77BA50 (free, index GetTimeThresholds): the two hour thresholds of the Vietnam fatigue condition.
extern const BYTE* (__cdecl* GetTimeThresholds)();                                         // 0x77BA50
// 0x82F2B0 (free, index LookupBufStatusByName; stdcall): the buff-status entry named *pName; its byte
// +0x2C is the count RefreshSkillStateCount reads (dwCode is not read).
struct SBufStatusCountView
{
    BYTE abyHead[0x2C];
    BYTE byCount;           // +0x2C
};
extern SBufStatusCountView* (__stdcall* LookupBufStatusCount)(DWORD dwCode, const LString* pName); // 0x82F2B0
// The data CGInterface::FindOwnedData keeps for a special state of kind 12 (owner unresolved).
struct SOwnedTimerData
{
    DWORD adwHead[3];
    DWORD dwDurationSeconds;    // +0x0C
    DWORD dwRemainingSeconds;   // +0x10
};

namespace
{
    const char* const    s_szBuffEffect      = "icon\\buf_effect.ddj";
    const char* const    s_szDisappearSound  = "prim\\snd\\ui\\buf_disappear.wav";
    const DWORD          SPECIAL_OPERATION_SKILL = 0xC0000000;   // the "operation stop" pseudo skill
    const DWORD          STATE_TIME_BOMB     = 0x1000000;        // its duration is unknown
    const __int64        NO_END              = -1;
    const __int64        ONE_HOUR_MS         = 3600000;
    const __int64        ONE_DAY_MS          = 86400000;
    const __int64        TEN_MINUTES_MS      = 600000;
    const DWORD          BUFF_STATUS_CODE    = 0x55493031;        // passed to LookupBufStatusByName (unused)
    const int            MSGBOX_CONFIRM_CANCEL_BUFF = 32;          // CMessageBoxManager type
    const int            SIMPLE_MSGBOX_TC_PASS  = 9;               // "simple_msgbox_type" of the boxes
    const int            SIMPLE_MSGBOX_GOLDTIME = 10;

    // The rows a list of nCount icons takes.
    int RowCount(int nCount)
    {
        return (nCount - 1 <= 0 ? 0 : nCount - 1) / CIFMagicStateBoard::COLUMN_COUNT + 1;
    }

    // Both gauges of the icon show fFill.
    void SetGaugeFill(CIFGauge* pGauge, float fFill)
    {
        pGauge->m_fCurrent = fFill;
        pGauge->m_fTarget = fFill;
    }

    // The confirmation box (layout "simple") with the title UIIT_STT_CONFIRM_BOX and the buttons yes / no.
    CIFMessageBox* CreateConfirmBox()
    {
        return g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(L""), LWString(L"UIIT_STT_CONFIRM_BOX"),
                                                  CIFMessageBox::LISTBUTTONS_YES_NO, NULL);
    }
}

// 0x806350
CIFMagicStateBoard::CIFMagicStateBoard()   // : CIFWnd() (0x654520)
    : m_pSkillData(NULL)
{
}

// 0x806210 (scalar deleting 0x806440, CTextBoard thunk 0x806330): the two maps (their values are not
// freed), the two lists (the icons stay with the window tree), then ~CIFWnd (0x653720).
CIFMagicStateBoard::~CIFMagicStateBoard()
{
}

// 0x806460
CIFMagicStateBoard* CIFMagicStateBoard::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMagicStateBoard));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMagicStateBoard();
}

// 0x7FD9B0
void CIFMagicStateBoard::DestroyObject(CIFMagicStateBoard* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMagicStateBoard();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x806320)
void* CIFMagicStateBoard::GetClassMetadataAddress()
{
    return &g_CIFMagicStateBoardRuntimeClass;
}

// slot 1 (0x806340): the dword at record+0x0C (0xEEC934).
int CIFMagicStateBoard::GetClassMetadataValue()
{
    return (int)g_CIFMagicStateBoardRuntimeClass.pParent;
}

// slot 5 (0x8050A0)
void CIFMagicStateBoard::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_REFRESH )
        return;
    if ( IsAncestorOf(CGWnd::GetHoverWindow()) )
        ShowStateTooltip();
    if ( !g_pLocalPlayer )
        return;
    LVector<SAttachedEffectInfo>::Type vecEffects;
    if ( g_pLocalPlayer->CollectAttachedEffectInfos(&vecEffects) )
    {
        for ( LVector<SAttachedEffectInfo>::Type::iterator it = vecEffects.begin(); it != vecEffects.end(); ++it )
            SetSkillAdmittanceState(it->nSkillId, it->bDetected);
        RefreshAdmittanceStates();
    }
}

// slot 10 (0x7FEDA0)
char CIFMagicStateBoard::OnCreate(int /*nParam*/)
{
    AddTimer(TIMER_REFRESH, 1000);
    AcquireCachedTextureByName(LString(s_szBuffEffect));
    return 1;
}

// slot 11 (0x7FEE40)
char CIFMagicStateBoard::OnDestroy()
{
    m_listTimed.clear();
    m_listLower.clear();
    m_mapSkillStates.clear();
    m_mapItemStates.clear();
    ReleaseCachedTextureByName(LString(s_szBuffEffect));
    return 1;
}

// slot 12 (0x8056A0)
void CIFMagicStateBoard::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();

    // The timed list. A skill buff whose disappear effect has ended and a timed event whose time is up
    // leave the board.
    DWORD dwFrameTime = g_dwElapsedTime;
    StateList::iterator it = m_listTimed.begin();
    while ( it != m_listTimed.end() )
    {
        SMagicState& state = *it;
        CIFGauge* pGauge = state.pSlot->m_pGauge;
        if ( state.llDuration == NO_END )
        {
            SetGaugeFill(pGauge, 1.0f);
        }
        else
        {
            state.llElapsed += dwFrameTime;
            if ( state.llElapsed > state.llDuration )
            {
                state.llElapsed = state.llDuration;
                if ( state.dwId == SPECIAL_OPERATION_SKILL )
                {
                    RemoveSkillState(SPECIAL_OPERATION_SKILL, 0);
                    break;
                }
            }
            SetGaugeFill(pGauge, (float)((double)(state.llDuration - state.llElapsed) / (double)state.llDuration));
        }

        CIFStateSlot* pSlot = state.pSlot;
        if ( pSlot->m_byEffectMode == CIFStateSlot::EFFECT_MODE_DISAPPEAR
             && pSlot->m_byEffectState == CIFStateSlot::EFFECT_STATE_DONE )
        {
            ReleaseStateSlot(&state);
            it = m_listTimed.erase(it);
            LayoutStateIcons();
            continue;
        }
        if ( state.byKind == SMagicState::KIND_PREMIUM_ITEM )
        {
            // The premium timers run only while the player fights; the second one first.
            CIFGauge* pSecondGauge = pSlot->m_pSecondGauge;
            if ( state.llSecondTotal == NO_END )
            {
                SetGaugeFill(pSecondGauge, 1.0f);
            }
            else if ( !state.bPaused )
            {
                DWORD dwFirst = state.dwFirstTimer;
                DWORD dwSecond = state.dwSecondTimer;
                if ( g_pLocalPlayer->GetInCombat() == 1 )
                {
                    DWORD dwSpent = dwFrameTime;
                    bool bFirstRuns = true;
                    if ( dwSecond )
                    {
                        if ( dwSecond > dwFrameTime )
                        {
                            dwSecond -= dwFrameTime;
                            bFirstRuns = false;
                        }
                        else
                        {
                            dwSpent = dwFrameTime - dwSecond;
                            // BUG(CL-2145): the time the second timer used up is taken off the frame
                            // time of every later icon of this update.
                            dwFrameTime -= dwSecond;
                            dwSecond = 0;
                        }
                    }
                    if ( bFirstRuns )
                        dwFirst = dwFirst <= dwSpent ? 0 : dwFirst - dwSpent;
                }
                const __int64 llLeft = (__int64)dwFirst + (__int64)dwSecond;
                SetGaugeFill(pSecondGauge, llLeft < state.llSecondTotal
                                               ? (float)((double)llLeft / (double)state.llSecondTotal) : 1.0f);
                state.dwFirstTimer = dwFirst;
                state.dwSecondTimer = dwSecond;
            }
        }
        if ( state.byKind == SMagicState::KIND_TIMED_EVENT && state.llElapsed >= state.llDuration )
        {
            ReleaseStateSlot(&state);
            it = m_listTimed.erase(it);
            LayoutStateIcons();
            continue;
        }
        ++it;
    }

    // The lower list: the gauges only.
    const DWORD dwLowerFrameTime = g_dwElapsedTime;
    for ( StateList::iterator itLower = m_listLower.begin(); itLower != m_listLower.end(); ++itLower )
    {
        SMagicState& state = *itLower;
        CIFGauge* pGauge = state.pSlot->m_pGauge;
        if ( state.llDuration == NO_END )
        {
            SetGaugeFill(pGauge, 1.0f);
            continue;
        }
        state.llElapsed += dwLowerFrameTime;
        if ( state.llElapsed > state.llDuration )
            state.llElapsed = state.llDuration;
        SetGaugeFill(pGauge, (float)((double)(state.llDuration - state.llElapsed) / (double)state.llDuration));
    }
}

// slot 29 (0x800430)
int CIFMagicStateBoard::StubReturnZero29(int /*nFlags*/, int x, int y)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( !it->pSlot->HitTestPoint(x, y) )
            continue;
        SMagicState& state = *it;
        if ( !m_mapSkillStates.empty() && state.byKind == SMagicState::KIND_COMPOSITE )
            g_pCGInterface->ToggleCompositeItemWnd(1, state.dwId);
        if ( state.byKind == SMagicState::KIND_TC_BUFF && state.llElapsed >= ONE_HOUR_MS )
        {
            if ( CIFMessageBox* pBox = CreateConfirmBox() )
            {
                wchar_t szText[128];
                swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_CTL_TC_PASS_BUFF")->c_str());
                pBox->SetMessageText(LWString(szText), 0xFFFFFFFF, 1);
                pBox->SetParam("simple_msgbox_type", SIMPLE_MSGBOX_TC_PASS);
            }
        }
        if ( state.byKind == SMagicState::KIND_PREMIUM_ITEM && !state.dwPremiumFlag )
        {
            if ( CIFMessageBox* pBox = CreateConfirmBox() )
            {
                pBox->SetParam("simple_msgbox_type", SIMPLE_MSGBOX_GOLDTIME);
                wchar_t szText[128];
                if ( state.bPaused == 0 || state.bPaused == 1 )
                {
                    const wchar_t* pszKey = state.bPaused ? L"UIIT_STT_GOLDTIME_PAUSE_STOP"
                                                          : L"UIIT_STT_GOLDTIME_PAUSE_START";
                    swprintf_s(szText, 128, g_TextStringManager.GetText(pszKey)->c_str());
                    pBox->SetParam("active_state", state.bPaused ? 0 : 1);
                    pBox->SetParam("category_premium_item", state.byPremiumCategory);
                    pBox->SetParam("id", state.dwId);
                }
                // BUG(CL-2146): with another pause value the text is left uninitialised.
                pBox->SetMessageText(LWString(szText), 0xFFFFFFFF, 1);
            }
        }
    }
    return 1;
}

// slot 32 (0x7FDA40)
int CIFMagicStateBoard::StubReturnZero32(int /*nFlags*/, int /*x*/, int /*y*/)
{
    SetCapture();
    return 1;
}

// slot 33 (0x800820)
int CIFMagicStateBoard::StubReturnZero33(int /*nFlags*/, int x, int y)
{
    if ( !IsCapture() )
        return 1;
    ReleaseCapture();
    StateList::iterator it = m_listTimed.begin();
    for ( ; it != m_listTimed.end(); ++it )
    {
        if ( it->pSlot->HitTestPoint(x, y) )
            break;
    }
    if ( it == m_listTimed.end() )
        return 1;
    SMagicState& state = *it;
    if ( state.pSlot->m_byEffectMode == CIFStateSlot::EFFECT_MODE_DISAPPEAR )
        return 1;
    const DWORD dwSkillId = state.dwId;
    if ( state.byKind != SMagicState::KIND_SKILL )
        return 1;
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    if ( pSkill->m_params.pNbuf && !pSkill->m_params.pLnks )
        return 1;
    SSkillRecord* pRecord = g_GlobalDataManager.GetSkillData(dwSkillId);
    if ( !pRecord )
        return 1;
    if ( pSkill->m_params.pCbuf )
    {
        // A buff that asks before it is cancelled.
        g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, MSGBOX_CONFIRM_CANCEL_BUFF,
                                                                 dwSkillId, g_dwLocalPlayerGID, LWString(L""));
    }
    else if ( pRecord->dwID != SPECIAL_OPERATION_SKILL )
    {
        g_InterfaceNetSender.SendSilkMallItemCancel(dwSkillId, pSkill->m_params.pLnks ? state.dwToken : 0);
    }
    return 1;
}

// new slot 49 (0x8051A0)
void CIFMagicStateBoard::ShowStateTooltip()
{
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->GetHelperBubble();
    if ( !pBubble )
        return;
    pBubble->m_pTextBox->SetExtentAlias(200, 1);
    CIFWnd* pHovered = BuildHoveredStateTooltip(pBubble);
    if ( !pHovered )
        return;
    pBubble->SetVisible(1);
    pBubble->m_pTargetWnd = pHovered;
    pBubble->ResizeToText();
    RECT rc;
    GetRect(&rc);
    pBubble->PositionNear(&rc, m_dwTooltipAnchor);
    pBubble->RequestTailReorder();
}

// 0x800A10
CIFWnd* CIFMagicStateBoard::BuildHoveredStateTooltip(CIFHelperBubbleWindow* pBubble)
{
    return CIFMagicStateBoard_BuildHoveredStateTooltip(this, pBubble);
}

// 0x7FDA20
bool CIFMagicStateBoard::CanDisplaySkill(DWORD /*dwSkillId*/)
{
    const DWORD* pDura = m_pSkillData->m_params.pDura;
    return !pDura || *pDura;
}

// 0x7FFC10
void CIFMagicStateBoard::LayoutStateIcons()
{
    POINT ptOrigin;
    GetPosition(&ptOrigin);
    int nTimed = 0;
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it, ++nTimed )
    {
        const SMagicState state = *it;   // the original lays out a copy
        CIFStateSlot* pSlot = state.pSlot;
        pSlot->MoveTo(ptOrigin.x + CELL_WIDTH * (nTimed % COLUMN_COUNT),
                      ptOrigin.y + CELL_HEIGHT * (nTimed / COLUMN_COUNT));
        pSlot->SetIcon(GetStateIconPath(state.byKind, state.dwId, state.bPaused));
        pSlot->m_pGauge->SetVisible(state.llDuration != NO_END ? 1 : 0);
        if ( pSlot->m_pSecondGauge )
            pSlot->m_pSecondGauge->SetVisible(state.llSecondTotal != NO_END ? 1 : 0);
    }
    const int nTimedRows = RowCount(nTimed);
    int nLower = 0;
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it, ++nLower )
    {
        const SMagicState state = *it;
        CIFStateSlot* pSlot = state.pSlot;
        pSlot->MoveTo(ptOrigin.x + CELL_WIDTH * (nLower % COLUMN_COUNT),
                      CELL_HEIGHT * (nTimedRows + nLower / COLUMN_COUNT) + ptOrigin.y + 2);
        pSlot->SetIcon(GetStateIconPath(state.byKind, state.dwId, 1));
        pSlot->m_pGauge->SetVisible(state.llDuration != NO_END ? 1 : 0);
        if ( pSlot->m_pSecondGauge )
            pSlot->m_pSecondGauge->SetVisible(1);
    }
    SetExtentAlias(BOARD_WIDTH, CELL_HEIGHT * (RowCount(nLower) + nTimedRows));
}

// 0x800030
bool CIFMagicStateBoard::HasState(BYTE byKind, DWORD dwId)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind == byKind && it->dwId == dwId )
            return true;
    }
    return false;
}

// 0x800100
void CIFMagicStateBoard::SetSkillAdmittanceState(DWORD dwSkillId, BYTE bAdmittance)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId )
            it->pSlot->SetAdmittanceState(bAdmittance);
    }
}

// 0x800160
void CIFMagicStateBoard::RefreshAdmittanceStates()
{
    SMagicState* pLastActive = NULL;
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind != SMagicState::KIND_SKILL )
            continue;
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(it->dwId);
        if ( pSkill->m_params.pHste )
        {
            it->pSlot->SetAdmittanceState(1);
            if ( *pSkill->m_params.pHste )
                pLastActive = &*it;
        }
        if ( pSkill->m_params.pHst2 )
        {
            it->pSlot->SetAdmittanceState(1);
            if ( *pSkill->m_params.pHst2 )
                pLastActive = &*it;
        }
    }
    if ( pLastActive )
        pLastActive->pSlot->SetAdmittanceState(0);
}

// 0x800210
SMagicState* CIFMagicStateBoard::FindAbnormalState(DWORD dwStateBit)
{
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_ABNORMAL && it->dwId == dwStateBit )
            return &*it;
    }
    return NULL;
}

// 0x800380
SMagicState* CIFMagicStateBoard::FindSkillState(DWORD dwSkillId, DWORD dwToken)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId && it->dwToken == dwToken )
            return &*it;
    }
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId && it->dwToken == dwToken )
            return &*it;
    }
    return NULL;
}

// 0x803C10
int CIFMagicStateBoard::FindAvailableSlotId()
{
    int nLast = 0;
    bool bAny = false;
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        const int nId = it->pSlot->GetControlId();
        if ( (unsigned int)(nId - nLast) > 1 )
            return nLast + 1;
        nLast = nId;
        bAny = true;
    }
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it )
    {
        const int nId = it->pSlot->GetControlId();
        if ( (unsigned int)(nId - nLast) > 1 )
            return nLast + 1;
        nLast = nId;
        bAny = true;
    }
    return bAny ? nLast + 1 : 0;
}

// 0x803CD0
void CIFMagicStateBoard::CreateStateSlot(SMagicState* pState, BYTE bOwn)
{
    BYTE bSecondGauge = 0;
    BYTE bFramed = 0;
    BYTE bSkill = 0;
    if ( pState->byKind == SMagicState::KIND_PREMIUM_ITEM )
    {
        bSecondGauge = 1;
    }
    else if ( pState->byKind == SMagicState::KIND_SKILL )
    {
        bSkill = 1;
        bFramed = g_GlobalDataManager.FindSkillDataOnDemand(pState->dwId)->m_params.pLnks != NULL;
    }
    if ( pState->pSlot )
        CGWnd::ScheduleWindowDelete(pState->pSlot);
    const int nSlotId = FindAvailableSlotId();
    RECT rcSlot = { 0, 0, ICON_SIZE, ICON_SIZE };
    pState->pSlot = static_cast<CIFStateSlot*>(
        CGWnd::CreateWnd(this, &g_CIFStateSlotRuntimeClass, &rcSlot, nSlotId, 0));
    pState->pSlot->SetIconSize(ICON_SIZE, ICON_SIZE);
    pState->pSlot->AddStyle(CIFWnd::STYLE_TOOLTIP);
    pState->pSlot->CreateSlotContents(1, bSecondGauge, bFramed, bOwn, bSkill);
}

// 0x803E00
void CIFMagicStateBoard::RefreshItemStateData()
{
    for ( ItemStateMap::iterator it = m_mapItemStates.begin(); it != m_mapItemStates.end(); ++it )
        g_InterfaceNetSender.SendItemStateRequest(it->second->dwKind, it->second->dwRefItemId);
}

// 0x803E70
void CIFMagicStateBoard::SetPremiumStateFlag(BYTE byCategory, DWORD dwId, DWORD dwFlag)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byPremiumCategory == byCategory && it->dwId == dwId )
            it->dwPremiumFlag = dwFlag;
    }
}

// 0x8048C0
void CIFMagicStateBoard::AddSkillState(DWORD dwSkillId, DWORD dwToken, BYTE bOwn, DWORD dwStartTime, DWORD dwNow,
                                       LString strName, BYTE bNoSlot)
{
    SMagicState state;
    state.byKind = SMagicState::KIND_SKILL;
    state.dwId = dwSkillId;
    state.dwStartTime = dwStartTime;
    state.dwToken = dwToken;
    state.strName = strName;
    state.llElapsed = 0;
    m_pSkillData = NULL;
    m_pSkillData = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    if ( !CanDisplaySkill(dwSkillId) )
        return;
    CSkillData* pSkill = m_pSkillData;
    state.bTimed = 1;
    if ( !bOwn && pSkill->m_params.pBbuf )
        state.bTimed = 0;   // a server debuff: the lower list
    if ( !pSkill->m_params.pDura || pSkill->m_params.apEfr[2] )
    {
        state.llDuration = NO_END;
    }
    else if ( *pSkill->m_params.pDura )
    {
        // The duration counts from dwStartTime; the elapsed part is what is left of it at dwNow.
        state.llDuration = (DWORD)(*pSkill->m_params.pDura + dwStartTime);
        if ( dwNow )
            state.llElapsed = state.llDuration - (__int64)dwNow;
    }
    StateList& list = state.bTimed ? m_listTimed : m_listLower;
    if ( !bNoSlot )
    {
        CreateStateSlot(&state, bOwn);
        list.push_back(state);
    }
    LayoutStateIcons();
}

// 0x804AB0
void CIFMagicStateBoard::UpdateSkillStateTime(DWORD dwSkillId, DWORD dwToken, DWORD dwNow)
{
    SMagicState* pState = FindSkillState(dwSkillId, dwToken);
    if ( !pState )
        return;
    m_pSkillData = g_GlobalDataManager.FindSkillDataOnDemand(pState->dwId);
    if ( !CanDisplaySkill(pState->dwId) )
        return;
    const DWORD* pDura = m_pSkillData->m_params.pDura;
    if ( pDura && !m_pSkillData->m_params.apEfr[2] && *pDura && dwNow )
        pState->llElapsed = (DWORD)(*pDura + pState->dwStartTime - dwNow);
}

// 0x804B30
void CIFMagicStateBoard::RemoveSkillState(DWORD dwSkillId, DWORD dwToken)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId && it->dwToken == dwToken )
        {
            // The icon plays its disappear effect; UpdateChildrenAndOrder removes it afterwards.
            it->pSlot->SetEffectTexture(LString(s_szBuffEffect), CIFStateSlot::EFFECT_MODE_DISAPPEAR);
            it->pSlot->StartDisappearEffect();
            Vector3 vPos;
            vPos.x = g_pLocalPlayer->m_vWorldPos.x;
            vPos.y = g_pLocalPlayer->m_vWorldPos.y;
            vPos.z = g_pLocalPlayer->m_vWorldPos.z;
            g_pSoundBody->PlayOneShotSound(LString(s_szDisappearSound), &vPos, 1.0f);   // slot 12
            it->dwToken = 0;
            break;
        }
    }
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId && it->dwToken == dwToken )
        {
            ReleaseStateSlot(&*it);
            m_listLower.erase(it);
            LayoutStateIcons();
            return;
        }
    }
}

// 0x804CF0
void CIFMagicStateBoard::UpdateState(const SMagicState* pState, BYTE bAdd)
{
    StateList& list = pState->bTimed ? m_listTimed : m_listLower;
    if ( bAdd )
    {
        for ( StateList::iterator it = list.begin(); it != list.end(); ++it )
        {
            if ( it->bTimed == pState->bTimed && it->byKind == pState->byKind && it->dwId == pState->dwId
                 && it->dwToken == pState->dwToken )
            {
                it->llElapsed = pState->llElapsed;
                it->dwFirstTimer = pState->dwFirstTimer;
                it->dwSecondTimer = pState->dwSecondTimer;
                it->bPaused = pState->bPaused;
                it->dwPremiumFlag = pState->dwPremiumFlag;
                return;
            }
        }
        SMagicState newState = *pState;
        CreateStateSlot(&newState, 0);
        list.push_back(newState);
        return;
    }
    for ( StateList::iterator it = list.begin(); it != list.end(); ++it )
    {
        if ( it->bTimed == pState->bTimed && it->byKind == pState->byKind && it->dwId == pState->dwId
             && it->dwToken == pState->dwToken )
        {
            ReleaseStateSlot(&*it);
            list.erase(it);
            return;
        }
    }
}

// 0x804E20
void CIFMagicStateBoard::ClearMagicStates(BYTE bKeepTimed)
{
    if ( !bKeepTimed )
    {
        ClearStateList(m_listTimed);
        ClearStateList(m_listLower);
        return;
    }
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); )
    {
        if ( it->byKind == SMagicState::KIND_SKILL )
        {
            CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(it->dwId);
            if ( !pSkill->m_params.pCbuf && !pSkill->m_params.pNbuf
                 && pSkill->GetRecord()->dwID != SPECIAL_OPERATION_SKILL )
            {
                ReleaseStateSlot(&*it);
                it = m_listTimed.erase(it);
                continue;
            }
        }
        ++it;
    }
    ClearStateList(m_listLower);
}

// 0x805A40
void CIFMagicStateBoard::UpdateSpecialState(BYTE byKind, DWORD dwId, BYTE bAdd, DWORD dwRemaining, DWORD dwParam,
                                            BYTE bPaused, BYTE byCategory)
{
    SMagicState state;
    state.byKind = byKind;
    state.dwId = dwId;
    m_pSkillData = NULL;
    switch ( byKind )
    {
    case SMagicState::KIND_PREMIUM_ITEM:
    {
        // Param1: the duration (s), Param3: the total of the two timers; dwParam: their seconds left.
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwId);
        state.bTimed = 1;
        state.llDuration = 1000LL * (int)pItem->adwParamType[0];
        state.llElapsed = state.llDuration - 1000LL * dwRemaining;
        state.llSecondTotal = (int)pItem->adwParamType[2];
        state.dwFirstTimer = 1000 * LOWORD(dwParam);
        state.dwSecondTimer = 1000 * HIWORD(dwParam);
        state.bPaused = bPaused;
        state.byPremiumCategory = byCategory;
        break;
    }
    case 4:
    case 5:
    {
        CItemData* pData = g_GlobalDataManager.FindItemDataOnDemand(dwId);
        state.bTimed = 1;
        state.llElapsed = 0;
        if ( dwRemaining )
        {
            // Kind 4: Param2, kind 5: Param1 (seconds).
            const int nSeconds = (int)pData->GetRecord()->adwParamType[byKind == 4 ? 1 : 0];
            state.llDuration = (__int64)nSeconds * 1000;
            state.llElapsed = state.llDuration - 1000LL * dwRemaining;
        }
        break;
    }
    case 6:
        state.bTimed = 1;
        state.llElapsed = 0;
        if ( dwRemaining )
        {
            state.llDuration = TEN_MINUTES_MS;
            state.llElapsed = (__int64)(1000 * (600 - (unsigned __int64)dwRemaining));
        }
        break;
    case 7:
        state.bTimed = 1;
        state.llDuration = ONE_DAY_MS;
        state.llElapsed = ONE_DAY_MS - (__int64)dwRemaining;
        break;
    case 8:
        state.bTimed = 1;
        if ( dwRemaining )
        {
            state.llDuration = ONE_DAY_MS;
            state.llElapsed = ONE_DAY_MS - (__int64)dwRemaining;
        }
        else
        {
            state.llDuration = NO_END;
            state.llElapsed = NO_END;
        }
        break;
    case 9:     // the Vietnam fatigue condition: the hours of its thresholds
        state.bTimed = 1;
        state.llElapsed = 0;
        if ( dwRemaining )
        {
            if ( dwId == 0 )
            {
                state.llDuration = (__int64)GetTimeThresholds()[0] * ONE_HOUR_MS;
                state.llElapsed = state.llDuration - 1000LL * dwRemaining;
            }
            else if ( dwId == 1 )
            {
                state.llDuration = ((__int64)GetTimeThresholds()[1] - (__int64)GetTimeThresholds()[0]) * ONE_HOUR_MS;
                state.llElapsed = state.llDuration - 1000LL * dwRemaining;
            }
        }
        else if ( dwId == 2 )
        {
            state.llDuration = NO_END;
            state.llElapsed = NO_END;
        }
        break;
    case 10:
    case 13:
        state.bTimed = 1;
        if ( !dwRemaining )
        {
            state.llDuration = NO_END;
            state.llElapsed = NO_END;
            break;
        }
        state.llDuration = 0;
        if ( SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwId) )
            state.llDuration = 1000LL * (int)pItem->adwParamType[0];
        state.llElapsed = state.llDuration - 1000LL * dwRemaining;
        break;
    case 11:
        state.bTimed = 1;
        state.llDuration = NO_END;
        state.llElapsed = NO_END;
        break;
    case 12:
    {
        state.bTimed = 1;
        state.llElapsed = 0;
        const SOwnedTimerData* pData = static_cast<const SOwnedTimerData*>(g_pCGInterface->FindOwnedData(dwId));
        if ( !pData )
            return;
        if ( pData->dwRemainingSeconds )
        {
            state.llDuration = 1000LL * pData->dwDurationSeconds;
            state.llElapsed = state.llDuration - 1000LL * pData->dwRemainingSeconds;
        }
        break;
    }
    case SMagicState::KIND_TIMED_EVENT:
        state.bTimed = 1;
        state.llDuration = (DWORD)(1000 * dwParam);
        state.llElapsed = (__int64)(DWORD)(1000 * dwParam) - (__int64)(DWORD)(1000 * dwRemaining);
        break;
    default:
        break;
    }
    UpdateState(&state, bAdd);
}

// 0x805EA0
void CIFMagicStateBoard::UpdateAbnormalState(DWORD dwStateBit, BYTE bAdd, const SAbnormalState* pState)
{
    SMagicState state;
    state.dwId = dwStateBit;
    state.byKind = SMagicState::KIND_ABNORMAL;
    m_pSkillData = NULL;
    SMagicState* pExisting = FindAbnormalState(dwStateBit);
    if ( bAdd && pExisting )
    {
        pExisting->wAbnormalValue = pState->wValue02;
        pExisting->byAbnormalLevel = pState->byLevel;
        pExisting->llDuration = dwStateBit == STATE_TIME_BOMB ? NO_END : (__int64)pState->dwValue08;
        pExisting->llElapsed = pState->dwValue0C;
        return;
    }
    if ( bAdd )
    {
        state.wAbnormalValue = pState->wValue02;
        state.byAbnormalLevel = pState->byLevel;
        state.llDuration = pState->dwValue08;
        state.llElapsed = pState->dwValue0C;
    }
    state.bTimed = 0;
    UpdateState(&state, bAdd);
}

// 0x805230
void CIFMagicStateBoard::AddSkillStateMapping(DWORD dwValue, DWORD dwKey, BYTE byCount)
{
    SMagicSkillState* pState = new SMagicSkillState;
    pState->dwValue = dwValue;
    pState->dwKey = dwKey;
    pState->byCount = byCount;
    // A key that is already there keeps its old value (the new one leaks).
    m_mapSkillStates.insert(SkillStateMap::value_type(dwKey, pState));
}

// 0x805290
void CIFMagicStateBoard::AddItemStateMapping(DWORD dwKind, DWORD dwRefItemId)
{
    SMagicItemState* pState = new SMagicItemState;
    pState->dwKind = dwKind;
    pState->dwRefItemId = dwRefItemId;
    m_mapItemStates.insert(ItemStateMap::value_type(dwRefItemId, pState));
}

// 0x8052F0
void CIFMagicStateBoard::RemoveSkillStateMapping(DWORD dwKey)
{
    SkillStateMap::iterator it = m_mapSkillStates.find(dwKey);
    if ( it == m_mapSkillStates.end() )
        return;
    free(it->second);   // operator new maps to malloc in this build
    m_mapSkillStates.erase(it);
}

// 0x805360
void CIFMagicStateBoard::RemoveItemStateMapping(DWORD dwRefItemId)
{
    ItemStateMap::iterator it = m_mapItemStates.find(dwRefItemId);
    if ( it == m_mapItemStates.end() )
        return;
    free(it->second);   // operator new maps to malloc in this build
    m_mapItemStates.erase(it);
}

// 0x805430
void CIFMagicStateBoard::DecrementSkillStateCount(DWORD dwKey)
{
    SkillStateMap::iterator it = m_mapSkillStates.find(dwKey);
    if ( it != m_mapSkillStates.end() )
        --it->second->byCount;
}

// 0x805480
void CIFMagicStateBoard::RefreshSkillStateCount(DWORD dwRefItemId, DWORD dwKeyItemId)
{
    CItemData* pItem = g_GlobalDataManager.FindItemDataOnDemand(dwRefItemId);
    CItemData* pKeyItem = g_GlobalDataManager.FindItemDataOnDemand(dwKeyItemId);
    if ( !pItem->GetExtra() )
        return;
    const LString strCode = WideToLString(pKeyItem->GetRecord()->strCodeName);
    const LString strName(strCode.c_str());
    pItem->GetExtra();
    SBufStatusCountView* pStatus = LookupBufStatusCount(BUFF_STATUS_CODE, &strName);
    if ( !pStatus )
        return;
    SkillStateMap::iterator it = m_mapSkillStates.find(dwKeyItemId);
    if ( it != m_mapSkillStates.end() )
        it->second->byCount = pStatus->byCount;
}

// 0x7FDA70
void CIFMagicStateBoard::ReleaseStateSlot(SMagicState* pState)
{
    if ( pState->pSlot )
        CGWnd::DestroyWnd(pState->pSlot);
}

// 0x803DB0
void CIFMagicStateBoard::ClearStateList(StateList& list)
{
    for ( StateList::iterator it = list.begin(); it != list.end(); ++it )
    {
        if ( it->pSlot )
            CGWnd::DestroyWnd(it->pSlot);
    }
    list.clear();
}

// 0x7FDAB0
const char* GetAbnormalStateInfo(DWORD dwStateBit, int nField)
{
    struct SAbnormalStateInfo
    {
        DWORD       dwBit;
        const char* pszIcon;
        const char* pszName;
        const char* pszGroup;
    };
    static const SAbnormalStateInfo s_aInfo[] =
    {
        { 0x00000001, "icon\\stateodd\\s_freeze_icon.ddj",        "FZ",        "PARAM_RESTRICTION" },
        { 0x00000002, "icon\\stateodd\\s_frostbite_icon.ddj",     "FB",        "PARAM_RESTRICTION" },
        { 0x00000004, "icon\\stateodd\\s_electricshock_icon.ddj", "ES",        "PARAM_WEAKLY" },
        { 0x00000008, "icon\\stateodd\\s_burn_icon.ddj",          "BU",        "PARAM_WEAKLY" },
        { 0x00000010, "icon\\stateodd\\s_poisoning_icon.ddj",     "PS",        "PARAM_WEAKLY" },
        { 0x00000020, "icon\\stateodd\\s_zombi_icon.ddj",         "ZB",        "PARAM_CURSING" },
        { 0x00000040, "icon\\stateodd\\s_sleep_icon.ddj",         "SLEEP",     "PARAM_RESTRICTION" },
        { 0x00000080, "icon\\stateodd\\s_root_icon.ddj",          "ROOT",      "PARAM_RESTRICTION" },
        { 0x00000100, "icon\\stateodd\\s_blunting_icon.ddj",      "SLOW",      "PARAM_RESTRICTION" },
        { 0x00000200, "icon\\stateodd\\s_fear_icon.ddj",          "FEAR",      "PARAM_CURSING" },
        { 0x00000400, "icon\\stateodd\\s_myopia_icon.ddj",        "MYOPIA",    "PARAM_CURSING" },
        { 0x00000800, "icon\\stateodd\\s_bleeding_icon.ddj",      "BLOOD",     "PARAM_WEAKLY" },
        { 0x00002000, "icon\\stateodd\\s_dark_icon.ddj",          "DN",        "PARAM_WEAKLY" },
        { 0x00004000, "icon\\stateodd\\s_stun_icon.ddj",          "STUN",      "PARAM_ETC" },
        { 0x00008000, "icon\\stateodd\\s_disease_icon.ddj",       "DISEASE",   "PARAM_CURSING" },
        { 0x00010000, "icon\\stateodd\\s_confusion_icon.ddj",     "CHAOS",     "PARAM_CURSING" },
        { 0x00020000, "icon\\stateodd\\s_decay_icon.ddj",         "CURSE_PD",  "PARAM_WEAKLY" },
        { 0x00040000, "icon\\stateodd\\s_weakness_icon.ddj",      "CURSE_MD",  "PARAM_WEAKLY" },
        { 0x00080000, "icon\\stateodd\\s_powerless_icon.ddj",     "CURSE_STR", "PARAM_WEAKLY" },
        { 0x00100000, "icon\\stateodd\\s_dissociation_icon.ddj",  "CURSE_INT", "PARAM_WEAKLY" },
        { 0x00200000, "icon\\stateodd\\s_panic_icon.ddj",         "CURSE_HP",  "PARAM_CURSING" },
        { 0x00400000, "icon\\stateodd\\s_combustion_icon.ddj",    "CURSIE_MP", "PARAM_CURSING" },
        { 0x01000000, "icon\\stateodd\\s_incubation_icon.ddj",    "TIME_BOMB", "PARAM_CURSING" },
    };
    for ( int i = 0; i < (int)(sizeof(s_aInfo) / sizeof(s_aInfo[0])); ++i )
    {
        if ( s_aInfo[i].dwBit != dwStateBit )
            continue;
        if ( nField == 0 )
            return s_aInfo[i].pszIcon;
        if ( nField == 1 )
            return s_aInfo[i].pszName;
        return nField == 2 ? s_aInfo[i].pszGroup : NULL;
    }
    // An unknown bit: the icon (field 0) and the others are NULL.
    return NULL;
}
