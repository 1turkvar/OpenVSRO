#include "UserControlWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "UserControl.h"
#include "resource.h"

using namespace ServerFramework;

// 0x1000FAF0 (CWin32Control_EditBox::Create of the plugin's 2008 framework; the port's is the
// game server's, with another place and style): the "EDIT" child, ID 256, at 10, 10 with
// 250 x 20 pixels, with a static edge.
static bool EditBox_Create(CWin32Control_EditBox* pEdit, HINSTANCE hInstance, HWND hParent)
{
    RECT rc = { 10, 10, 260, 30 };
    return pEdit->CreateWin32Window(WS_EX_STATICEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE, hParent,
                                    hInstance, rc, (HMENU)IDC_UC_USER_ID);
}

// 0x1000FB50 (CWin32Control_Button::Create of the plugin's framework): the "BUTTON" child with
// the ID at x, 10 with 100 x 20 pixels, with a static edge.
static bool Button_Create(CWin32Control_Button* pButton, HINSTANCE hInstance, HWND hParent, int x,
                          UINT nID)
{
    RECT rc = { x, 10, x + 100, 30 };
    return pButton->CreateWin32Window(WS_EX_STATICEDGE, "BUTTON", "", WS_CHILD | WS_VISIBLE,
                                      hParent, hInstance, rc, (HMENU)(UINT_PTR)nID);
}

// 0x10003CB0: WORD length and the characters of a massive message.
static void ReadMassiveString(CMassiveMsg* pMassive, std::string& str)
{
    WORD wLen = 0;
    pMassive->Read(&wLen, 2);
    if (wLen)
    {
        str.resize(wLen);
        pMassive->Read(&str[0], wLen);
    }
    else
    {
        str.erase(str.begin(), str.end());
    }
}

// 0x10001740
CUserControlWindow::CUserControlWindow()
{
}

// 0x10001B50: the users are not freed.
CUserControlWindow::~CUserControlWindow()
{
}

// 0x10001C20
bool CUserControlWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_USERCONTROL, pParent))
        return false;
    HFONT hFont = CreateFontA(14, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, "arial");
    EditBox_Create(&m_editUserID, hInstance, m_hWnd);
    m_editUserID.SetFont(hFont);
    m_editUserID.SetText("*");
    Button_Create(&m_btnQuery, hInstance, m_hWnd, 265, IDC_UC_QUERY);
    m_btnQuery.SetFont(hFont);
    m_btnQuery.SetText("Query");
    Button_Create(&m_btnBan, hInstance, m_hWnd, 370, IDC_UC_BAN);
    m_btnBan.SetFont(hFont);
    m_btnBan.SetText("Ban!!");
    if (!m_UserList.Create(hInstance, m_hWnd))
        return false;
    InsertMsgHandler(WM_SIZE, &CUserControlWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CUserControlWindow::OnNotify);
    InsertCommandHandler(IDC_UC_QUERY, &CUserControlWindow::OnQuery);
    InsertCommandHandler(IDC_UC_BAN, &CUserControlWindow::OnBan);
    return true;
}

// 0x10001D50
void CUserControlWindow::ClearUsers()
{
    for (UCContentUserList::iterator it = m_listUser.begin(); it != m_listUser.end(); ++it)
        delete *it;
    m_listUser.clear();
}

// 0x10001F30: the users whose ID matches the text (0x7200).
LRESULT CUserControlWindow::OnQuery(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    char szText[MAX_PATH];
    memset(szText, 0, sizeof(szText));
    GetWindowTextA(m_editUserID.m_hWnd, szText, MAX_PATH);
    if (strlen(szText) == 0)
    {
        SMLog(SM_LOG_WARNING, "pleaze type query string : ex) *");
        return 0;
    }
    if (strlen(szText) > UC_USER_ID_MAX)
    {
        SMLog(SM_LOG_WARNING, "user id is under 128");
        return 0;
    }
    m_UserList.DeleteAllItems();
    CMsg* pMsg = g_pSMNet->AllocMsg(UC_OP_QUERY_USER_REQ);
    *pMsg << (const char*)szText;
    g_pSMNet->SendMsg(pMsg);
    return 0;
}

