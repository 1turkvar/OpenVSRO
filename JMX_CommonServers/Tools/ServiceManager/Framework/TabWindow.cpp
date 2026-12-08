#include "TabWindow.h"

#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"

using namespace ServerFramework;

// 0x44F540
CTabWindow::CTabWindow()
{
    m_pSelected = NULL;
    m_clrSelected = RGB(255, 255, 0);
    m_clrNormal = GetSysColor(COLOR_BTNFACE);
}

// 0x44F5F0
CTabWindow::~CTabWindow()
{
}

// 0x44F650
bool CTabWindow::Create(HWND hParent, HINSTANCE hInstance)
{
    HCURSOR hCursor = LoadCursorA(NULL, IDC_ARROW);
    // Background brush 5 (system colour 4, COLOR_MENU).
    if (!SMC_RegisterWindowClass(hInstance, hCursor, "SMCTabWindow", (HBRUSH)(COLOR_MENU + 1)))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(0, "SMCTabWindow", "SMCTabWindow", WS_CHILD | WS_VISIBLE, hParent,
                           hInstance, rc, NULL))
        return false;
    InsertMsgHandler(WM_PAINT, &CTabWindow::OnPaint);
    InsertMsgHandler(WM_SIZE, &CTabWindow::OnSize);
    InsertMsgHandler(WM_LBUTTONDOWN, &CTabWindow::OnLButtonDown);
    InsertMsgHandler(WM_ERASEBKGND, &CTabWindow::OnEraseBkgnd);
    HDC hDC = GetDC(m_hWnd);
    m_hMemDC = CreateCompatibleDC(hDC);
    m_hMemBitmap = CreateCompatibleBitmap(hDC, GetSystemMetrics(SM_CXFULLSCREEN),
                                          SMC_TAB_STRIP_HEIGHT);
    SelectObject(m_hMemDC, m_hMemBitmap);
    ReleaseDC(m_hWnd, hDC);
    return true;
}

// 0x44FD30
bool CTabWindow::AddTab(const char* pszName, HWND hWnd)
{
    SM_TAB_ITEM* pTab = new SM_TAB_ITEM;
    pTab->strName.assign(pszName, strlen(pszName));
    pTab->clrText = RGB(0, 0, 0);
    pTab->hWnd = hWnd;
    m_listTab.push_back(pTab);
    SetParent(hWnd, m_hWnd);
    m_pSelected = NULL;
    LayoutTabs();
    Redraw(RDW_INVALIDATE);
    return true;
}

// 0x44FF50
void CTabWindow::LayoutTabs()
{
    RECT rc;
    GetClientRect(&rc);
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
    {
        SM_TAB_ITEM* pTab = *it;
        MoveWindow(pTab->hWnd, 0, SMC_TAB_STRIP_HEIGHT - 1, rc.right - rc.left,
                   rc.bottom - rc.top - (SMC_TAB_STRIP_HEIGHT - 1), FALSE);
        ShowWindow(pTab->hWnd, pTab != m_pSelected ? SW_HIDE : SW_SHOW);
    }
    if (m_pSelected)
        SetFocus(m_pSelected->hWnd);
}

// 0x44FE70
SM_TAB_ITEM* CTabWindow::HitTest(POINT pt)
{
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
    {
        if (PtInRect(&(*it)->rc, pt))
            return *it;
    }
    return NULL;
}

// 0x44F750
void CTabWindow::MeasureTab(int* pnX, SM_TAB_ITEM* pTab, const RECT* pClient, int nBottom)
{
    SIZE size;
    GetTextExtentPoint32A(m_hMemDC, pTab->strName.c_str(), (int)pTab->strName.size(), &size);
    int nWidth = size.cx + 12;
    pTab->rc.left = *pnX;
    pTab->rc.top = 4;
    pTab->rc.right = *pnX + nWidth;
    pTab->rc.bottom = nBottom - pClient->top;
    *pnX += nWidth;
}

