#include "CIFChatViewer.h"
#include "CIFTextBox.h"
#include "CIFEdit.h"
#include "CIFStatic.h"
#include "CIFSelectableArea.h"
#include "CIFVerticalScroll.h"
#include "CLinkedScroll.h"
#include "SIFListItem.h"
#include "CGFontTexture.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CTextStringManager.h"                 // g_TextStringManager
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free
#include <string.h>                             // wcscpy_s
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEC168 (registered at 0xD71870): "CIFChatViewer", sizeof 0x4CC, base CIFWnd.
SGWndRuntimeClass g_CIFChatViewerRuntimeClass("CIFChatViewer", CIFChatViewer::CreateObject,
                                              CIFChatViewer::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFChatViewer), 0);

// 0xDBB6F0: the CIFChatViewer message map, walked by the dispatcher.
extern BYTE g_CIFChatViewerMessageMap_DBB6F0;

// --- unported callees ---
// 0x7AD400 (2766 bytes, not ported yet): the input line keys (OnKeyDownSubmitChat; it also runs the
// chat commands 0x7ADF70).
extern int (__thiscall* CIFChatViewer_OnKeyDownSubmitChat)(CIFChatViewer* pViewer, int nKey, int nParam2,
                                                           int nParam3);                     // 0x7AD400
// CIFChatModeViewer (unported, control 42): one more menu line.
extern void (__thiscall* CIFChatModeViewer_AppendModeLine)(CIFWnd* pModeViewer, LWString strLine);  // 0x7AA0B0
// CIFWhisperList (unported, control 51): a whisper partner joins the list.
extern void (__thiscall* CIFWhisperList_AddWhisperContact)(CIFWnd* pList, const LWString* pName);  // 0x7BC910

namespace
{
    const char* const s_szLayout      = "resinfo\\ifchatviewer.txt";
    const char* const s_szSourceFile  = "D:\\vss-od\\Silkroad\\Client\\client\\IFChatViewer.cpp";
    const int         ASSERT_LINE_NOT_WHISPER = 1627;
    const char* const s_szTabPicture  = "interface\\chattingwnd\\chat_long_tab.ddj";

    const int   CONTROL_TAB_BUTTON_BASE = 100;
    const int   CONTROL_COOLDOWN        = 52;
    const int   CONTROL_FRAME_TOP       = 5;
    const int   CONTROL_FRAME_MIDDLE    = 6;
    const int   CONTROL_FRAME_BOTTOM    = 7;
    const DWORD COOLDOWN_INTERVAL_MS    = 1000;
    const BYTE  LINE_SEQ_MAX            = 0xFA;     // line ids run 1 .. 251
    const int   ROWS_PER_HEIGHT_STEP    = 4;
    const int   PIXELS_PER_HEIGHT_STEP  = 56;
    const int   BOARD_MAX_ITEMS         = 100;
    const int   BOARD_ROW_HEIGHT        = 14;
    const DWORD BOARD_HOVER_COLOR       = 0x66FFFFFF;
    const int   FONT_STATE_UNSELECTED   = 3;        // CGFontTexture::SelectState of an unselected tab
    const int   SCROLL_TO_END           = 999;
    const int   CHAT_TYPE_NO_LINE_ID    = 255;      // AppendChatMessage: lines without an id

    // The input prefix of each board.
    const wchar_t* const s_aszTabPrefix[CIFChatViewer::TAB_COUNT] = { L"", L"#", L"@", L"%", L"&" };

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The next line id of a board (1 .. 251).
    BYTE NextLineSeq(BYTE& bySeq)
    {
        const BYTE byOld = bySeq;
        bySeq = (BYTE)(byOld + 1);
        if ( byOld > LINE_SEQ_MAX )
            bySeq = 1;
        return bySeq;
    }

    // 0x7AAB40 (free in the original): a line on pBoard (when there is one).
    void AppendTextToBoard(CIFTextBox* pBoard, const wchar_t* pszText, DWORD dwData, DWORD dwColor,
                           DWORD dwHoverColor, DWORD dwMaskValue)
    {
        if ( pBoard )
            pBoard->AddTextW(LWString(pszText), dwData, dwColor, dwHoverColor, 0xFFFFFFFF, 0, dwMaskValue);
    }

