#include "CAS.h"

#include <string.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x10092DB4
ISMNet*                 g_pSMNet = NULL;        // 0x10092DB8
sSMCSetting*            g_pSMSetting = NULL;    // 0x10092DC4

HWND g_hCASWnd = NULL;                          // 0x10092DB0

CCAS g_CAS;                                     // 0x100D3E40

// 0x10001010: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    // The engine of the plugin's CMassiveMsg (0x10092DC0).
    g_pBSNet = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_CAS.Create(pInfo);
}

// 0x10001060
CCAS::CCAS()
{
}

// 0x100010F0
CCAS::~CCAS()
{
}

// 0x100010E0
CCAS* CCAS::GetInstance()
{
    return &g_CAS;
}

// 0x10001140: the result of the window's creation is not checked.
bool CCAS::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "CAS");
    std::string strUserID(pInfo->pSetting->szUserID);
    m_Window.Create(pInfo->hPlugin, pInfo->hParent, strUserID);
    return true;
}

// 0x10001220
void CCAS::Destroy()
{
    m_Window.Destroy();
}

// 0x10001000
HWND CCAS::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10001230
bool CCAS::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
