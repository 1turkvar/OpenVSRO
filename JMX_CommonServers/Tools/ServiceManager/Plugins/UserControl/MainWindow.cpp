#include "MainWindow.h"

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"

using namespace ServerFramework;

// 0x10001000
CMainWindow::CMainWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[UC_OP_QUERY_USER_ACK] = &CMainWindow::OnQueryUserAck;
    m_aHandler[UC_OP_BAN_USER_ACK] = &CMainWindow::OnBanUserAck;
    m_aHandler[UC_OP_IGNORED] = &CMainWindow::OnIgnore;
}

// 0x100010D0
CMainWindow::~CMainWindow()
{
}

// 0x10001150
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    // Background brush 5 (system colour 4, COLOR_MENU).
    if (!SMC_RegisterWindowClass(hInstance, NULL, "UserControl", (HBRUSH)(COLOR_MENU + 1)))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(WS_EX_CLIENTEDGE, "UserControl", "UserControl", WS_CHILD | WS_VISIBLE,
                           hParent, hInstance, rc, NULL))
        return false;
    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_ERASEBKGND, &CMainWindow::OnEraseBkgnd);
    if (!m_TabWindow.Create(m_hWnd, hInstance))
        return false;
    m_TabWindow.SetColors(RGB(0, 255, 255), GetSysColor(COLOR_BTNFACE));
    if (!m_Page.Create(hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("UserControl", m_Page.m_hWnd);
    Show(SW_SHOW);
    Update();
    return true;
}

// 0x10001240
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_UC_MSG_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        PFN_UC_MSG_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10001230
void CMainWindow::ClearUsers()
{
    m_Page.ClearUsers();
}

// 0x10001280: the tab window fills the client area.
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RECT rc;
    GetClientRect(&rc);
    MoveWindow(m_TabWindow.m_hWnd, 0, 0, rc.right - rc.left, rc.bottom - rc.top, FALSE);
    return 0;
}

// 0x100012D0: no background erase (the tab window covers the client area).
LRESULT CMainWindow::OnEraseBkgnd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 1;
}

// 0x100013D0
void CMainWindow::OnQueryUserAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    m_Page.OnQueryUserAck(pMassive);
}

// 0x100013E0
void CMainWindow::OnBanUserAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    m_Page.OnBanUserAck(pMsg);
}

// 0x100013F0: taken and dropped.
void CMainWindow::OnIgnore(CMsg* /*pMsg*/, CMassiveMsg* /*pMassive*/)
{
}
