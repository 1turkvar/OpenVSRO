#include "MainWindow.h"

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"

using namespace ServerFramework;

// 0x10001000
CMainWindow::CMainWindow()
{
}

// 0x100010B0
CMainWindow::~CMainWindow()
{
}

// 0x10001130
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    // Background brush 5 (system colour 4, COLOR_MENU).
    if (!SMC_RegisterWindowClass(hInstance, NULL, "CSR_UserPunishment", (HBRUSH)(COLOR_MENU + 1)))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(WS_EX_CLIENTEDGE, "CSR_UserPunishment", "CSR_UserPunishment",
                           WS_CHILD | WS_VISIBLE, hParent, hInstance, rc, NULL))
        return false;
    if (!m_TabWindow.Create(m_hWnd, hInstance))
        return false;
    m_Description.Create(hInstance, &m_TabWindow);
    m_UserSecurity.Create(hInstance, &m_TabWindow);
    m_TabWindow.AddTab("User Security", m_UserSecurity.m_hWnd);
    m_TabWindow.AddTab("Security Description", m_Description.m_hWnd);
    // The selected header cyan, the others in the button face colour.
    m_TabWindow.SetColors(RGB(0, 0xFF, 0xFF), GetSysColor(COLOR_BTNFACE));
    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_ERASEBKGND, &CMainWindow::OnEraseBkgnd);
    Show(SW_SHOW);
    Update();
    return true;
}

// 0x10001240
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (m_Description.OnMsg(pMsg, pMassive))
        return true;
    return m_UserSecurity.OnMsg(pMsg, pMassive);
}

// 0x10001270: the tab window fills the client area (not repainted).
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RECT rc;
    GetClientRect(&rc);
    MoveWindow(m_TabWindow.m_hWnd, 0, 0, rc.right - rc.left, rc.bottom - rc.top, FALSE);
    return 0;
}

// 0x100012C0
LRESULT CMainWindow::OnEraseBkgnd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 1;
}
