#include "MainWindow.h"

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"
#include "SR_Scheduler.h"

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
    if (!SMC_RegisterWindowClass(hInstance, NULL, "SR_Scheduler", (HBRUSH)(COLOR_MENU + 1)))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(WS_EX_CLIENTEDGE, "SR_Scheduler", "SR_Scheduler",
                           WS_CHILD | WS_VISIBLE, hParent, hInstance, rc, NULL))
        return false;
    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_ERASEBKGND, &CMainWindow::OnEraseBkgnd);
    // The module the window was created with (m_hInstance), not the argument.
    if (!m_TabWindow.Create(m_hWnd, m_hInstance))
        return false;
    m_TabWindow.SetColors(RGB(0, 255, 255), GetSysColor(COLOR_BTNFACE));
    if (!m_Controler.Create(hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("Schedule Controler", m_Controler.m_hWnd);
    if (!m_Log.Create(hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("Schedule Log", m_Log.m_hWnd);
    Show(SW_SHOW);
    Update();
    return true;
}

// 0x10001250
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (m_Controler.OnMsg(pMsg, pMassive))
        return true;
    return m_Log.OnMsg(pMsg, pMassive);
}

// 0x10001280: the tab window fills the client area.
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RECT rc;
    GetClientRect(&rc);
    MoveWindow(m_TabWindow.m_hWnd, 0, 0, rc.right - rc.left, rc.bottom - rc.top, FALSE);
    return 0;
}

// 0x100012D0: the tab window covers the client area.
LRESULT CMainWindow::OnEraseBkgnd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 1;
}
