#include "MainWindow.h"

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"
#include "SR_UserPunishment.h"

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
    if (!m_UserList.Create(hInstance, m_TabWindow.m_hWnd))
        return false;
    m_TabWindow.AddTab("UserList", m_UserList.m_hWnd);
    if (g_pSMArch->HasPermission("Punishment"))
    {
        if (!m_Punishment.Create(hInstance, m_TabWindow.m_hWnd))
            return false;
        m_TabWindow.AddTab("Punishment", m_Punishment.m_hWnd);
    }
    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    Show(SW_SHOW);
    Update();
    return true;
}

// 0x10001260
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (m_UserList.OnMsg(pMsg, pMassive))
        return true;
    return g_pSMArch->HasPermission("Punishment") && m_Punishment.OnMsg(pMsg, pMassive);
}

// 0x10001240: the permission is asked for and its answer dropped.
void CMainWindow::Destroy()
{
    m_UserList.ClearAccounts();
    g_pSMArch->HasPermission("Punishment");
}

// 0x100012B0: the tab window fills the client area.
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RECT rc;
    GetClientRect(&rc);
    MoveWindow(m_TabWindow.m_hWnd, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, TRUE);
    return 0;
}
