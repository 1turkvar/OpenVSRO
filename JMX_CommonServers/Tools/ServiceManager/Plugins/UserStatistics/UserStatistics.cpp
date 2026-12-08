#include "UserStatistics.h"

#include <string.h>

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x1003D100
ISMNet*                 g_pSMNet = NULL;        // 0x1003D104
IBSNet*                 g_pSMNetEngine = NULL;  // 0x1003D10C
sSMCSetting*            g_pSMSetting = NULL;    // 0x1003D110

CUserStatistics g_UserStatistics;               // 0x1003D118

// 0x10005BD0: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    g_pSMNetEngine = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_UserStatistics.Create(pInfo);
}

// 0x10005C20
CUserStatistics::CUserStatistics()
{
}

// 0x10005CB0
CUserStatistics::~CUserStatistics()
{
}

// 0x10005CA0
CUserStatistics* CUserStatistics::GetInstance()
{
    return &g_UserStatistics;
}

// 0x10005D00: the result of the window's Create is not checked.
bool CUserStatistics::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "UserStatistics");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x10005D40
void CUserStatistics::Destroy()
{
    m_Window.Destroy();
}

// 0x10005BC0
HWND CUserStatistics::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10005D50
bool CUserStatistics::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