    // The linked-scroll part of a board.
    CLinkedScroll* LinkOf(CIFTextBox* pBoard)
    {
        return pBoard;
    }
}

// 0x7AD2D0
CIFChatViewer::CIFChatViewer()   // : CIFWnd() (0x654520), the history list and strings
    : m_byRecentSendCount(0)
    , m_nCooldownSeconds(10)
    , m_bCanChat(1)
    , m_nHeightMode(2)
    , m_nVisibleRows(8)
    , m_pSettingButton(NULL)
    , m_bPinned(0)
    , m_ppTabButtons(NULL)
    , m_dw4A8(0)
    , m_bCollapsed(1)
    , m_strLastWhisperTarget(L"")
{
    m_itHistory = m_listHistory.begin();
    m_adw46C[0] = 0;
    m_adw46C[1] = 0;
    m_adw46C[2] = 0;
    m_bConsumeMouse = FALSE;
}

// 0x7AA530 (scalar deleting 0x7AB900, CTextBoard thunk 0x7AA630)
CIFChatViewer::~CIFChatViewer()
{
    if ( m_ppTabButtons )
    {
        free(m_ppTabButtons);       // operator new is malloc in this CRT
        m_ppTabButtons = NULL;
    }
    m_listHistory.clear();
    // Then the strings, the history list and ~CIFWnd (0x653720).
}

// 0x7AF5C0
CIFChatViewer* CIFChatViewer::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChatViewer));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFChatViewer();
}

// 0x7A97D0
void CIFChatViewer::DestroyObject(CIFChatViewer* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFChatViewer();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7AA620)
void* CIFChatViewer::GetClassMetadataAddress()
{
    return &g_CIFChatViewerRuntimeClass;
}

// slot 1 (0x7AA640): the dword at record+0x0C (0xEEC174).
int CIFChatViewer::GetClassMetadataValue()
{
    return (int)g_CIFChatViewerRuntimeClass.pParent;
}

// slot 3 (0x7A9960)
void* CIFChatViewer::GetSharedDispatchMetadata()
{
    return &g_CIFChatViewerMessageMap_DBB6F0;
}

// slot 4 (0x7A9970)
int CIFChatViewer::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)pId;
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( nId == CONTROL_TAB_BUTTON_BASE + i )
            return CONTROL_TAB_BUTTON_BASE;
    }
    return -1;
}

// slot 5 (0x7A9F70)
void CIFChatViewer::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_COOLDOWN )
        return;
    wchar_t szText[256];
    swprintf_s(szText, 255, Text(L"UIIT_STT_CANT_CHATTING"), m_nCooldownSeconds);
    m_pCooldownLabel->FontTexture().SetMaskSlot(5, 1);
    m_pCooldownLabel->SetText(szText);
    m_pCooldownLabel->SetVisible(1);
    if ( m_nCooldownSeconds > -1 )
    {
        --m_nCooldownSeconds;
        return;
    }
    m_resource.FindValueByKey(CONTROL_COOLDOWN, true)->SetVisible(0);
    KillTimer(TIMER_COOLDOWN);
    m_bCanChat = 1;
    m_pInputEdit->SetText(L"");
    RestoreGameFocus();
}

