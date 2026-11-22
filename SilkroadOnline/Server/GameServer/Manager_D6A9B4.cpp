#include "GameServer/Manager_D6A9B4.h"

// sub_6159E0
BOOL CManager_D6A9B4::HasRefObj(DWORD dwRefObjID)
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        if ((*it)->dwRefObjID == dwRefObjID)
            return TRUE;
    }
    return FALSE;
}

// sub_615A20
WORD CManager_D6A9B4::GetFixedDamage(DWORD dwRefObjID)
{
    for (std::vector<AI_SPAWN_ENTRY*>::iterator it = m_vecEntry.begin(); it != m_vecEntry.end();
         ++it)
    {
        if ((*it)->dwRefObjID == dwRefObjID)
            return (*it)->wFixedDamage;
    }
    return 0;
}
