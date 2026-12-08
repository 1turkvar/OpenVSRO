#include "PluginUtil.h"

#include <utility>

using namespace ServerFramework;

// SR_UserPunishment 0x1000C260, SR_Scheduler 0x100087D0
void InsertCommandHandlerWithCode(CWindowBase* pWindow, WORD wID, WORD wCode,
                                  PFN_WINDOW_HANDLER pfn)
{
    pWindow->m_mapCmdHandler.insert(std::make_pair((UINT)MAKELONG(wID, wCode), pfn));
}
