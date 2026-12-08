#include "ChangeShardDataWindow.h"

#include "ServerControl.h"
#include "resource.h"

using namespace ServerFramework;

// 0x10010AF0
CChangeShardDataWindow::CChangeShardDataWindow(BYTE byChange, CERT_SHARD* pShard,
                                               HINSTANCE hInstance, HWND hParent)
{
    m_byChange = byChange;
    m_pShard = pShard;
    m_hInstance = hInstance;
    m_dwParam = IDD_CHANGE_SHARD_DATA;
    m_hParent = hParent;
}

// 0x10010BB0
CChangeShardDataWindow::~CChangeShardDataWindow()
{
}

// 0x10010D70
LRESULT CChangeShardDataWindow::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    SetItemText(IDC_CURRENT_NAME, SM_ShardName(m_pShard));
    SetItemInt(IDC_CURRENT_MAX_USER, m_pShard->w548, true);
    SetItemText(IDC_NEW_NAME, SM_ShardName(m_pShard));
    SetItemInt(IDC_NEW_MAX_USER, m_pShard->w548, true);
    int nFocus;
    if (m_byChange == SC_CHANGE_SHARD_NAME)
    {
        EnableItem(IDC_NEW_NAME, true);
        EnableItem(IDC_NEW_MAX_USER, false);
        nFocus = IDC_NEW_NAME;
    }
    else
    {
        EnableItem(IDC_NEW_NAME, false);
        EnableItem(IDC_NEW_MAX_USER, true);
        nFocus = IDC_NEW_MAX_USER;
    }
    SendMessageA(GetItem(nFocus), EM_SETSEL, 0, -1);
    SetFocus(GetItem(nFocus));
    return 0;
}

// 0x10010C40
LRESULT CChangeShardDataWindow::OnOK(WPARAM wParam, LPARAM lParam)
{
    m_strName = GetItemText(IDC_NEW_NAME);
    m_wMaxUser = (WORD)GetItemInt(IDC_NEW_MAX_USER, true);
    if (m_strName.size() > SC_SHARD_NAME_MAX)
    {
        MessageBoxA(m_hWnd, "max shard name is 16 byte", "error", MB_ICONHAND);
        return 0;
    }
    if (!m_wMaxUser)
    {
        MessageBoxA(m_hWnd, "max user number must greater than 0", "errpr", MB_ICONHAND);
        return 0;
    }
    return CWin32Dialog::OnOK(wParam, lParam);
}
