#pragma once

#include "ServerFramework/Win32Dialog.h"
#include <string>

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class CServerEventLogWindow : public ServerFramework::CWin32Dialog
{
public:
    CServerEventLogWindow();
    virtual ~CServerEventLogWindow();
    bool Create(HINSTANCE hInstance, HWND hParent);
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

private:
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnMore(WPARAM, LPARAM);
    LRESULT OnCopy(WPARAM, LPARAM);
    void SendQuery(DWORD dwAfterID, const std::string& strBegin);
    void ReadReply(ServerFramework::CMassiveMsg& reply);

    bool m_bWaiting;
    DWORD m_dwSentAt;
    DWORD m_dwLastID;
    DWORD m_dwEventID;
    WORD m_wShardID;
    BYTE m_byCategory;
    std::string m_strEnd;
    std::string m_strLastTime;
};