// 0x44F7B0
void CTabWindow::DrawTab(SM_TAB_ITEM* pTab, const RECT* pClient, int nBottom)
{
    int x = pTab->rc.left;
    SIZE size;
    GetTextExtentPoint32A(m_hMemDC, pTab->strName.c_str(), (int)pTab->strName.size(), &size);
    int nTop = 4;
    if (m_pSelected == pTab)
        nTop = 0;
    int nLow = nBottom - pClient->top - 1;
    POINT apt[4];
    apt[0].x = x;
    apt[0].y = nTop;
    apt[1].x = x;
    apt[1].y = nLow;
    apt[2].x = size.cx + x + 18;
    apt[2].y = nLow;
    apt[3].x = size.cx + x + 6;
    apt[3].y = nTop;
    {
        CGdiScopedPen pen(m_hMemDC, PS_SOLID, 1, RGB(0, 0, 0));
        CGdiScopedBrush brush(m_hMemDC, pTab == m_pSelected ? m_clrSelected : m_clrNormal);
        Polygon(m_hMemDC, apt, 4);
    }
    RECT rcText;
    rcText.left = x + 2;
    rcText.top = nTop;
    rcText.right = size.cx + x + 2;
    rcText.bottom = nBottom - pClient->top;
    SetTextColor(m_hMemDC, pTab->clrText);
    SetBkMode(m_hMemDC, TRANSPARENT);
    Gdi_DrawText(m_hMemDC, pTab->strName.c_str(), &rcText, DT_SINGLELINE | DT_VCENTER);
}

// 0x44F950
LRESULT CTabWindow::OnPaint(WPARAM, LPARAM)
{
    PAINTSTRUCT ps;
    BeginPaint(m_hWnd, &ps);
    HDC hDC = ps.hdc;
    RECT rc;
    GetClientRect(&rc);
    CGdiScopedArialFont font(m_hMemDC, 8);
    Gdi_DrawRectFillOutline(m_hMemDC, &ps.rcPaint, GetSysColor(COLOR_BTNFACE),
                            GetSysColor(COLOR_BTNFACE));
    int x = 1;
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
        MeasureTab(&x, *it, &rc, SMC_TAB_STRIP_HEIGHT);
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
    {
        if (*it != m_pSelected)
            DrawTab(*it, &rc, SMC_TAB_STRIP_HEIGHT);
    }
    if (m_pSelected)
        DrawTab(m_pSelected, &rc, SMC_TAB_STRIP_HEIGHT);
    BitBlt(hDC, 0, 0, rc.right - rc.left, SMC_TAB_STRIP_HEIGHT - rc.top, m_hMemDC, 0, 0, SRCCOPY);
    EndPaint(m_hWnd, &ps);
    return 0;
}

// 0x44FF00
LRESULT CTabWindow::OnSize(WPARAM, LPARAM)
{
    LayoutTabs();
    return 0;
}

// 0x44FF10
LRESULT CTabWindow::OnLButtonDown(WPARAM, LPARAM lParam)
{
    POINT pt;
    pt.x = (short)LOWORD(lParam);
    pt.y = (short)HIWORD(lParam);
    SM_TAB_ITEM* pTab = HitTest(pt);
    if (pTab)
    {
        m_pSelected = pTab;
        LayoutTabs();
        Redraw(RDW_INVALIDATE);
    }
    return 0;
}

// 0x44FED0: no background erase once a page is selected (it covers the client area).
LRESULT CTabWindow::OnEraseBkgnd(WPARAM wParam, LPARAM lParam)
{
    if (m_pSelected)
        return 1;
    return DefWindowProcA(m_hWnd, WM_ERASEBKGND, wParam, lParam);
}

// 0x44FBB0
void CTabWindow::DeleteTabs()
{
    for (SMTabItemList::iterator it = m_listTab.begin(); it != m_listTab.end(); ++it)
        delete *it;
    m_listTab.clear();
}
