#include "CIFSystemMessage.h"
#include "CIFChatOptionBoard.h"
#include "CIFTextBox.h"
#include "CIFVerticalScroll.h"
#include "CGame.h"                              // g_Game (the game options), GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "SGameOptions.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC268 (registered at 0xD71E20): "CIFSystemMessage", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFSystemMessageRuntimeClass("CIFSystemMessage", CIFSystemMessage::CreateObject,
                                                 CIFSystemMessage::DestroyObject, &g_CIFWndRuntimeClass,
                                                 sizeof(CIFSystemMessage), 0);

// 0xDBDA78: the CIFSystemMessage message map, walked by the dispatcher.
extern BYTE g_CIFSystemMessageMessageMap_DBDA78;

namespace
{
    const char* const s_szLayout      = "resinfo\\ifsystemmessage.txt";

    const int   kRightMargin          = 357;    // the window's left edge from the screen's right edge
    const int   kTopMargin            = 375;    // its top at the full height, from the screen's bottom
    const int   kBottomMargin         = 90;     // its bottom from the screen's bottom
    const int   kScrollShorter        = 57;     // the bar is shorter than the text by this
    const int   kFrame6Taller         = 25;
    const int   kRowHeight            = 14;
    const int   kScrollTrackLength    = 195;
    const int   kScrollToEnd          = 999;
    const int   kOptionHideControls   = 7;      // SGameOptions::abOption00[7]: the controls start hidden
}

// 0x7B8450
CIFSystemMessage::CIFSystemMessage()   // : CIFWnd() (0x654520)
    : m_bControlsVisible(0)
    , m_nSizeStep(2)
    , m_nVisibleLines(6)
    , m_pFilterButton(NULL)
    , m_pSizeButton(NULL)
    , m_pFilterBoard(NULL)
    , m_pTextBox(NULL)
    , m_pScroll(NULL)
{
    m_bConsumeMouse = 0;
}

// 0x7B84C0 (scalar deleting 0x7B8780)
CIFSystemMessage::~CIFSystemMessage()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x7B8710
CIFSystemMessage* CIFSystemMessage::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSystemMessage));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSystemMessage();
}

// 0x7B8420
void CIFSystemMessage::DestroyObject(CIFSystemMessage* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSystemMessage();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7B84B0)
void* CIFSystemMessage::GetClassMetadataAddress()
{
    return &g_CIFSystemMessageRuntimeClass;
}

// slot 1 (0x7B8700): the dword at record+0x0C (0xEEC274).
int CIFSystemMessage::GetClassMetadataValue()
{
    return (int)g_CIFSystemMessageRuntimeClass.pParent;
}

// slot 3 (0x7B8440)
void* CIFSystemMessage::GetSharedDispatchMetadata()
{
    return &g_CIFSystemMessageMessageMap_DBDA78;
}

// slot 10 (0x7BC150)
char CIFSystemMessage::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pFilterButton = m_resource.FindValueByKey(CONTROL_FILTER_BUTTON, true);
    m_pSizeButton = m_resource.FindValueByKey(CONTROL_SIZE_BUTTON, true);
    m_pFilterBoard = static_cast<CIFChatOptionBoard*>(m_resource.FindValueByKey(CONTROL_FILTER_BOARD, true));
    m_pScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pTextBox = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_TEXT_BOX, true));

    // The text box: its owner, 14-pixel rows, 100 lines kept, the lines of the height shown at the
    // bottom, wrapped lines indented, bars the text wide; linked to the bar.
    m_pTextBox->m_dw1EC = (DWORD)this;
    m_pTextBox->SetRowHeight(kRowHeight);
    m_pTextBox->m_nMaxItems = MAX_LINES;
    m_pTextBox->m_nMaxVisibleRows = LINES_PER_STEP * m_nSizeStep;
    m_pTextBox->m_bBottomAlign = 1;
    m_pTextBox->SetIndentWrappedLines(1);
    m_pTextBox->SetTextWidthRect(1);
    m_pTextBox->OnScrollPos(0);
    m_pTextBox->SetScrollBar(m_pScroll);
    m_pScroll->Initialize(kScrollTrackLength, 0, 0, 1);
    m_pScroll->ScrollBy(kScrollToEnd);

    // The buttons' tooltips.
    LWString strTooltip;
    strTooltip = *g_TextStringManager.GetText(L"UIIT_STT_MESSAGE_FILTERING");
    m_pFilterButton->SetTooltipText(&strTooltip);
    m_pFilterButton->AddStyle(STYLE_TOOLTIP);
    strTooltip = *g_TextStringManager.GetText(L"UIIT_STT_TOGGLE_CHATING_WINDOW_SETING");
    m_pSizeButton->SetTooltipText(&strTooltip);
    m_pSizeButton->AddStyle(STYLE_TOOLTIP);

    Layout();
    SetControlsVisible(g_Game.m_gameOptions.abOption00[kOptionHideControls] == 0);
    return 1;
}

// slot 36 (0x7B86B0)
int CIFSystemMessage::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    // The original tests the low word of the delta.
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScroll->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScroll->ScrollBy(0);
    return 1;
}

