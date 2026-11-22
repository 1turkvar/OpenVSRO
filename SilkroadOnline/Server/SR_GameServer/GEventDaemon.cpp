#include "SR_GameServer/EventDaemon_Action.h"

#include <vector>

// sub_611FD0
DWORD GEventDaemon_GetFirst164(CGEventDaemon* pDaemon)
{
    std::vector<DWORD>& vec = *(std::vector<DWORD>*)((BYTE*)pDaemon + 0x164);
    if (vec.begin() == vec.end())
        return 0;
    return *vec.begin();
}
