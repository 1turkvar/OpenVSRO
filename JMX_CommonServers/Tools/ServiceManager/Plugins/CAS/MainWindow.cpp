#include "MainWindow.h"

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Framework/WindowClass.h"
#include "CAS.h"
#include "CASUtil.h"
#include "GMCallManager.h"

using namespace ServerFramework;

// 0x10009960
CMainWindow::CMainWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[CAS_OP_RELAYED] = &CMainWindow::OnRelayed;
    m_aHandler[CAS_OP_QUERY_WAIT_LIST_ACK] = &CMainWindow::OnQueryWaitListAck;
    m_aHandler[CAS_OP_UPDATE_ITEM_NOTIFY] = &CMainWindow::OnUpdateItemNotify;
    m_aHandler[CAS_OP_GMCALL_ACK] = &CMainWindow::OnGMCallAck;
    m_aHandler[CAS_OP_GMCALL_NOTIFY] = &CMainWindow::OnGMCallNotify;
    m_aHandler[CAS_OP_SEARCH_ACK] = &CMainWindow::OnSearchAck;
    m_aHandler[CAS_OP_STATISTICS_ACK] = &CMainWindow::OnStatisticsAck;
    m_aHandler[CAS_OP_SAVE_CHAT_LOG_ACK] = &CMainWindow::OnSaveChatLogAck;
    m_aHandler[CAS_OP_GMCALL_SEARCH_ACK] = &CMainWindow::OnGMCallSearchAck;
    m_aHandler[CAS_OP_CHAR_ONLINE_STATUS_ACK] = &CMainWindow::OnCharOnlineStatusAck;
    m_aHandler[CAS_OP_ONLINE_CHAR_JID_ACK] = &CMainWindow::OnOnlineCharJIDAck;
}

// 0x10009AE0
CMainWindow::~CMainWindow()
{
}

// 0x10009BD0
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent, const std::string& strUserID)
{
    // Background brush 5 (system colour 4, COLOR_MENU).
    if (!SMC_RegisterWindowClass(hInstance, NULL, "CAS", (HBRUSH)(COLOR_MENU + 1)))
        return false;
    RECT rc = { 0, 0, 10, 10 };
    if (!CreateWin32Window(WS_EX_CLIENTEDGE, "CAS", "CAS", WS_CHILD | WS_VISIBLE, hParent,
                           hInstance, rc, NULL))
        return false;
    m_strUserID.assign(strUserID, 0, std::string::npos);
    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_ERASEBKGND, &CMainWindow::OnEraseBkgnd);
    InsertMsgHandler(CAS_WM_REMOVE_GMCALL, &CMainWindow::OnRemoveGMCall);
    if (!m_TabWindow.Create(m_hWnd, m_hInstance))
        return false;
    m_TabWindow.SetColors(RGB(0, 0xFF, 0xFF), GetSysColor(COLOR_BTNFACE));
    if (!m_Process.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("CAS Process", m_Process.m_hWnd);
    if (!m_DirectGMCall.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("Direct GM Call", m_DirectGMCall.m_hWnd);
    if (!m_Search.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("Search Previous", m_Search.m_hWnd);
    if (!m_GMCallSearch.Create(m_hInstance, &m_TabWindow))
        return false;
    m_TabWindow.AddTab("GMCall Search", m_GMCallSearch.m_hWnd);
    if (g_pSMArch->HasPermission("CAS_Statistics"))
    {
        if (!m_Statistics.Create(m_hInstance, &m_TabWindow))
            return false;
        m_TabWindow.AddTab("Statistics", m_Statistics.m_hWnd);
    }
    g_hCASWnd = m_hWnd;
    Show(SW_SHOW);
    Update();
    return true;
}

// 0x10009DE0
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_CAS_MSG_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        PFN_CAS_MSG_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x10009DB0
void CMainWindow::Destroy()
{
    m_Process.ClearItems();
    m_Search.ClearItems();
    m_GMCallSearch.ClearRows();
    CGMCallManager::GetInstance()->Clear();
}

// 0x10009E20: the tab window fills the client area (no repaint).
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RECT rc;
    GetClientRect(&rc);
    MoveWindow(m_TabWindow.m_hWnd, 0, 0, rc.right - rc.left, rc.bottom - rc.top, FALSE);
    return 0;
}

// 0x10009E70
LRESULT CMainWindow::OnEraseBkgnd(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    return 1;
}

// 0x10009E80
LRESULT CMainWindow::OnRemoveGMCall(WPARAM wParam, LPARAM /*lParam*/)
{
    CGMCallManager::GetInstance()->Remove((DWORD)wParam);
    return 0;
}

// 0x10009EE0: the relayed message is skipped (read to its end).
void CMainWindow::OnRelayed(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    if (pMsg)
        pMsg->SkipRemaining();
}

// 0x10009EA0
void CMainWindow::OnQueryWaitListAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    m_Process.OnQueryWaitListAck(pMassive);
}

// 0x10009EC0
void CMainWindow::OnUpdateItemNotify(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    m_Process.OnUpdateItemNotify(pMassive);
}

// 0x10009F70
void CMainWindow::OnGMCallAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CGMCallManager::GetInstance()->OnGMCallAck(pMsg);
}

// 0x10009F90
void CMainWindow::OnGMCallNotify(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    CGMCallManager::GetInstance()->OnGMCallNotify(pMsg);
}

// 0x10009FB0
void CMainWindow::OnSaveChatLogAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    CGMCallManager::OnSaveChatLogAck(pMassive);
}

// 0x10009FC0
void CMainWindow::OnSearchAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    m_Search.OnSearchAck(pMassive);
}

// 0x10009FE0
void CMainWindow::OnStatisticsAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    m_Statistics.OnStatisticsAck(pMassive);
}

// 0x1000A000
void CMainWindow::OnGMCallSearchAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    m_GMCallSearch.OnSearchAck(pMassive);
}

// 0x10009F00
void CMainWindow::OnCharOnlineStatusAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    m_Process.OnCharOnlineStatusAck(pMassive);
}

// 0x10009F20: {BYTE who asks, ...}: the process page or the direct GM call page.
void CMainWindow::OnOnlineCharJIDAck(CMsg* /*pMsg*/, CMassiveMsg* pMassive)
{
    BYTE byFor;
    pMassive->Read(&byFor, 1);
    if (byFor == CAS_JID_FOR_PROCESS)
        m_Process.OnOnlineCharJIDAck(pMassive);
    else if (byFor == CAS_JID_FOR_DIRECT_CALL)
        m_DirectGMCall.OnOnlineCharJIDAck(pMassive);
}
