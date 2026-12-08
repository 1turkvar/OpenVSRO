#include "SR_Notice.h"

#include <string.h>

#include "BSNet/Msg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x100410C0
ISMNet*                 g_pSMNet = NULL;        // 0x100410C4
IBSNet*                 g_pSMNetEngine = NULL;  // 0x100410CC
sSMCSetting*            g_pSMSetting = NULL;    // 0x100410D0

CSR_Notice g_SRNotice;                          // 0x100410D8

// 0x10003180: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    g_pSMNetEngine = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_SRNotice.Create(pInfo);
}

// 0x100031D0
CSR_Notice::CSR_Notice()
{
}

// 0x10003260
CSR_Notice::~CSR_Notice()
{
}

// 0x10003250
CSR_Notice* CSR_Notice::GetInstance()
{
    return &g_SRNotice;
}

// 0x100032B0
bool CSR_Notice::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "SR_Notice");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x100032F0
void CSR_Notice::Destroy()
{
}

// 0x10003170
HWND CSR_Notice::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10003300
bool CSR_Notice::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