// slot 10 (0x7AB920)
char CIFChatViewer::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pWhisperList = m_resource.FindValueByKey(51, true);

    // The five tab buttons (71 x 20, 70 pixels apart): "all" selected.
    static const wchar_t* const s_aszTabNames[TAB_COUNT] =
    {
        L"UIIT_CTL_CHAT_ALL", L"UIIT_CTL_CHATMENU_PARTY", L"UIIT_CTL_CHATMENU_GUILD",
        L"UIIT_CTL_CHATMENU_ALLY", L"UIIT_CTL_CHATMENU_TRAININGCAMP",
    };
    m_ppTabButtons = static_cast<CIFSelectableArea**>(operator new(TAB_COUNT * sizeof(CIFSelectableArea*)));
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        m_abyLineSeq[i] = 1;
        RECT rcMargins = { 5, 6, 0, 4 };
        RECT rcTab = { 70 * i + 45, 0, 71, 20 };
        CIFSelectableArea* pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_BUTTON_BASE + i, 0));
        m_ppTabButtons[i] = pTab;
        pTab->SetClientMargins(&rcMargins);
        pTab->SetFontHandle((int)m_fontContextHandle);
        pTab->SetStateTextures(LString(s_szTabPicture), LString(s_szTabPicture), LString(""));
        pTab->SetText(Text(s_aszTabNames[i]));
        pTab->SetSelected(i == 0 ? 1 : 0);
    }

    m_pAutoOffButton     = m_resource.FindValueByKey(12, true);
    m_pWhisperListButton = m_resource.FindValueByKey(14, true);
    m_pSettingButton     = m_resource.FindValueByKey(15, true);
    m_pInputEdit         = static_cast<CIFEdit*>(m_resource.FindValueByKey(11, true));
    m_pModeButton        = m_resource.FindValueByKey(41, true);
    m_pModeViewer        = m_resource.FindValueByKey(42, true);
    m_pModeViewer->RequestTailReorder();

    // The chat mode menu.
    static const wchar_t* const s_aszModeLines[] =
    {
        L"UIIT_STT_CHAT_FRIEND_INVITE", L"UIIT_STT_CHAT_GUILD_INVITE", L"UIIT_STT_CHAT_BLOCK",
        L"UIIT_STT_CHAT_ADMISSION", L"UIIT_STT_CHAT_WHISPER_BLOCK", L"UIIT_STT_CHAT_WHISPER_ADMISSION",
        L"UIIT_STT_CHAT_COMMAND_WHISPER1",
    };
    for ( int i = 0; i < (int)(sizeof(s_aszModeLines) / sizeof(s_aszModeLines[0])); ++i )
        CIFChatModeViewer_AppendModeLine(m_pModeViewer, *g_TextStringManager.GetText(s_aszModeLines[i]));

    // The boards: only "all" visible; 100 lines kept, 4 rows a height step.
    static const int s_anBoardIds[TAB_COUNT] = { 16, 17, 18, 19, 30 };
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_apBoards[i] = static_cast<CIFTextBox*>(m_resource.FindValueByKey(s_anBoardIds[i], true));
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        CIFTextBox* pBoard = m_apBoards[i];
        pBoard->m_dw1EC = (DWORD)this;     // the owner the boards report to
        pBoard->SetVisible(i == 0 ? 1 : 0);
        pBoard->SetRowHeight(BOARD_ROW_HEIGHT);
        pBoard->m_nMaxItems = BOARD_MAX_ITEMS;
        pBoard->m_nMaxVisibleRows = ROWS_PER_HEIGHT_STEP * m_nHeightMode;
        pBoard->m_bBottomAlign = 1;
        pBoard->SetIndentWrappedLines(1);
        pBoard->SetTrackHover(1);
        pBoard->SetShowHoverRect(1);
        pBoard->SetOption388(1);
        pBoard->SetHoverRectColor(BOARD_HOVER_COLOR);
        pBoard->SetTextWidthRect(1);
    }
    m_pScrollBar = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(24, true));
    m_pScrollBar->Initialize(308, 0, 0, 1);

    // The tab pages (the decoration under each tab button).
    m_apTabPages[0] = m_resource.FindValueByKey(20, true);
    m_apTabPages[1] = m_resource.FindValueByKey(22, true);
    m_apTabPages[2] = m_resource.FindValueByKey(21, true);
    m_apTabPages[3] = m_resource.FindValueByKey(23, true);
    m_apTabPages[0]->SetVisible(1);
    m_apTabPages[1]->SetVisible(0);
    m_apTabPages[2]->SetVisible(0);
    m_apTabPages[3]->SetVisible(0);
    for ( int i = 0; i < 4; ++i )
        m_apTabPages[i]->RequestTailReorder();
    m_apTabPages[4] = m_resource.FindValueByKey(31, true);
    m_apTabPages[4]->SetVisible(0);
    m_apTabPages[4]->RequestTailReorder();
    LinkOf(m_apBoards[4])->OnScrollPos(0);
    POINT ptWindow;
    GetPosition(&ptWindow);
    const int x = ptWindow.x + 48;
    const int y = ptWindow.y + 6;
    m_apTabPages[0]->MoveTo(x, y);
    m_apTabPages[2]->MoveTo(x + 70, y);
    m_apTabPages[1]->MoveTo(x + 140, y);
    m_apTabPages[3]->MoveTo(x + 210, y);
    m_apTabPages[4]->MoveTo(x + 280, y);
    for ( int i = 0; i < 4; ++i )
        LinkOf(m_apBoards[i])->OnScrollPos(0);

    // The button tooltips.
    LWString strTooltip;
    strTooltip.assign(*g_TextStringManager.GetText(L"UIIT_STT_CHATING_VIEW_AUTO_OFF"));
    m_pAutoOffButton->SetTooltipText(&strTooltip);
    m_pAutoOffButton->AddStyle(STYLE_TOOLTIP);
    strTooltip.assign(*g_TextStringManager.GetText(L"UIIT_CTL_WHISPER_LIST"));
    m_pWhisperListButton->SetTooltipText(&strTooltip);
    m_pWhisperListButton->AddStyle(STYLE_TOOLTIP);
    strTooltip.assign(*g_TextStringManager.GetText(L"UIIT_STT_TOGGLE_CHATING_WINDOW_SETING"));
    m_pSettingButton->SetTooltipText(&strTooltip);
    m_pSettingButton->AddStyle(STYLE_TOOLTIP);
    strTooltip.clear();

    SelectChatTab(0);
    SetCollapsed(0);
    m_pCooldownLabel = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_COOLDOWN, true));
    UpdateLayout();
    return 1;
}

