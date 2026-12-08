#pragma once

#include "Tools/ServiceManager/Plugins/Common/TabWindow2010.h"
#include "GameLogWindow.h"
#include "ServerEventLogWindow.h"
#include "SiegeLogWindow.h"
#include "SMLogWindow.h"

class CMsg;

namespace ServerFramework
{
class CMassiveMsg;
}

class CMainWindow : public ServerFramework::CWindowBase
{
public:
    virtual ~CMainWindow();
    bool Create(HINSTANCE hInstance, HWND hParent);
    bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);

private:
    LRESULT OnSize(WPARAM wParam, LPARAM lParam);
    LRESULT OnErase(WPARAM wParam, LPARAM lParam);

    CTabWindow m_Tabs;
    CSMLogWindow m_SMLog;
    CGameLogWindow m_GameLog;
    CSiegeLogWindow m_SiegeLog;
    CServerEventLogWindow m_ServerEventLog;
};
