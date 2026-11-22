#include "SR_GameServer/EventDaemon_Action.h"

#include <vector>

// CEventDaemon_Action::vf01
BOOL CEventDaemon_Action::Init(DWORD dwParam1, DWORD dwParam2)
{
    m_dwParam1 = dwParam1;
    m_dwParam2 = dwParam2;
    return TRUE;
}

// CEventDaemon_Action::vf02
BOOL CEventDaemon_Action::Reset()
{
    m_dwParam1 = 0;
    m_dwParam2 = 0;
    return FALSE;
}

// sub_611FD0
DWORD GEventDaemon_GetFirst164(CGEventDaemon* pDaemon)
{
    std::vector<DWORD>& vec = *(std::vector<DWORD>*)((BYTE*)pDaemon + 0x164);
    if (vec.begin() == vec.end())
        return 0;
    return *vec.begin();
}