// slot 13 (0x7A99A0)
int CIFChatViewer::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// slot 23 (0x7A9B60)
int CIFChatViewer::SetVisible(unsigned char bVisible)
{
    m_pAutoOffButton->SetVisible(bVisible);
    return CIFWnd::SetVisible(bVisible);
}

// slot 36 (0x7A9A00)
int CIFChatViewer::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollBy(0);
    return 1;
}

// slot 49 (0x7AAA50)
void CIFChatViewer::AppendWideText(const wchar_t* pszText, DWORD dwColor, DWORD dwMaskValue)
{
    LWString strText(pszText);
    NextLineSeq(m_abyLineSeq[0]);
    m_apBoards[0]->AddTextW(strText, 0, dwColor, dwColor, dwColor, 0, dwMaskValue);
}

// slot 50 (0x7AC940)
void CIFChatViewer::AppendAnsiText(const char* pszText, DWORD dwColor, DWORD dwMaskValue)
{
    LString strText(pszText);
    NextLineSeq(m_abyLineSeq[0]);
    m_apBoards[0]->AddTextA(strText, 0, dwColor, dwColor, dwColor, 0, dwMaskValue);
}

// 0x7A99B0
void CIFChatViewer::TogglePinned()
{
    m_bPinned = m_bPinned == 0;
}

// 0x7A99D0
void CIFChatViewer::ToggleWhisperList()
{
    m_pWhisperList->SetVisible(m_pWhisperList->IsVisible() == 0);
}

// 0x7A9F10
void CIFChatViewer::ToggleModeViewer()
{
    m_pModeViewer->SetVisible(m_pModeViewer->IsVisible() == 0);
    PositionModeViewer();
}

// 0x7AC2A0
void CIFChatViewer::CycleChatHeight()
{
    if ( ++m_nHeightMode >= HEIGHT_MODE_COUNT )
        m_nHeightMode = 0;
    UpdateLayout();
    PositionModeViewer();
}

// 0x7AC2D0
void CIFChatViewer::OnChatTabClicked()
{
    const DWORD dwSenderId = (DWORD)CGWnd::GetMessageSenderId();
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( m_ppTabButtons[i]->GetWindowId() == dwSenderId )
        {
            SelectChatTab(i);
            return;
        }
    }
    FocusInput();
}

