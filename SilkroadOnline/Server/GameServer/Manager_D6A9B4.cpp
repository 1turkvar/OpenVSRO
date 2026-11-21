#include "GameServer/Manager_D6A9B4.h"

#include <vector>

// sub_6159E0
BOOL Manager_D6A9B4_HasRefObj(CManager_D6A9B4* pMgr, DWORD dwRefObjID)
{
    const std::vector<const BYTE*>& entries = *(const std::vector<const BYTE*>*)pMgr;
    for (std::vector<const BYTE*>::const_iterator it = entries.begin(); it != entries.end(); ++it)
    {
        if (*(const DWORD*)(*it + 0x10) == dwRefObjID)
            return TRUE;
    }
    return FALSE;
}

int Manager_D6A9B4_Sub6159E0(CManager_D6A9B4* pMgr, DWORD dwRefObjID)
{
    return Manager_D6A9B4_HasRefObj(pMgr, dwRefObjID);
}
