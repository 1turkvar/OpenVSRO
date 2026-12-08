#pragma once

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

extern ISMNet* g_pSMNet;
extern ISMServerArchitecture* g_pSMArch;

class CSR_UserLog : public ISMPlugin
{
public:
    virtual bool Create(sPluginCreateInfo* pInfo);
    virtual void Destroy();
    virtual HWND GetHWnd();
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    virtual ~CSR_UserLog();

private:
    CMainWindow m_Window;
};
