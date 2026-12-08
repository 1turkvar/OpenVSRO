#include "ChestGoldDlg.h"

#include "DialogControls.h"
#include "resource.h"

// 0x100113B0 y 0x10011430
CChestGoldDlg::CChestGoldDlg(__int64 gold) : m_gold(gold)
{
    m_dwParam = 112;
}

// 0x100114C0 (0x10011460, destructor con borrado)
CChestGoldDlg::~CChestGoldDlg()
{
}

// 0x10011450
__int64 CChestGoldDlg::GetGold() const
{
    return m_gold;
}

// 0x1001C5A0
LRESULT CChestGoldDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    char buffer[256];
    _i64toa_s(m_gold, buffer, sizeof(buffer), 10);
    SetItemText(IDC_1078, buffer);
    SetItemText(IDC_1079, buffer);
    return 0;
}

// 0x1001C650
LRESULT CChestGoldDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    __int64 gold = 0;
    if (!ReadUserEditNumber(GetItemText(IDC_1079), gold))
        return 0;
    m_gold = gold;
    return CWin32Dialog::OnOK(wParam, lParam);
}
