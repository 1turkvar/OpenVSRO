#include "Security.h"

#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x10084DCC
ISMNet*                 g_pSMNet = NULL;        // 0x10084DD0
sSMCSetting*            g_pSMSetting = NULL;    // 0x10084DDC

CSecurity g_Security;                           // 0x100C5E58

// 0x100012F0: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    // The engine of the plugin's CMassiveMsg (0x10084DD8).
    g_pBSNet = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_Security.Create(pInfo);
}

// 0x10001340
CSecurity::CSecurity()
{
}

// 0x100013D0
CSecurity::~CSecurity()
{
}

// 0x100013C0
CSecurity* CSecurity::GetInstance()
{
    return &g_Security;
}

// 0x10001420: the result of the window's creation is not checked.
bool CSecurity::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "Security");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x10001460
void CSecurity::Destroy()
{
}

// 0x100012E0
HWND CSecurity::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10001470
bool CSecurity::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
