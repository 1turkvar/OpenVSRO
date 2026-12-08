#pragma once

#include "ServerFramework/Win32Dialog.h"
#include "ItemSerialHistoryDlg.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class CGameLogWindow : public ServerFramework::CWin32Dialog
{
public:
    CGameLogWindow();
    virtual ~CGameLogWindow();
    bool Create(HINSTANCE hInstance, HWND hParent);
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

private:
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnCategoryChanged(WPARAM, LPARAM);
    LRESULT OnItemFilterChanged(WPARAM, LPARAM);
    LRESULT OnSetDuration(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnMore(WPARAM, LPARAM);
    LRESULT OnCopy(WPARAM, LPARAM);
    LRESULT OnNotify(WPARAM, LPARAM);
    void ResetColumns(BYTE byCategory);
    void SendQuery(const std::string& strBegin, const std::string& strFilter);
    void ReadReply(ServerFramework::CMassiveMsg& reply);

    HINSTANCE m_hPlugin;
    WORD m_wManagerID;
    BYTE m_byCategory;
    BYTE m_byOption;
    int m_nColumns;
    BYTE m_byColumnsCategory;
    bool m_bSerialFromMenu;
    std::string m_strCharacter;
    std::string m_strFrom;
    std::string m_strEnd;
    std::string m_strLastTime;
};
