#include "ModulePatch.h"

// 0x10001060, 0x100010E0
static CModulePatch s_plugin;

// 0x10001060
CModulePatch::CModulePatch()
{
}

// 0x100010F0, deleting destructor 0x100010C0
CModulePatch::~CModulePatch()
{
}

// 0x10001140
bool CModulePatch::Create(sPluginCreateInfo* info)
{
    info->pPlugin = this;
    strcpy_s(info->pszName, MAX_PATH, "ModulePatch");
    m_window.Create(*info);
    return true;
}

// 0x10001180
void CModulePatch::Destroy()
{
    m_window.Destroy();
}

// 0x10001000
HWND CModulePatch::GetHWnd()
{
    return m_window.GetHWnd();
}

// 0x10001190
bool CModulePatch::OnMsg(CMsg* msg, ServerFramework::CMassiveMsg* massive)
{
    return m_window.OnMsg(msg, massive);
}

// 0x10001010
__declspec(dllexport) bool __cdecl CreatePlugin(sPluginCreateInfo* info)
{
    if (info->dwReserved == 1)
        return false;
    g_pBSNet = info->pNet->GetNetEngine();
    g_pfnSMLog = info->pfnLog;
    return s_plugin.Create(info);
}
