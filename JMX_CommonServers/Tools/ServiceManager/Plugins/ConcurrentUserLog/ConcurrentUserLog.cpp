#include "ConcurrentUserLog.h"

#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x10081C8C
ISMNet*                 g_pSMNet = NULL;        // 0x10081C90
sSMCSetting*            g_pSMSetting = NULL;    // 0x10081C9C

CConcurrentUserLog g_ConcurrentUserLog;         // 0x100C2D18

// 0x10001010: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    // The engine of the plugin's CMassiveMsg (0x10081C98).
    g_pBSNet = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_ConcurrentUserLog.Create(pInfo);
}

// 0x10001060
CConcurrentUserLog::CConcurrentUserLog()
{
}

// 0x100010F0
CConcurrentUserLog::~CConcurrentUserLog()
{
}

// 0x100010E0
CConcurrentUserLog* CConcurrentUserLog::GetInstance()
{
    return &g_ConcurrentUserLog;
}

// 0x10001140
bool CConcurrentUserLog::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "ConcurrentUserLog");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x10001180
void CConcurrentUserLog::Destroy()
{
}

// 0x10001000
HWND CConcurrentUserLog::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10001190
bool CConcurrentUserLog::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
