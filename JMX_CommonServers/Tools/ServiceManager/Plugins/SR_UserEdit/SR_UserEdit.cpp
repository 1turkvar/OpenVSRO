#include "SR_UserEdit.h"

#include <string.h>

#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture* g_pSMArch = NULL;  // 0x100D6BC0
ISMNet* g_pSMNet = NULL;                 // 0x100D6BC4
sSMCSetting* g_pSMSetting = NULL;        // 0x100D6BD0

static CSR_UserEdit g_plugin;            // 0x10117C50

// 0x1000DFC0
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    g_pBSNet = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return CSR_UserEdit::GetInstance()->Create(pInfo);
}

// 0x1000E010
CSR_UserEdit::CSR_UserEdit()
{
}

// 0x1000E0A0
CSR_UserEdit::~CSR_UserEdit()
{
}

// 0x1000E090
CSR_UserEdit* CSR_UserEdit::GetInstance()
{
    return &g_plugin;
}

// 0x1000E0F0
bool CSR_UserEdit::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "SR_UserEdit");
    m_window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x1000E130
void CSR_UserEdit::Destroy()
{
    m_window.Destroy();
}

// 0x1000DFB0
HWND CSR_UserEdit::GetHWnd()
{
    return m_window.m_hWnd;
}

// 0x1000E140
bool CSR_UserEdit::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_window.OnMsg(pMsg, pMassive);
}
