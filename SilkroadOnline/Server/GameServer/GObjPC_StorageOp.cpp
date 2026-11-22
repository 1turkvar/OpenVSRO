// GObjPC_StorageOp.cpp: the storage operation request of a player (slot 386), the equipment
// changes after an operation and the post of the storage updater job.

#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "GameServer/AQStorageJobs.h"
#include "GameServer/AQStorageUpdater.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/GItem.h"
#include "GameServer/GItemEquip.h"
#include "GameServer/GObjCOS_Pet.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Query.h"
#include "GameServer/GObjPC_StorageMsg.h"
#include "GameServer/GStorageOP.h"
#include "GameServer/GStorageOPPool.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/StorageUpdate.h"

// The storage operation handlers of a player, indexed by the operation byte (0xCD3B58, 0x36
// 8-byte member pointers; zero in the image, filled by the dynamic initializer below).
typedef WORD (CGObjPC::*PFN_PC_STORAGE_OP)(STORAGE_UPDATE* pUpdate);
PFN_PC_STORAGE_OP g_apfnPCStorageOp[0x36];

C_ASSERT(sizeof(PFN_PC_STORAGE_OP) == 8);

namespace
{

// The empty static object (0xCD3B54, right before the table) whose constructor fills the table
// (CGObjPC::InitStorageOpTable 0x50CE80, reached from the dynamic initializer 0xACBC20; it
// returns the object). The operations 0x0E, 0x0F, 0x15, 0x16, 0x19, 0x1C, 0x22, 0x25, 0x26,
// 0x29 and 0x2C .. 0x35 keep a null handler (StorageOperation refuses 0x0E / 0x0F / 0x15 /
// 0x16 / 0x22 before the call). The order of the stores is the original's.
// BUG(GS-876): the other empty entries are called: operations 0x19, 0x1C, 0x25, 0x26, 0x29 and
// 0x2C .. 0x35 jump to address 0.
struct PC_STORAGE_OP_TABLE_INIT
{
    PC_STORAGE_OP_TABLE_INIT()
    {
        g_apfnPCStorageOp[0x00] = &CGObjPC::StorageOp_MoveItem;
        g_apfnPCStorageOp[0x01] = &CGObjPC::StorageOp_ChestMoveItem;
        g_apfnPCStorageOp[0x02] = &CGObjPC::StorageOp_InventoryToChest;
        g_apfnPCStorageOp[0x03] = &CGObjPC::StorageOp_ChestToInventory;
        g_apfnPCStorageOp[0x04] = &CGObjPC::StorageOp_TradeAddItem;
        g_apfnPCStorageOp[0x05] = &CGObjPC::StorageOp_TradeRemoveItem;
        g_apfnPCStorageOp[0x06] = &CGObjPC::StorageOp_PickItem;
        g_apfnPCStorageOp[0x07] = &CGObjPC::StorageOp_DropItem;
        g_apfnPCStorageOp[0x08] = &CGObjPC::StorageOp_BuyItem;
        g_apfnPCStorageOp[0x18] = &CGObjPC::StorageOp_BuySilkmallItem;
        g_apfnPCStorageOp[0x09] = &CGObjPC::StorageOp_SellItem;
        g_apfnPCStorageOp[0x0A] = &CGObjPC::StorageOp_DropGold;
        g_apfnPCStorageOp[0x0B] = &CGObjPC::StorageOp_ChestGold;
        g_apfnPCStorageOp[0x0C] = &CGObjPC::StorageOp_ChestGold;
        g_apfnPCStorageOp[0x0D] = &CGObjPC::StorageOp_TradeSetGold;
        g_apfnPCStorageOp[0x10] = &CGObjPC::StorageOp_MoveItem;
        g_apfnPCStorageOp[0x11] = &CGObjPC::StorageOp_PickItem;
        g_apfnPCStorageOp[0x12] = &CGObjPC::StorageOp_DropItem;
        g_apfnPCStorageOp[0x13] = &CGObjPC::StorageOp_BuyItem;
        g_apfnPCStorageOp[0x14] = &CGObjPC::StorageOp_SellItem;
        g_apfnPCStorageOp[0x17] = &CGObjPC::StorageOp_DropItem;
        g_apfnPCStorageOp[0x1A] = &CGObjPC::StorageOp_MoveAlliedStorage;
        g_apfnPCStorageOp[0x1B] = &CGObjPC::StorageOp_MoveAlliedStorage;
        g_apfnPCStorageOp[0x20] = &CGObjPC::StorageOp_GuildChestGold;
        g_apfnPCStorageOp[0x21] = &CGObjPC::StorageOp_GuildChestGold;
        g_apfnPCStorageOp[0x1E] = &CGObjPC::StorageOp_InventoryToGuildChest;
        g_apfnPCStorageOp[0x1F] = &CGObjPC::StorageOp_GuildChestToInventory;
        g_apfnPCStorageOp[0x1D] = &CGObjPC::StorageOp_GuildChestMoveItem;
        g_apfnPCStorageOp[0x23] = &CGObjPC::StorageOp_AvatarItem;
        g_apfnPCStorageOp[0x24] = &CGObjPC::StorageOp_AvatarItem;
        g_apfnPCStorageOp[0x27] = &CGObjPC::StorageOp_PushToLinkedStorage;
        g_apfnPCStorageOp[0x28] = &CGObjPC::StorageOp_PopFromLinkedStorage;
        g_apfnPCStorageOp[0x2A] = &CGObjPC::StorageOp_CheckItemData;
        g_apfnPCStorageOp[0x2B] = &CGObjPC::StorageOp_BuyItem;
    }
};

// 0xCD3B54. Defined after the table in the same file, so the table exists when it runs.
PC_STORAGE_OP_TABLE_INIT g_PCStorageOpTableInit;

} // namespace

