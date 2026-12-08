#pragma once

#include <map>
#include <string>
#include "ServerFramework/Win32Dialog.h"
#include <sqltypes.h>

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class CCashLogWindow : public ServerFramework::CWin32Dialog
{
public:
    CCashLogWindow();
    virtual ~CCashLogWindow();
    bool Create(HINSTANCE hInstance, HWND hParent);
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

private:
    struct Purchase
    {
        TIMESTAMP_STRUCT time;
        int nCount, nPrice;
        DWORD dwIP;
    };
    typedef std::map<std::pair<std::string, std::string>, Purchase> Purchases;
    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnMore(WPARAM, LPARAM);
    LRESULT OnCopy(WPARAM, LPARAM);
    void SendQuery();
    void ReadReply(ServerFramework::CMassiveMsg& reply);

    bool m_bWaiting;
    WORD m_wManagerID;
    std::string m_strFrom, m_strEnd, m_strUser, m_strShard;
    Purchases m_Purchases;
};
