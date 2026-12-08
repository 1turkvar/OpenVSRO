#pragma once

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "MainWindow.h"

extern ISMServerArchitecture* g_pSMArch;
extern ISMNet* g_pSMNet;
extern sSMCSetting* g_pSMSetting;

class CSR_UserEdit : public ISMPlugin
{
public:
    CSR_UserEdit();
    virtual bool Create(sPluginCreateInfo* pInfo);
    virtual void Destroy();
    virtual HWND GetHWnd();
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    virtual ~CSR_UserEdit();

    static CSR_UserEdit* GetInstance();

private:
    CMainWindow m_window;
};
