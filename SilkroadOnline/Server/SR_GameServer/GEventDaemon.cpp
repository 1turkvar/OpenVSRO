#include "SR_GameServer/GEventDaemon.h"

#include <vector>

#include "SR_GameServer/EventDaemon_Action.h"
#include "SR_GameServer/Object/GObjPC_MsgHandler_SpecialCommand.h"     // ED_Job

// sub_611FB0
const char* CGEventDaemon::GetJobName()
{
    if (!m_pJob)
        return NULL;
    return m_pJob->m_strName.c_str();
}

// sub_611FD0
DWORD CGEventDaemon::GetFirst164()
{
    if (m_vec164.begin() == m_vec164.end())
        return 0;
    return *m_vec164.begin();
}
