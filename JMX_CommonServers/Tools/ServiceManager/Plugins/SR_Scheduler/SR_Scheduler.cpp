#include "SR_Scheduler.h"

#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x1009101C
ISMNet*                 g_pSMNet = NULL;        // 0x10091020
sSMCSetting*            g_pSMSetting = NULL;    // 0x1009102C

CSR_Scheduler g_SRScheduler;                    // 0x100D20A8

// 0x10001300: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    // The engine of the plugin's CMassiveMsg (0x10091028).
    g_pBSNet = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_SRScheduler.Create(pInfo);
}

// 0x10001350
CSR_Scheduler::CSR_Scheduler()
{
}

// 0x100013E0
CSR_Scheduler::~CSR_Scheduler()
{
}

// 0x100013D0
CSR_Scheduler* CSR_Scheduler::GetInstance()
{
    return &g_SRScheduler;
}

// 0x10001430
bool CSR_Scheduler::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "SR_Scheduler");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x10001470
void CSR_Scheduler::Destroy()
{
}

// 0x100012F0
HWND CSR_Scheduler::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10001480
bool CSR_Scheduler::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
