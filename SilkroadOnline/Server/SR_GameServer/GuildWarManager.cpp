#include <winsock2.h>
#include <windows.h>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"     // g_pBSNet
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"    // MainProcess_SendToShardManager
#include "SR_GameServer/GameWorldExtern.h"     // ASSOCIATION_REPUTATION

// GuildWarManager.cpp: the leaf functions of the guild war manager (CGuildWarManager,
// 0xD6A988; the class itself belongs to a later chunk). The manager keeps the reputation values
// of the two associations at +0x04 and +0x18 (0x14 bytes each).

namespace
{

inline ASSOCIATION_REPUTATION* GuildWarManager_Reputation(CGuildWarManager* pMgr, DWORD dwOffset)
{
    return (ASSOCIATION_REPUTATION*)((BYTE*)pMgr + dwOffset);
}

} // namespace

// sub_5B9750 (block in eax, index in dl, manager in ecx)
BOOL GuildWarManager_GetReputation(ASSOCIATION_REPUTATION* pOut, BYTE byIndex,
                                   CGuildWarManager* pMgr)
{
    if (byIndex == 0)
    {
        *pOut = *GuildWarManager_Reputation(pMgr, 0x04);
        return TRUE;
    }
    if (byIndex == 1)
    {
        *pOut = *GuildWarManager_Reputation(pMgr, 0x18);
        return TRUE;
    }
    return FALSE;
}

// sub_5B97B0 (block in eax, index in dl, manager in ecx): the index is compared as a BYTE.
BOOL GuildWarManager_SetReputation(ASSOCIATION_REPUTATION* pBlock, int nIndex,
                                   CGuildWarManager* pMgr)
{
    if ((BYTE)nIndex == 0)
    {
        *GuildWarManager_Reputation(pMgr, 0x04) = *pBlock;
        return TRUE;
    }
    if ((BYTE)nIndex == 1)
    {
        *GuildWarManager_Reputation(pMgr, 0x18) = *pBlock;
        return TRUE;
    }
    return FALSE;
}

// sub_5B9810 (GuildWarManager_Broadcast, sub_5B9840, only calls it): the empty request 0x7CDC
// to the shard manager. eax: the result of MainProcess_SendToShardManager.
int GuildWarManager_RequestState()
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    *pMsg->m_pOpcode = 0x7CDC;
    return MainProcess_SendToShardManager(pMsg);
}