// Provided by GS62: sub_59F0E0 (__stdcall, the skill block +0xA30 of the player): the passive
// skills are applied again after the equipment changed.
void __stdcall SkillBlock_ReapplyPassives(CGCharSkillBlock* pBlock);
// Provided by GS76: CGameWorld slot 18 (+0x48): whether the item may be put into equipment slot
// 8 in this world.
BOOL GameWorld_CheckEquipItem(CGameWorld* pWorld, CGItem* pItem);

namespace
{

const WORD MSG_STORAGE_ACK          = 0xB034;

const WORD STORAGE_ERR_INVALID_OP   = 5;
const WORD STORAGE_ERR_DEAD         = 2;
const WORD STORAGE_ERR_POST_FAILED  = 0x1811;
const WORD STORAGE_ERR_BUSY         = 0x1834;
const WORD STORAGE_ERR_DENIED       = 0x180E;
const WORD STORAGE_RESULT_SILENT    = 0x189B;

// The equipment slots before the inventory slots.
const BYTE STORAGE_FIRST_INV_SLOT   = 13;

const BYTE STORAGE_OP_COUNT         = 0x36;

// The inlined tail of StorageUpdate_Post: a job that fails Init goes back to its pool (slot 3).
template <class T>
WORD PostUpdaterJob(T* pJob, STORAGE_UPDATE* pUpdate)
{
    if (!pJob->Init(pUpdate))
    {
        pJob->ReturnToPool();
        return STORAGE_ERR_POST_FAILED;
    }
    return GameDBJob_Post(pJob, 1) ? 1 : STORAGE_ERR_POST_FAILED;
}

} // namespace