// 0x7AC310
void CIFChatViewer::OnChatLineClicked()
{
    // BUG(CL-2150): without a matching board the viewer itself is read as a list control.
    const DWORD dwSenderId = (DWORD)CGWnd::GetMessageSenderId();
    CIFListCtrl* pBoard = reinterpret_cast<CIFListCtrl*>(this);
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( m_apBoards[i]->GetWindowId() == dwSenderId )
        {
            pBoard = m_apBoards[i];
            break;
        }
    }

    LWString strLine;
    pBoard->GetSelectedItem()->pFont->GetText(&strLine);
    if ( strLine.empty() )
        return;
    const LWString::size_type nColon = strLine.find(L':');
    if ( nColon == LWString::npos )
        return;
    strLine = strLine.substr(0, nColon);   // the sender part

    if ( strLine.find(L'(') != LWString::npos )
    {
        // A "(...)" tag after the name: only the known channel tags are cut off.
        LWString strTag = strLine.substr(strLine.find(L'('), strLine.size());
        if ( strTag.find(L'-') < strTag.find(L')') )
        {
            strTag = strTag.substr(0, strTag.find(L'-'));
            strTag.append(L")");
        }
        const LWString strTrainingCamp = LWString(L"(") + Text(L"UIIT_CTL_TC_TRAININGCAMP") + L")";
        const LWString strWhisperFrom  = LWString(L"(") + Text(L"UIIT_CHATERR_WHISPER_FROM_MESSAGE") + L")";
        const LWString strWhisperTo    = LWString(L"(") + Text(L"UIIT_CHATERR_WHISPER_TO_MESSAGE") + L")";
        const LWString strGuild        = LWString(L"(") + Text(L"UIIT_CTL_GUILD") + L")";
        const LWString strParty        = LWString(L"(") + Text(L"UIIT_CTL_PARTY") + L")";
        const LWString strAlly         = LWString(L"(") + Text(L"UIIT_STT_GUILD_RESPECT_ALLY") + L")";
        if ( !(strTag == strWhisperFrom || strTag == strWhisperTo || strTag == strGuild || strTag == strParty
            || strTag == strTrainingCamp || strTag == strAlly) )
            return;
        strLine = strLine.substr(0, strLine.find(L'('));
    }
    if ( strLine.size() - 2 <= 10 )   // 2 .. 12 characters
    {
        SetWhisperPrefix(&strLine);
        FocusInput();
    }
}

// 0x7AD400
int CIFChatViewer::OnKeyDownSubmitChat(int nKey, int nParam2, int nParam3)
{
    return CIFChatViewer_OnKeyDownSubmitChat(this, nKey, nParam2, nParam3);
}

// 0x7A9A40
void CIFChatViewer::RestoreGameFocus()
{
    SetFocus(g_pMainFrame->GetHWnd());
    GetParent()->SetFocusWindow();
}

// 0x7A9A80
void CIFChatViewer::SetCollapsed(BYTE bCollapsed)
{
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_ppTabButtons[i]->SetVisible(bCollapsed == 0);
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_apTabPages[i]->SetVisible(0);
    // BUG(CL-2149): the page of the current tab by its index (SelectChatTab swaps tabs 1 and 2).
    if ( !bCollapsed && m_nCurrentTab >= 0 && m_nCurrentTab < TAB_COUNT )
        m_apTabPages[m_nCurrentTab]->SetVisible(1);
    m_bCollapsed = bCollapsed;
}

// 0x7A9A70 (inline)
void CIFChatViewer::FocusInput()
{
    m_pInputEdit->SetFocusWindow();
}

// 0x7A9BB0
void CIFChatViewer::StartChatCooldown(int nSeconds)
{
    m_bCanChat = 0;
    m_nCooldownSeconds = nSeconds;
    AddTimer(TIMER_COOLDOWN, COOLDOWN_INTERVAL_MS);
}

// 0x7A9BD0
void CIFChatViewer::ShowChatViewerControls(BYTE bShow)
{
    m_resource.FindValueByKey(12, true)->SetVisible(bShow);
    m_resource.FindValueByKey(14, true)->SetVisible(bShow);
    m_pSettingButton->SetVisible(bShow);
    m_pInputEdit->SetVisible(bShow);
    m_pModeButton->SetVisible(bShow);
    if ( !bShow )
    {
        m_pWhisperList->SetVisible(0);
        m_pModeViewer->SetVisible(0);
    }
    if ( m_nHeightMode )
    {
        m_resource.FindValueByKey(CONTROL_FRAME_TOP, true)->SetVisible(bShow);
        m_resource.FindValueByKey(CONTROL_FRAME_MIDDLE, true)->SetVisible(bShow);
        m_resource.FindValueByKey(CONTROL_FRAME_BOTTOM, true)->SetVisible(bShow);
        m_pScrollBar->SetVisible(bShow);
        SetCollapsed(bShow == 0);
    }
    else
    {
        m_pAutoOffButton->SetVisible(0);
        m_pWhisperListButton->SetVisible(0);
        m_pModeViewer->SetVisible(0);
    }
}

