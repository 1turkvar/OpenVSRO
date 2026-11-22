#include "SR_GameServer/GEventDaemon.h"

#include <vector>

#include "SR_GameServer/EventDaemon_Action.h"

// sub_611FD0
DWORD CGEventDaemon::GetFirst164()
{
    if (m_vec164.begin() == m_vec164.end())
        return 0;
    return *m_vec164.begin();
}
