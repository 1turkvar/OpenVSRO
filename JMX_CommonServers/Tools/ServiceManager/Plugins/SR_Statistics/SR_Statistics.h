#pragma once

#include "Tools/ServiceManager/Framework/ISMPlugin.h"
#include "StatisticsWindow.h"

extern ISMNet* g_pSMNet;
extern ISMServerArchitecture* g_pSMArch;

class CSR_Statistics : public ISMPlugin
{
public:
    virtual bool Create(sPluginCreateInfo* pInfo);
    virtual void Destroy();
    virtual HWND GetHWnd();
    virtual bool OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive);
    virtual ~CSR_Statistics();

private:
    CStatisticsWindow m_Window;
};
