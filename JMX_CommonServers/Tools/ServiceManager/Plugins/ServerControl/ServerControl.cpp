#include "ServerControl.h"

#include <string.h>

#include "BSNet/Msg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x1005B470
ISMNet*                 g_pSMNet = NULL;        // 0x1005B474
IBSNet*                 g_pSMNetEngine = NULL;  // 0x1005B47C
sSMCSetting*            g_pSMSetting = NULL;    // 0x1005B480

CServerControl g_ServerControl;                 // 0x1005B488

// 0x10010EB0: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    g_pSMNetEngine = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_ServerControl.Create(pInfo);
}

// 0x10010F00
CServerControl::CServerControl()
{
}

// 0x10010F90
CServerControl::~CServerControl()
{
}

// 0x10010F80
CServerControl* CServerControl::GetInstance()
{
    return &g_ServerControl;
}

// 0x10010FE0
bool CServerControl::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "ServerControl");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x10011020
void CServerControl::Destroy()
{
    m_Window.m_ArchView.Release();
}

// 0x10011030
HWND CServerControl::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10011040
bool CServerControl::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
