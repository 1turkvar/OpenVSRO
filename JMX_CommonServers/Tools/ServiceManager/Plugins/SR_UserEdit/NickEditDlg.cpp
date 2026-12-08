#include "NickEditDlg.h"

#include "resource.h"

using namespace ServerFramework;

enum
{
    IDD_NICK_EDIT = 117,
    IDC_CHAR_NAME = IDC_1089,
    IDC_OLD_NICK = IDC_1090,
    IDC_NEW_NICK = IDC_1091
};

// 0x1001E8C0
CNickEditDlg::CNickEditDlg()
{
    m_dwParam = IDD_NICK_EDIT;
}

// 0x1001EA40
CNickEditDlg::~CNickEditDlg()
{
}

// 0x1002CA50: el campo del apodo nuevo empieza con el apodo actual.
LRESULT CNickEditDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    SetItemText(IDC_CHAR_NAME, m_character.c_str());
    SetItemText(IDC_OLD_NICK, m_oldNickname.c_str());
    SetItemText(IDC_NEW_NICK, m_oldNickname.c_str());
    return 0;
}

// 0x1002CAE0
LRESULT CNickEditDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    m_newNickname = GetItemText(IDC_NEW_NICK);
    return CWin32Dialog::OnOK(wParam, lParam);
}

// 0x1001E9B0
std::string CNickEditDlg::GetNewNickname() const
{
    return m_newNickname;
}