// The equipment moves of the update and its sub-updates are collected (the update first for an
// operation 0 into / out of an equipment slot or an operation 7 out of one, the sub-updates
// first for 0x23 / 0x24; other operations do nothing). The items taken off leave the parameter
// keeper and lose their plus / set abilities; the items put on are attached. Any change applies
// the passive skills again and sends the character stats (slot 334). IDA named it after its log
// string; it is not a CGItemEquip method.
void GObjPC_ApplyEquipChanges(STORAGE_UPDATE* pUpdate, CGObjPC* pPC, WORD* pwResult)
{
    std::vector<CGItem*> vecEquipped;
    std::vector<CGItem*> vecUnequipped;
    BYTE byOperation = pUpdate->m_byOperation;
    if ((byOperation == 0 && (pUpdate->m_bySrcSlot < STORAGE_FIRST_INV_SLOT
                              || pUpdate->m_bySlot < STORAGE_FIRST_INV_SLOT))
        || (byOperation == 7 && pUpdate->m_bySrcSlot < STORAGE_FIRST_INV_SLOT))
    {
        GObjPC_OnEquipMoved(pPC, pUpdate, &vecEquipped, &vecUnequipped);
        for (size_t i = 0; i < pUpdate->m_vecSub.size(); ++i)
            GObjPC_OnEquipMoved(pPC, &pUpdate->m_vecSub.at(i), &vecEquipped, &vecUnequipped);
    }
    else
    {
        if (byOperation != 0x23 && byOperation != 0x24)
            return;
        for (size_t i = 0; i < pUpdate->m_vecSub.size(); ++i)
            GObjPC_OnEquipMoved(pPC, &pUpdate->m_vecSub.at(i), &vecEquipped, &vecUnequipped);
        GObjPC_OnEquipMoved(pPC, pUpdate, &vecEquipped, &vecUnequipped);
    }

    for (size_t i = 0; i < vecUnequipped.size(); ++i)
    {
        CGItem* pItem = vecUnequipped[i];
        RemoveParamKeeperItemEntry_2(pItem, pPC, 0);
        if (pItem->IsDevilSpirit() == 1)
        {
            // The DWORD 2 is compared as a WORD.
            DWORD dwResult = 2;
            GItemEquip_DetachOptLevelBonus((CGItemEquip*)pItem, (WORD*)&dwResult);
            if (*(WORD*)&dwResult != 1)
                LogPrintf(0x2000000,
                          "CGItemEquip::DetachAbilityByItemOptLevel() - What the hell? -_-;");
        }
        // A set item taken off while nothing is put on loses its set ability first.
        if (pItem->IsSetItem() == 1 && vecEquipped.empty())
        {
            *pwResult = GItemEquip_ApplyItemAbility((CGItemEquip*)pItem, pPC, 2, 0);
            if (*pwResult != 1)
                return;
        }
        *pwResult = GItemEquip_ApplyItemAbility((CGItemEquip*)pItem, pPC, 3, 2);
        if (*pwResult != 1)
            return;
    }

    for (size_t i = 0; i < vecEquipped.size(); ++i)
        GItem_4E3760(vecEquipped[i], pPC);
    if (!vecEquipped.empty() || !vecUnequipped.empty())
    {
        SkillBlock_ReapplyPassives(&pPC->m_SkillBlock);
        pPC->SendCharStats();
    }
}

// The storage updater job of the update: AQ_SlotUpdater for parameter 0 == 1, the package item
// updater for the operations 8, 0x13, 0x18 and 0x2B, AQ_StorageUpdater otherwise. 1 when it is
// posted, 0x1811 otherwise (an update without a player asserts).
WORD StorageUpdate_Post(STORAGE_UPDATE* pUpdate)
{
    if (!pUpdate->m_pPC)
    {
        BSAssertFail();
        return STORAGE_ERR_POST_FAILED;
    }
    if (pUpdate->m_adwParam[0] == 1)
        return PostUpdaterJob(AQ_SlotUpdater::Alloc(), pUpdate);
    BYTE byOperation = pUpdate->m_byOperation;
    if (byOperation == 8 || byOperation == 0x13 || byOperation == 0x2B || byOperation == 0x18)
        return PostUpdaterJob(AQ_StorageUpdaterForPacakageItem::Alloc(), pUpdate);
    return PostUpdaterJob(AQ_StorageUpdater::Alloc(), pUpdate);
}

