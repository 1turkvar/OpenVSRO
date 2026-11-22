#include "SR_GameServer/GObjPC.h"

#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/AsyncQuery_Storage.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/InstanceCOS.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GObjNPCNPC.h"
#include "SR_GameServer/GObjPCProvidedB.h"
#include "SR_GameServer/GObjPC_Calls.h"       // QuestMgr_GetQuestStatus, ..
#include "SR_GameServer/GObjPCTokenMap.h"        // GameRefData_FindQuestID
#include "SR_GameServer/GStorageOP.h"
#include "ServerCommon/Guild.h"
#include "SR_GameServer/MsgStream.h"

// GObjPC_Inventory.cpp: the expansion of the inventory and the chest (slots 173 / 174, the quests
// that allow the larger inventory) and the chest / guild chest loaded for an NPC storage request.

namespace
{

// The chest (+0x1D74) or guild chest (+0x1FD8) to the client: the gold (0x3047 / 0x3253), the
// slots through g_PCDataStream in parts (0x3049 / 0x3255), then the end (0x3048 / 0x3254).
// 0 when the storage has no owner or no type. The attach / detach of the stream are inlined in
// the original.
BOOL SendStorage(CGObjPC* pPC, CGStorage* pStorage, const __int64* pnGold, WORD wGoldOpcode,
                 WORD wDataOpcode, WORD wEndOpcode)
{
    if (!pStorage->m_pOwner || pStorage->m_nType == -1)
        return FALSE;
    CMsg* pMsg = pPC->AllocMsgForPeer(wGoldOpcode);
    pMsg->WriteBytes(pnGold, 8);
    pPC->SendMsgToPeer(pMsg);
    g_PCDataBuffer.nSize = 0;
    g_PCDataBuffer.dw08 = 0;
    CMsgStream& stream = static_cast<CMsgStream&>(g_PCDataStream);
    stream.AttachBuffer(&g_PCDataBuffer);
    GStorage_WriteToStream(pStorage, &stream, 1);
    stream.DetachBuffer(&g_PCDataBuffer);
    GObjPC_SendBufferSplit(&g_PCDataBuffer, pPC, wDataOpcode);
    pPC->SendMsgToPeer(pPC->AllocMsgForPeer(wEndOpcode));
    return TRUE;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The expansion of the inventory

// sub_4E13B0 (__stdcall; CGObjPC::vf173): 1 when one of the six inventory quests has status 8 or
// a nonzero count (sub_5713D0), else 0.
BOOL __stdcall GObjPC_HasExInventoryQuest(CGObjPC* pPC)
{
    std::vector<std::string> vecName;
    vecName.push_back(std::string("QSP_CH_EXINVENTORY_1"));
    vecName.push_back(std::string("QSP_EU_EXINVENTORY_1"));
    vecName.push_back(std::string("QSP_WC_EXINVENTORY_2"));
    vecName.push_back(std::string("QSP_CA_EXINVENTORY_2"));
    vecName.push_back(std::string("QSP_KT_EXINVENTORY_3"));
    vecName.push_back(std::string("QSP_RM_EXINVENTORY_4"));

    std::vector<DWORD> vecQuestID;
    for (DWORD i = 0; !vecName.empty() && i < vecName.size(); ++i)
    {
        if (!g_pGameReferenceData)
            BSAssertFail();
        vecQuestID.push_back(GameRefData_FindQuestID(g_pGameReferenceData, &vecName[i]));
    }

    for (DWORD i = 0; !vecQuestID.empty() && i < vecQuestID.size(); ++i)
    {
        if (QuestMgr_GetQuestStatus(vecQuestID[i], &pPC->m_QuestManager) == 8)
            return TRUE;
        if (QuestMgr_GetAchievementCount(vecQuestID.at(i), &pPC->m_QuestManager))
            return TRUE;
    }
    return FALSE;
}

// CGObjPC::vf173 (0x4E1910): the inventory (kind 0: up to 99 slots with one of the quests,
// else 77) or the chest (kind 3: up to 210, the ChestSize of the record +0x21D8, 2 while it is
// 0) grows by byAmount through AQ_StorageExpander. 3 for another kind, 0x18FE above the limit,
// 2 when the job is not set up (it is not given back to its pool) or not posted, else 1.
WORD CGObjPC::ExpandInventory(DWORD dwArg1, DWORD dwArg2)
{
    int nAmount = (BYTE)dwArg1;
    int nKind = (int)dwArg2;
    if (nKind)
    {
        if (nKind != 3)
            return 3;
        BYTE byChestSize = ((CInstanceChestInfo*)m_pRecord21D8)->ChestSize;
        if (!(byChestSize > 0))
            return 2;
        if (byChestSize + nAmount > 210)
            return 0x18FE;
    }
    else
    {
        int nLimit = GObjPC_HasExInventoryQuest(this) ? 99 : 77;
        int nCapacity = m_Inventory.m_nCapacity;
        if (nLimit - nCapacity < nAmount)
            return 0x18FE;
        if (nCapacity + nAmount > 99)
            return 0x18FE;
    }
    AQ_StorageExpander* pJob = AQ_StorageExpander::Alloc();
    // BUG(GS-672): a job that fails its Init is not given back to the pool.
    if (!pJob->Init(this, nAmount, nKind))
        return 2;
    return (WORD)(2 - (GameDBJob_Post(pJob, 1) != 0));
}

// CGObjPC::vf174 (0x4E19D0): the inventory grows by byAmount up to 112 slots (kind 0, no quest
// check). 2 above the limit or on failure, else 1.
WORD CGObjPC::ExpandInventory2(DWORD dwArg1)
{
    int nAmount = (BYTE)dwArg1;
    if (m_Inventory.m_nCapacity + nAmount > 112)
        return 2;
    AQ_StorageExpander* pJob = AQ_StorageExpander::Alloc();
    // BUG(GS-672): as in slot 173.
    if (!pJob->Init(this, nAmount, 0))
        return 2;
    return (WORD)(2 - (GameDBJob_Post(pJob, 1) != 0));
}

// ---------------------------------------------------------------------------------------------
// The loaded chests (CGObjNPCNPC::OnStorageLoaded)

// sub_4E1A30 (player in ebx, the data in edi): the chest (type 3, ChestSize slots, more loaded
// slots asserted) with its COS items and linked storages, the chest gold, then sub_4E1B70.
// 0 when the storage is not set up, else 1.
BOOL GObjPC_OnChestLoaded(CGObjChar* pChar, PCData* pData)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    std::vector<DWORD>* pSlots = &pData->m_vecInventorySlot;
    int nSize = ((CInstanceChestInfo*)pPC->m_pRecord21D8)->ChestSize;
    if ((unsigned int)nSize < pSlots->size())
        BSAssertFail();
    if (!pPC->m_Chest.Init(nSize, nSize, 3, pPC, &pData->m_listItem,
                           &pData->m_listBindingOption, &pData->m_listRentItemInfo,
                           (PCDATA_ITEM_ENTRY*)pSlots))
        return FALSE;
    GStorage_RefreshEngagedCOSItem(&pPC->m_Chest, &pData->m_vecCharData);
    GStorage_AttachLinkedStorageToItem(&pPC->m_Chest, (DWORD)pData);
    pPC->m_nChestGold = ((__int64)pData->m_dwGoldHigh << 32) | pData->m_dwGoldLow;
    GObjPC_SendChest(pPC);
    return TRUE;
}

// sub_4E1AD0 (player in ebx, the data in edi): the guild chest (type 4, 210 slots, the guild's
// size available, below 30 asserted) with its COS items and the guild chest gold, then
// sub_4E1CB0. 0 (logged) when it exists already or when it is not set up, else 1. The name of
// the declaration is kept (it loads the guild chest, not the avatar inventory).
BOOL GObjPC_OnAvatarInventoryLoaded(CGObjChar* pChar, PCData* pData)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pChar);
    int nSize = ((CGuild*)pPC->m_pGuildMember)->GetChestSize();
    if (nSize < 30)
        BSAssertFail();
    if (pPC->m_GuildChest.m_pOwner && pPC->m_GuildChest.m_nType != -1)
    {
        LogPrintf(0x1000000, "Guild Chest was Already Created!");
        return FALSE;
    }
    if (!pPC->m_GuildChest.Init(nSize, 210, 4, pPC, &pData->m_listItem,
                                &pData->m_listBindingOption, &pData->m_listRentItemInfo,
                                (PCDATA_ITEM_ENTRY*)&pData->m_vecInventorySlot))
        return FALSE;
    GStorage_RefreshEngagedCOSItem(&pPC->m_GuildChest, &pData->m_vecCharData);
    pPC->m_nGuildChestGold = ((__int64)pData->m_dwGoldHigh << 32) | pData->m_dwGoldLow;
    GObjPC_SendGuildChest(pPC);
    return TRUE;
}

// sub_4E1B70 (player in esi): the chest to the client (0x3047 / 0x3049 / 0x3048).
BOOL GObjPC_SendChest(CGObjPC* pPC)
{
    return SendStorage(pPC, &pPC->m_Chest, &pPC->m_nChestGold, 0x3047, 0x3049, 0x3048);
}

// sub_4E1CB0 (player in esi): the guild chest to the client (0x3253 / 0x3255 / 0x3254).
BOOL GObjPC_SendGuildChest(CGObjPC* pPC)
{
    return SendStorage(pPC, &pPC->m_GuildChest, &pPC->m_nGuildChestGold, 0x3253, 0x3255,
                       0x3254);
}
