#pragma once

#include "ServerFramework/Win32Dialog.h"

class CChestGoldDlg : public ServerFramework::CWin32Dialog
{
public:
    explicit CChestGoldDlg(__int64 gold);
    virtual ~CChestGoldDlg();
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);

    __int64 GetGold() const;

private:
    __int64 m_gold;
};