// 0x7A9D10
bool CIFChatViewer::ContainsScreenPoint(int x, int y)
{
    return HitTestPoint(x, y) || m_pInputEdit->IsFocused() || m_pWhisperList->HitTestPoint(x, y);
}

// 0x7A9D60
void CIFChatViewer::PositionModeViewer()
{
    POINT ptFrame;
    m_resource.FindValueByKey(CONTROL_FRAME_BOTTOM, true)->GetPosition(&ptFrame);
    SIZE sizeMenu;
    m_pModeViewer->GetSize(&sizeMenu);
    m_pModeViewer->MoveToAlias(ptFrame.x + 4, ptFrame.y - 4 - sizeMenu.cy);
}

// 0x7AA690
void CIFChatViewer::SelectChatTab(int nTab)
{
    m_apTabPages[0]->SetVisible(0);
    m_apTabPages[2]->SetVisible(0);
    m_apTabPages[1]->SetVisible(0);
    m_apTabPages[3]->SetVisible(0);
    m_apTabPages[4]->SetVisible(0);
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        m_apBoards[i]->SetVisible(0);
        LinkOf(m_apBoards[i])->SetScrollBar(NULL);
    }
    m_nCurrentTab = nTab;
    m_pCurrentBoard = m_apBoards[nTab];
    LinkOf(m_pCurrentBoard)->SetScrollBar(m_pScrollBar);
    m_pScrollBar->ScrollBy(SCROLL_TO_END);
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( i == nTab )
            continue;
        m_ppTabButtons[i]->SetSelected(0);
        m_ppTabButtons[i]->FontTexture().SelectState(FONT_STATE_UNSELECTED);
    }

    // The tab's prefix replaces an empty input or a lone prefix character.
    const LWString strInput(m_pInputEdit->GetText());
    bool bReplacePrefix = false;
    if ( strInput.empty() )
        bReplacePrefix = true;
    else if ( strInput.size() == 1 )
    {
        switch ( strInput[0] )
        {
        case L'#': case L'$': case L'%': case L'&': case L'/': case L'@': case L'^': case L'~':
            bReplacePrefix = true;
            break;
        default:
            break;
        }
    }
    m_ppTabButtons[nTab]->SetSelected(1);
    if ( nTab < 0 || nTab >= TAB_COUNT )
        return;

    // The page under the tab button (tab 1 shows page 2 and tab 2 page 1: the pages are stored in
    // control order 20, 22, 21, 23, 31).
    static const int s_anPageOfTab[TAB_COUNT] = { 0, 2, 1, 3, 4 };
    if ( !m_bCollapsed )
        m_apTabPages[s_anPageOfTab[nTab]]->SetVisible(1);
    if ( m_nHeightMode )
        m_apBoards[nTab]->SetVisible(1);
    if ( bReplacePrefix )
        m_pInputEdit->SetText(s_aszTabPrefix[nTab]);
}