// 0x7B89C0
void CIFSystemMessage::OnSizeButton()
{
    if ( ++m_nSizeStep > MAX_SIZE_STEP )
        m_nSizeStep = 1;
    Layout();
}

// 0x7B8680
void CIFSystemMessage::OnFilterButton()
{
    m_pFilterBoard->SetVisible(m_pFilterBoard->IsVisible() == 0);
}

// 0x7B84E0
void CIFSystemMessage::SetControlsVisible(BYTE bShow)
{
    m_resource.FindValueByKey(CONTROL_FRAME_5, true)->SetVisible(bShow);
    m_resource.FindValueByKey(CONTROL_FRAME_6, true)->SetVisible(bShow);
    m_resource.FindValueByKey(CONTROL_FRAME_7, true)->SetVisible(bShow);
    m_pFilterButton->SetVisible(bShow);
    m_pSizeButton->SetVisible(bShow);
    if ( m_nSizeStep != 1 )
        m_pScroll->SetVisible(bShow);
    if ( m_pFilterBoard->IsVisible() )
        m_pFilterBoard->SetVisible(bShow);
    m_bControlsVisible = bShow;
}

// 0x7B85A0
bool CIFSystemMessage::HitTest(int x, int y)
{
    if ( HitTestPoint(x, y) )
        return true;
    return m_pFilterBoard->IsVisible() && m_pFilterBoard->HitTestPoint(x, y);
}

// 0x7B85F0
bool CIFSystemMessage::IsMessageTypeEnabled(int nType)
{
    switch ( nType )
    {
    case CHANNEL_ALWAYS_0:
    case CHANNEL_NOTICE:
        return true;
    case 1:
    case 2:
    case 3:
    case 4:
        return m_pFilterBoard->IsFilterChecked(nType - 1) != 0;
    case 5:
    case CHANNEL_ALSO_FILTER_5:
        return m_pFilterBoard->IsFilterChecked(4) != 0;
    default:
        return false;
    }
}

// 0x7B87A0
void CIFSystemMessage::Layout()
{
    const SDisplayConfig* pDisplay = GetCurrentDisplayConfig();
    const int x = pDisplay->nScreenWidth - kRightMargin;
    const int nFullTop = pDisplay->nScreenHeight - kTopMargin;
    const int nBottom = pDisplay->nScreenHeight - kBottomMargin;
    const int y = nFullTop + PIXELS_PER_STEP * (MAX_SIZE_STEP - m_nSizeStep);
    m_nVisibleLines = LINES_PER_STEP * m_nSizeStep;
    MoveTo(x, y);
    SIZE size;
    GetSize(&size);
    SetExtentAlias(size.cx, nBottom - y);

    // The bar: shorter than the text, scrolled to the end; hidden at the 1-step height.
    const int nTextHeight = PIXELS_PER_STEP * m_nSizeStep;
    RECT rc;                                            // {x, y, cx, cy}
    m_pScroll->GetRect(&rc);
    m_pScroll->SetTrackLength((short)(nTextHeight - kScrollShorter));
    m_pScroll->SetExtentAlias(rc.right, nTextHeight - kScrollShorter);
    m_pScroll->ScrollBy(kScrollToEnd);
    if ( m_bControlsVisible )
        m_pScroll->SetVisible(m_nSizeStep != 1);

    // The text box shows the lines of the height.
    m_pTextBox->GetRect(&rc);
    m_pTextBox->SetExtentAlias(rc.right, nTextHeight);
    m_pTextBox->m_nMaxVisibleRows = m_nVisibleLines;

    // The frame pieces: 6 grows with the text, 7 goes under it, the size button to 7's bottom.
    CIFWnd* pFrame6 = m_resource.FindValueByKey(CONTROL_FRAME_6, true);
    CIFWnd* pFrame7 = m_resource.FindValueByKey(CONTROL_FRAME_7, true);
    pFrame6->GetRect(&rc);
    pFrame6->SetExtentAlias(rc.right, nTextHeight + kFrame6Taller);
    pFrame6->GetRect(&rc);
    POINT pt;
    pFrame7->GetPosition(&pt);
    pFrame7->MoveTo(pt.x, rc.top + rc.bottom);
    pFrame7->GetRect(&rc);
    m_pSizeButton->GetPosition(&pt);
    m_pSizeButton->GetSize(&size);
    m_pSizeButton->MoveTo(pt.x, rc.top + rc.bottom - size.cy);
}

// 0x7B89E0
void CIFSystemMessage::AppendFilteredMessage(int nAlpha, DWORD dwColor, const wchar_t* pszText, int nType,
                                             int nMaskValue)
{
    if ( !*pszText || nAlpha != FULL_ALPHA )
        return;
    if ( nType >= 1 && nType <= 5 && !m_pFilterBoard->IsFilterChecked(nType - 1) )
        return;
    const LWString strText(pszText);
    if ( m_pTextBox )
        m_pTextBox->AddTextW(strText, 0, dwColor, dwColor, dwColor, 0, nMaskValue);
}
