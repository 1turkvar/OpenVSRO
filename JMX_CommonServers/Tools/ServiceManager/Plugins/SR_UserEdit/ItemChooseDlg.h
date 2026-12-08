#pragma once

#include "ServerFramework/Win32Dialog.h"

class CItemChooseDlg : public ServerFramework::CWin32Dialog
{
public:
    CItemChooseDlg();
    virtual ~CItemChooseDlg();
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);

    DWORD GetItemID() const;

private:
    LRESULT OnCash(WPARAM, LPARAM);
    LRESULT OnType(WPARAM, LPARAM);
    LRESULT OnSubtype(WPARAM, LPARAM);
    LRESULT OnItem(WPARAM, LPARAM);
    void FillSubtypes();
    void FillItems();

    HWND m_payment;
    HWND m_types;
    HWND m_subtypes;
    HWND m_items;
    DWORD m_cash;
    WORD m_type;
    WORD m_subtype;
    DWORD m_itemID;
};