// 0x10002020: the list follows the page, 10 pixels from the sides and the bottom.
LRESULT CUserControlWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    RECT rc;
    GetClientRect(&rc);
    MoveWindow(m_UserList.m_hWnd, 10, 40, rc.right - rc.left - 20, rc.bottom - rc.top - 50, TRUE);
    return 0;
}

// 0x10002070: throws the user of the text out of the game (0x7201), after a confirmation.
LRESULT CUserControlWindow::OnBan(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (!g_pSMArch->HasPermission("ConcurrentUser_BAN"))
    {
        SMLog(SM_LOG_WARNING, "permission denied");
        return 0;
    }
    char szText[MAX_PATH];
    GetWindowTextA(m_editUserID.m_hWnd, szText, MAX_PATH);
    if (strlen(szText) == 0)
    {
        SMLog(SM_LOG_WARNING, "please type user id");
        return 0;
    }
    if (strlen(szText) > UC_USER_ID_MAX)
    {
        SMLog(SM_LOG_WARNING, "user id is under 128");
        return 0;
    }
    char szConfirm[MAX_PATH];
    sprintf_s(szConfirm, sizeof(szConfirm),
              "ban user : %s\nthis operation cannot undo\nare you sure?", szText);
    if (MessageBoxA(NULL, szConfirm, "confirm ban user", MB_YESNO | MB_ICONQUESTION) == IDYES)
    {
        CMsg* pMsg = g_pSMNet->AllocMsg(UC_OP_BAN_USER_REQ);
        *pMsg << (const char*)szText;
        g_pSMNet->SendMsg(pMsg);
    }
    return 0;
}

// 0x100021B0: the user ID of the selected row goes to the edit box.
LRESULT CUserControlWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_UC_USER_LIST || ((NMHDR*)lParam)->code != LVN_ITEMCHANGED)
        return 0;
    int nItem = (int)ListView_GetFirstSelectedItem(m_UserList.m_hWnd);
    if (nItem == -1)
        return 0;
    std::string strUserID = ListView_GetItemTextString(m_UserList.m_hWnd, nItem, 1);
    SetWindowTextA(GetDlgItem(m_hWnd, IDC_UC_USER_ID), strUserID.c_str());
    return 0;
}

// 0x100022B0: massive {BYTE result; 1: (BYTE 1, the user)..., BYTE 0; else BYTE error}.
void CUserControlWindow::OnQueryUserAck(CMassiveMsg* pMassive)
{
    BYTE byResult;
    pMassive->Read(&byResult, 1);
    if (byResult != UC_RESULT_OK)
    {
        pMassive->Read(&byResult, 1);
        return;
    }
    m_UserList.DeleteAllItems();
    ClearUsers();

    BYTE byMore;
    pMassive->Read(&byMore, 1);
    while (byMore)
    {
        UC_CONTENT_USER* pUser = new UC_CONTENT_USER;
        pMassive->Read(&pUser->dwIP, 4);
        pMassive->Read(&pUser->dwJID, 4);
        pMassive->Read(&pUser->byIPType, 1);
        ReadMassiveString(pMassive, pUser->strUserID);
        pMassive->Read(&pUser->byContentID, 1);
        pMassive->Read(&pUser->wShardID, 2);
        pMassive->Read(&pUser->stLogin, sizeof(pUser->stLogin));
        pMassive->Read(&byMore, 1);
        m_listUser.push_back(pUser);
        m_UserList.AddUser(pUser);
    }
    SMLog(SM_LOG_NOTIFY, "^4%d users found", (int)m_listUser.size());
}

// 0x10002550: {BYTE result; 2: BYTE error}.
void CUserControlWindow::OnBanUserAck(CMsg* pMsg)
{
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult != UC_RESULT_FAIL)
    {
        SMLog(SM_LOG_NOTIFY, "successfully user banned !!");
        return;
    }
    BYTE byError;
    *pMsg >> byError;
    if (byError == UC_BAN_ERROR_NO_USER)
        SMLog(SM_LOG_FATAL, "content user ban failed : ^2cannot find user");
    else if (byError == UC_BAN_ERROR_RELAY_FAILED)
        SMLog(SM_LOG_FATAL, "content user ban failed : ^2relay failed");
}
