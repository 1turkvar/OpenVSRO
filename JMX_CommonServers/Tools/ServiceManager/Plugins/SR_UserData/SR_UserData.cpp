#include "SR_UserData.h"

#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x100BF3A0
ISMNet*                 g_pSMNet = NULL;        // 0x100BF3A4
sSMCSetting*            g_pSMSetting = NULL;    // 0x100BF3B0  never used

CSR_UserData g_SRUserData;                      // 0x10100430

// 0x1000E250: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;         // 0x100BF3A8
    g_pSMNet = pInfo->pNet;
    // The engine of the plugin's CMassiveMsg (0x100BF3AC).
    g_pBSNet = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_SRUserData.Create(pInfo);
}

// 0x1000E2A0
CSR_UserData::CSR_UserData()
{
}

// 0x1000E330
CSR_UserData::~CSR_UserData()
{
}

// 0x1000E320
CSR_UserData* CSR_UserData::GetInstance()
{
    return &g_SRUserData;
}

// 0x1000E380
bool CSR_UserData::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "SR_UserData");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x1000E3C0
void CSR_UserData::Destroy()
{
    m_Window.Destroy();
}

// 0x1000E240
HWND CSR_UserData::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x1000E3D0
bool CSR_UserData::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
