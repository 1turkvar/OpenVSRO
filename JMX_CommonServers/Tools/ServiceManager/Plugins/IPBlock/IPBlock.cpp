#include "IPBlock.h"

#include <string.h>

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x100421D8
ISMNet*                 g_pSMNet = NULL;        // 0x100421DC
IBSNet*                 g_pSMNetEngine = NULL;  // 0x100421E4
sSMCSetting*            g_pSMSetting = NULL;    // 0x100421E8

CLoginIP g_LoginIP;                             // 0x100421F0

// 0x10001DB0: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    g_pSMNetEngine = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_LoginIP.Create(pInfo);
}

// 0x10001E00
CLoginIP::CLoginIP()
{
}

// 0x10001E90
CLoginIP::~CLoginIP()
{
}

// 0x10001E80
CLoginIP* CLoginIP::GetInstance()
{
    return &g_LoginIP;
}

// 0x10001EE0
bool CLoginIP::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "Login IP");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    // Read from the structure, not from g_pSMSetting; nothing reads it afterwards.
    m_Window.m_strUserID.assign(pInfo->pSetting->szUserID);
    return true;
}

// 0x10001F40
void CLoginIP::Destroy()
{
    m_Window.Destroy();
}

// 0x10001DA0
HWND CLoginIP::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10001F50
bool CLoginIP::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
