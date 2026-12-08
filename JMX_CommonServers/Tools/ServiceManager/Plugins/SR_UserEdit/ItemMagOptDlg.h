#pragma once

#include "ServerFramework/Win32Dialog.h"
#include <vector>
#include "ItemRecord.h"

struct RefMagicOption;
struct RefObjItem;

bool IsUserEditMagicOption(const RefMagicOption& option, const char* name);

class CItemMagOptDlg : public ServerFramework::CWin32Dialog
{
public:
    CItemMagOptDlg(const RefObjItem& item, const UserEditMagicOption& option,
                   const std::vector<UserEditMagicOption>& existing);
    virtual ~CItemMagOptDlg();
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);

    UserEditMagicOption GetOption() const { return m_option; }

private:
    LRESULT OnSelection(WPARAM, LPARAM);
    void FillOptions();
    void ShowRange(WORD id, LONG initial);

    const RefObjItem& m_item;
    const std::vector<UserEditMagicOption>& m_existing;
    UserEditMagicOption m_option;
    HWND m_options;
};
