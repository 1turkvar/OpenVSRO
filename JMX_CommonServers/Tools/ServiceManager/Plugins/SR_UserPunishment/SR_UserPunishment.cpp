#include "SR_UserPunishment.h"

#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x1008AD9C
ISMNet*                 g_pSMNet = NULL;        // 0x1008ADA0
sSMCSetting*            g_pSMSetting = NULL;    // 0x1008ADAC

CSR_UserPunishment g_SRUserPunishment;          // 0x100CBE28

// 0x10009B80: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    // The engine of the plugin's CMassiveMsg (0x1008ADA8).
    g_pBSNet = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_SRUserPunishment.Create(pInfo);
}

// 0x10009BD0
CSR_UserPunishment::CSR_UserPunishment()
{
}

// 0x10009C60
CSR_UserPunishment::~CSR_UserPunishment()
{
}

// 0x10009C50
CSR_UserPunishment* CSR_UserPunishment::GetInstance()
{
    return &g_SRUserPunishment;
}

// 0x10009CB0
bool CSR_UserPunishment::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "SR_UserPunishment");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x10009CF0
void CSR_UserPunishment::Destroy()
{
    m_Window.Destroy();
}

// 0x10009B70
HWND CSR_UserPunishment::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10009D00
bool CSR_UserPunishment::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
