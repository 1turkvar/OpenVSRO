#pragma once

#include "ServerFramework/Win32Dialog.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class CSMLogWindow : public ServerFramework::CWin32Dialog
{
public:
    CSMLogWindow();
    virtual ~CSMLogWindow();
    bool Create(HINSTANCE hInstance, HWND hParent);
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

private:
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);
    LRESULT OnQuery(WPARAM wParam, LPARAM lParam);
    LRESULT OnCopy(WPARAM wParam, LPARAM lParam);
    LRESULT OnQueryByChanged(WPARAM wParam, LPARAM lParam);
    void ReadReply(ServerFramework::CMassiveMsg& reply);
    bool m_bWaiting;
};