// 0x7AAC20
void CIFChatViewer::UpdateLayout()
{
    const int nTopLimit = GetCurrentDisplayConfig()->nScreenHeight - 467;
    const int nBottom   = GetCurrentDisplayConfig()->nScreenHeight - 68;
    m_nVisibleRows = ROWS_PER_HEIGHT_STEP * m_nHeightMode;
    POINT ptWindow, ptControl;
    SIZE  size;
    RECT  rc;

    if ( !m_nHeightMode )
    {
        // Collapsed: the input line only.
        MoveTo(2, nBottom - 21);
        GetSize(&size);
        SetExtentAlias(size.cx, 21);
        GetPosition(&ptWindow);
        m_pSettingButton->MoveToAlias(ptWindow.x, ptWindow.y);
        m_pInputEdit->GetPosition(&ptControl);
        GetPosition(&ptWindow);
        m_pInputEdit->MoveTo(ptControl.x, ptWindow.y);
        m_pCooldownLabel->GetPosition(&ptControl);
        GetPosition(&ptWindow);
        m_pCooldownLabel->MoveTo(ptControl.x, ptWindow.y + 3);
        m_pModeButton->GetPosition(&ptControl);
        GetPosition(&ptWindow);
        m_pModeButton->MoveTo(ptControl.x, ptWindow.y);
        SetCollapsed(1);
        for ( int i = 0; i < 4; ++i )
            m_apTabPages[i]->SetVisible(0);
        for ( int i = 0; i < 4; ++i )
            m_apBoards[i]->SetVisible(0);
        m_pScrollBar->SetVisible(0);
        m_pWhisperListButton->SetVisible(0);
        m_pAutoOffButton->SetVisible(0);
        m_pWhisperList->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_FRAME_TOP, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_FRAME_MIDDLE, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_FRAME_BOTTOM, true)->SetVisible(0);
    }
    else
    {
        m_pWhisperListButton->SetVisible(1);
        m_pAutoOffButton->SetVisible(1);
        const int y = nTopLimit + PIXELS_PER_HEIGHT_STEP * (HEIGHT_MODE_COUNT - 1 - m_nHeightMode);
        MoveTo(2, y);
        GetSize(&size);
        SetExtentAlias(size.cx, nBottom - y);

        const int nBoardHeight = PIXELS_PER_HEIGHT_STEP * m_nHeightMode;
        const float fTrackLength = (float)(nBoardHeight - 28);
        m_pScrollBar->SetVisible(1);
        m_pScrollBar->GetRect(&rc);
        m_pScrollBar->SetTrackLength((short)(int)fTrackLength);
        m_pScrollBar->SetExtentAlias(rc.right, nBoardHeight - 28);

        // The boards share the width of the first one.
        m_apBoards[0]->GetRect(&rc);
        for ( int i = 0; i < 4; ++i )
            m_apBoards[i]->SetExtentAlias(rc.right, nBoardHeight + 7);
        for ( int i = 0; i < 4; ++i )
            m_apBoards[i]->m_nMaxVisibleRows = m_nVisibleRows;
        m_apBoards[4]->SetExtentAlias(rc.right, nBoardHeight + 7);
        m_apBoards[4]->m_nMaxVisibleRows = m_nVisibleRows;

        // The frame: top, the middle stretched, the bottom under it, then the input row.
        m_resource.FindValueByKey(CONTROL_FRAME_TOP, true)->SetVisible(1);
        CIFWnd* pMiddle = m_resource.FindValueByKey(CONTROL_FRAME_MIDDLE, true);
        pMiddle->SetVisible(1);
        pMiddle->GetRect(&rc);
        pMiddle->SetExtentAlias(rc.right, nBoardHeight + 12);
        pMiddle->GetRect(&rc);
        CIFWnd* pBottom = m_resource.FindValueByKey(CONTROL_FRAME_BOTTOM, true);
        pBottom->SetVisible(1);
        pBottom->GetPosition(&ptControl);
        pBottom->MoveTo(ptControl.x, rc.top + rc.bottom);
        pBottom->GetRect(&rc);
        m_pSettingButton->GetPosition(&ptControl);
        m_pSettingButton->MoveTo(ptControl.x, rc.top + rc.bottom + 1);
        POINT ptSetting;
        m_pInputEdit->GetPosition(&ptControl);
        m_pSettingButton->GetPosition(&ptSetting);
        m_pInputEdit->MoveTo(ptControl.x, ptSetting.y);
        m_pCooldownLabel->GetPosition(&ptControl);
        m_pSettingButton->GetPosition(&ptSetting);
        m_pCooldownLabel->MoveTo(ptControl.x, ptSetting.y + 3);
        m_pModeButton->GetPosition(&ptControl);
        m_pSettingButton->GetPosition(&ptSetting);
        m_pModeButton->MoveTo(ptControl.x, ptSetting.y);
        SetCollapsed(0);
    }
    SelectChatTab(m_nCurrentTab);
}

// 0x7AA2B0
LWString CIFChatViewer::GetLastWhisperTarget()
{
    return LWString(m_strLastWhisperTarget, 0, LWString::npos);
}

