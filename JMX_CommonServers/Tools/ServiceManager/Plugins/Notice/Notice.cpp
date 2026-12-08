#include "Notice.h"

#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"

ISMServerArchitecture*  g_pSMArch = NULL;       // 0x1007DC8C
ISMNet*                 g_pSMNet = NULL;        // 0x1007DC90
sSMCSetting*            g_pSMSetting = NULL;    // 0x1007DC9C

CNotice g_Notice;                               // 0x100BED18

// 0x10003C40: the only export (SM_CREATE_PLUGIN_EXPORT).
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* pInfo)
{
    if (pInfo->dwReserved == 1)
        return false;
    g_pSMArch = pInfo->pArch;
    g_pfnSMLog = pInfo->pfnLog;
    g_pSMNet = pInfo->pNet;
    // The engine of the plugin's CMassiveMsg (0x1007DC98).
    g_pBSNet = pInfo->pNet->GetNetEngine();
    g_pSMSetting = pInfo->pSetting;
    return g_Notice.Create(pInfo);
}

// 0x10003C90
CNotice::CNotice()
{
}

// 0x10003D20
CNotice::~CNotice()
{
}

// 0x10003D10
CNotice* CNotice::GetInstance()
{
    return &g_Notice;
}

// 0x10003D70
bool CNotice::Create(sPluginCreateInfo* pInfo)
{
    pInfo->pPlugin = this;
    strcpy_s(pInfo->pszName, MAX_PATH, "Notice");
    m_Window.Create(pInfo->hPlugin, pInfo->hParent);
    return true;
}

// 0x10003DB0
void CNotice::Destroy()
{
    m_Window.ClearArticles();
}

// 0x10003C30
HWND CNotice::GetHWnd()
{
    return m_Window.m_hWnd;
}

// 0x10003DC0
bool CNotice::OnMsg(CMsg* pMsg, ServerFramework::CMassiveMsg* pMassive)
{
    return m_Window.OnMsg(pMsg, pMassive);
}