// dwArg1: the storage request (CMsg*). The player stops, the update is read and checked, the
// handler of the operation runs and the result is answered with 0xB034. A post failure (0x1811)
// disconnects the player, a broken equipment / avatar set too (without an answer).
void CGObjPC::StorageOperation(DWORD dwArg1)
{
    CMsg* pMsg = (CMsg*)dwArg1;
    StopMove(GetMoveAngle(), 1);
    STORAGE_UPDATE update;
    Msg_ReadStorageUpdate(pMsg, &update);

    WORD wResult = 0;
    BYTE byOperation = update.m_byOperation;
    if ((GetMotionState() == 15 || m_SkillBlock.m_pStoneBuff) && byOperation == 0
        && (update.m_bySrcSlot < STORAGE_FIRST_INV_SLOT
            || update.m_bySlot < STORAGE_FIRST_INV_SLOT))
    {
        wResult = STORAGE_ERR_BUSY;
    }
    else if (GetLifeState() == 2 && byOperation != 0x18 && byOperation != 0x17)
    {
        wResult = STORAGE_ERR_DEAD;
    }
    else if (byOperation == 0x0E || byOperation == 0x0F || byOperation == 0x15
             || byOperation == 0x16 || byOperation == 0x22)
    {
        wResult = STORAGE_ERR_POST_FAILED;
    }
    else if (byOperation == 0x17)
    {
        // Only an operation 0x17 the server made itself (no session) passes, and it skips the
        // range check.
        if (pMsg->m_dwSessionID)
            wResult = STORAGE_ERR_POST_FAILED;
    }
    else
    {
        if (byOperation == 0 && IsCasting())
        {
            if (update.m_bySlot == 7)
            {
                CGItem* pItem = GetInventoryItem(update.m_bySrcSlot);
                if (pItem && pItem->IsShield())
                    wResult = STORAGE_ERR_BUSY;
            }
            else if (update.m_bySlot == 6)
            {
                wResult = STORAGE_ERR_BUSY;
            }
        }
        if (!wResult && update.m_byOperation >= STORAGE_OP_COUNT)
            wResult = STORAGE_ERR_INVALID_OP;
    }

    if (!wResult)
    {
        byOperation = update.m_byOperation;
        BYTE byState = m_pLifeState[6];
        if (byState == 4)
            wResult = STORAGE_ERR_BUSY;
        else if ((byState == 2 || byState == 7) && byOperation != 4 && byOperation != 5
                 && byOperation != 13)
            wResult = STORAGE_ERR_BUSY;
    }

    if (!wResult && update.m_byOperation == 0 && update.m_bySlot == 8)
    {
        CGItem* pItem = GetInventoryItem(update.m_bySrcSlot);
        if (pItem)
        {
            GOBJ_POSITION pos;
            GOBJ_POSITION* pPos = GetWorldID(&pos);
            CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(),
                                                        pPos->wGameWorldID);
            if (pWorld && !GameWorld_CheckEquipItem(pWorld, pItem))
                wResult = STORAGE_ERR_DENIED;
        }
    }

    if (!wResult)
    {
        if (m_pLifeState[0x13])
        {
            GObjChar_4E0C60(this, 0);
            wResult = STORAGE_ERR_DENIED;
        }
        else
        {
            update.m_pPC = this;
            update.m_pPC2 = this;
            wResult = (this->*g_apfnPCStorageOp[update.m_byOperation])(&update);
            if (!GStorage_CheckEquipsetIntegrity(&m_Inventory)
                || !GStorage_CheckAvatarsetIntegrity(&m_AvatarInventory))
            {
                GObjPC_Disconnect(this, 4);
                return;
            }
            if (wResult == STORAGE_RESULT_SILENT)
                return;
            if (wResult == 1)
            {
                switch (update.m_byOperation)
                {
                case 4:
                case 5:
                case 10:
                case 13:
                    {
                        CMsg* pAck = AllocMsgForPeer(MSG_STORAGE_ACK);
                        BYTE byOk = 1;
                        pAck->WriteBytes(&byOk, 1);
                        Msg_WriteStorageUpdate(pAck, &update, 1);
                        SendMsgToPeer(pAck);
                    }
                    return;
                case 26:
                case 27:
                    return;
                default:
                    break;
                }

                GObjPC_ApplyEquipChanges(&update, this, &wResult);
                if (wResult != 1)
                    goto Error;
                wResult = StorageUpdate_Post(&update);
                if (wResult == 1)
                    return;
                // The gold moved between the chest and the inventory goes back.
                byOperation = update.m_byOperation;
                if (byOperation == 0x0B || byOperation == 0x0C)
                {
                    if (update.m_pPC != this)
                        BSAssertFail();
                    __int64 nAmount = update.m_List.anValue[0];
                    m_nChestGold += update.m_byOperation == 0x0C ? -nAmount : nAmount;
                    OffsetGold(update.m_byOperation == 0x0C ? nAmount : -nAmount, 0, 1, 0);
                }
                else if (byOperation == 0x21 || byOperation == 0x20)
                {
                    if (update.m_pPC != this)
                        BSAssertFail();
                    __int64 nAmount = update.m_List.anValue[0];
                    // BUG(GS-877): the guild chest gold goes back into the chest gold (+0x1CA8),
                    // not into the guild chest gold (+0x2000).
                    m_nChestGold += update.m_byOperation == 0x20 ? -nAmount : nAmount;
                    OffsetGold(update.m_byOperation == 0x20 ? nAmount : -nAmount, 0, 1, 0);
                }
            }
        }
    }

Error:
    pMsg->SkipRemaining();
    GObjPC_SendError(this, MSG_STORAGE_ACK, wResult);
    if (wResult == STORAGE_ERR_POST_FAILED)
    {
        LogPrintf(0x1000000,
                  "PC::StorageOperation posting AsyncQuery failed. will be disconnected!!! "
                  "[op: %d][MsgProcState: %d]",
                  update.m_byOperation, m_pLifeState[4]);
        GObjPC_Disconnect(this, 4);
    }
}