// 0x7AB230
SWhisperLine CIFChatViewer::SeparateWhisperName(LWString strLine)
{
    SWhisperLine line;
    if ( strLine[0] != L'$'
      && !BSAssertDialog(ASSERT_LINE_NOT_WHISPER, s_szSourceFile, "It isn't Whisper, but tried to separate name") )
        __debugbreak();
    if ( strLine[1] == L' ' || strLine[1] == L'\0' )
        return line;

    wchar_t szRest[1024];
    wcscpy_s(szRest, 1024, strLine.c_str() + 1);
    const wchar_t* p = szRest;
    while ( *p != L' ' && *p != L'\0' )
        line.strName.append(1, *p++);
    if ( *p != L'\0' )
        ++p;
    line.strMessage.assign(p);
    return line;
}

// 0x7AB470
void CIFChatViewer::SetWhisperPrefix(const LWString* pName)
{
    if ( !g_pLocalPlayer )
        return;
    if ( *pName == g_pLocalPlayer->GetCharName() )
        return;
    LWString strPrefix = L"$" + *pName;
    strPrefix.append(L" ", 1);
    m_pInputEdit->SetText(strPrefix.c_str());
}

// 0x7AB5C0
void CIFChatViewer::UpdateWhisperTarget(const LWString* pName)
{
    if ( !g_pLocalPlayer )
        return;
    if ( *pName == g_pLocalPlayer->GetCharName() )
        return;
    m_strLastWhisperTarget.assign(pName->c_str());
}

// 0x7ACA30
void CIFChatViewer::AppendChatMessage(int nType, DWORD dwColor, const wchar_t* pszText, int /*nUnused*/,
                                      DWORD dwMaskValue)
{
    // The channel board of the type (beside "all"); the line-id slot it counts in.
    CIFTextBox* pChannelBoard = NULL;
    int nSeqSlot = -1;
    switch ( nType )
    {
    case 1: case 2: case 3: case 6: case 10: case 13: case CHAT_TYPE_NO_LINE_ID:
        break;
    case 4:     pChannelBoard = m_apBoards[1]; nSeqSlot = 1; break;
    case 5:     pChannelBoard = m_apBoards[2]; nSeqSlot = 2; break;
    case 8:     nSeqSlot = 3; break;     // no channel board
    case 11:    pChannelBoard = m_apBoards[3]; nSeqSlot = 3; break;
    case 16:    pChannelBoard = m_apBoards[4]; nSeqSlot = 4; break;
    default:
        return;
    }

    if ( m_apBoards[0] )
    {
        const BYTE bySeq = NextLineSeq(m_abyLineSeq[0]);
        m_apBoards[0]->AddTextW(LWString(pszText), nType == CHAT_TYPE_NO_LINE_ID ? 0 : bySeq, dwColor, dwColor,
                                0xFFFFFFFF, 0, dwMaskValue);
    }
    if ( pChannelBoard )
    {
        const BYTE bySeq = NextLineSeq(m_abyLineSeq[nSeqSlot]);
        pChannelBoard->AddTextW(LWString(pszText), nType == CHAT_TYPE_NO_LINE_ID ? 0 : bySeq, dwColor, dwColor,
                                0xFFFFFFFF, 0, dwMaskValue);
    }

    // Notices and the general types also go to the four channel boards.
    if ( nType == 2 || nType == CHAT_TYPE_NO_LINE_ID || nType == 10 || nType == 3 )
    {
        for ( int i = 1; i < TAB_COUNT; ++i )
            NextLineSeq(m_abyLineSeq[i]);
        for ( int i = 1; i < TAB_COUNT; ++i )
            AppendTextToBoard(m_apBoards[i], pszText, nType == CHAT_TYPE_NO_LINE_ID ? 0 : m_abyLineSeq[i],
                              dwColor, dwColor, 1);
    }
}

// 0x7ACFD0
void CIFChatViewer::RememberWhisperTarget(const LWString* pName)
{
    if ( !g_pLocalPlayer )
        return;
    if ( *pName == g_pLocalPlayer->GetCharName() )
        return;
    CIFWhisperList_AddWhisperContact(m_pWhisperList, pName);
    UpdateWhisperTarget(pName);
}
