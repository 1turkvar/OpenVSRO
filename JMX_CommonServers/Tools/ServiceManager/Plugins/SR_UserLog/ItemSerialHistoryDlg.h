#pragma once

#include <string>
#include <vector>
#include "ServerFramework/Win32Dialog.h"
#include <sqltypes.h>

namespace ServerFramework
{
class CMassiveMsg;
}

struct ItemHistoryRow
{
    __int64 nSerial;
    TIMESTAMP_STRUCT time;
    DWORD dwItem, dwData;
    BYTE byStorage, byOperation, byFrom, byTo;
    std::string strPosition, strDescription;
    __int64 nGold;

    void Read(ServerFramework::CMassiveMsg& reply);
    void Append(HWND hList) const;
};

int ItemHistory_InsertColumns(HWND hList, bool bSerialDialog);

class CItemSerialHistoryDlg : public ServerFramework::CWin32Dialog
{
public:
    CItemSerialHistoryDlg(HINSTANCE hInstance, CWindowBase* pParent,
                          const std::vector<ItemHistoryRow>& rows);
    virtual ~CItemSerialHistoryDlg();
    virtual LRESULT OnInitDialog(WPARAM wParam, LPARAM lParam);

    enum { RequestAll = 2 };

private:
    LRESULT OnCopy(WPARAM, LPARAM);
    LRESULT OnRequestAll(WPARAM, LPARAM);
    const std::vector<ItemHistoryRow>& m_Rows;
    int m_nColumns;
};
