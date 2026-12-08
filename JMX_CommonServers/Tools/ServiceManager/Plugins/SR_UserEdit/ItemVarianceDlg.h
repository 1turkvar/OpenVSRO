#pragma once

#include "ServerFramework/Win32Dialog.h"

struct RefObjItem;

const char* GetUserEditVarianceName(const RefObjItem& item, BYTE slot);

class CItemVarianceDlg : public ServerFramework::CWin32Dialog
{
public:
    CItemVarianceDlg(const RefObjItem& item, BYTE slot, BYTE value);
    virtual ~CItemVarianceDlg();
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);
    virtual LRESULT OnOK(WPARAM wParam, LPARAM lParam);

    BYTE GetSlot() const { return m_slot; }
    BYTE GetValue() const { return m_value; }

private:
    const RefObjItem& m_item;
    BYTE m_slot;
    BYTE m_value;
};
