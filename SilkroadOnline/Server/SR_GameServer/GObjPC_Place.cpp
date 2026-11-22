// The region slots of CGObjPC (235, 299) and the durability slot 312.

#include "SR_GameServer/GObjPC_Place.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCTokenMap.h"        // InstancePC_SetPosition
#include "SR_GameServer/GStorage.h"
#include "SR_GameServer/GStorageOPPool.h"

namespace
{

inline CInstancePC* PCRecord(CGObjPC* pPC)
{
    return (CInstancePC*)pPC->m_pRecord;
}

// The world / layer of the player is one the player may return to (sub_5F85A0 1, layer 1):
// then the record follows the position.
BOOL IsSavedWorld(CGObjPC* pPC)
{
    if (!g_pGameWorldMgr)
        BSAssertFail();
    return g_pGameWorldMgr->CanReturnTo(pPC->m_WorldContext.m_wWorldID) == 1 &&
           pPC->m_WorldContext.m_wLayerID == 1;
}

// The inventory slots below this are the equipment.
const BYTE INVENTORY_EQUIP_SLOT_COUNT = 0x0D;

} // namespace

// CGObjPC::vf235 (0x4E6FE0): the region; in a saved world the region, the position and the
// world of the record (LatestRegion / WorldID inline, the position by sub_4F9850). A player
// that had a region is saved (0x80); 0x3809 sends the WORD +0x28 of the region.
void CGObjPC::SetRegion(void* pRegion)
{
    void* pOld = m_pRegion;
    m_pRegion = pRegion;
    if (IsSavedWorld(this))
    {
        PCRecord(this)->SetColumn(&InstancePCData::LatestRegion,
                                  (short)m_WorldContext.m_wRegionID);
        InstancePC_SetPosition(PCRecord(this), &m_WorldContext.m_fX);
        PCRecord(this)->SetColumn(&InstancePCData::WorldID, (short)m_WorldContext.m_wWorldID);
    }
    if (pOld)
        BackupData(0x80, 0);
    CMsg* pMsg = AllocMsgForPeer(0x3809);
    WORD wRegion = *(WORD*)((BYTE*)m_pRegion + 0x28);
    *pMsg << wRegion;
    SendMsgToPeer(pMsg);
}

// CGObjPC::vf299 (0x4E6F60): with a region link and dwArg2 0, in a saved world the region,
// position and world of the record (sub_4F9920 / sub_4F9850 / sub_4F9950); then the base.
void CGObjPC::SetRegionLink(void* pLink, DWORD dwArg2)
{
    if (m_pRegionLink && !dwArg2 && IsSavedWorld(this))
    {
        // sub_4F9920 / sub_4F9950: the column setters of LatestRegion / WorldID.
        PCRecord(this)->SetColumn(&InstancePCData::LatestRegion,
                                  (short)m_WorldContext.m_wRegionID);
        InstancePC_SetPosition(PCRecord(this), &m_WorldContext.m_fX);
        PCRecord(this)->SetColumn(&InstancePCData::WorldID, (short)m_WorldContext.m_wWorldID);
    }
    CGObjChar::SetRegionLink(pLink, dwArg2);
}

// CGObjPC::vf312 (0x4E7100): the body is GObjPC_OffsetItemDurability (its callers call the
// free function); the slot returns its int.
int CGObjPC::OffsetItemDurability(DWORD dwArg1, DWORD dwArg2)
{
    return GObjPC_OffsetItemDurability(this, (int)dwArg1, (int)dwArg2);
}

// The body of slot 312: an equipment of the inventory slot (the byte of nSlot) changes its
// durability by nDelta (nothing for a broken one and no repair). An equipped item (slot below
// 13) that breaks leaves the parameter keeper; one repaired from 0 leaves and enters it again
// (sub_4E3760); both update the skills (sub_59F0E0) and send the stats. Then 0x3052 (slot, new
// durability); 1.
int GObjPC_OffsetItemDurability(CGObjPC* pPC, int nSlot, int nDelta)
{
    if (!nDelta)
        return 0;
    BYTE bySlot = (BYTE)nSlot;
    CGItem* pItem = GStorage_GetItem(&pPC->m_Inventory, bySlot);
    if (!pItem || !pItem->IsEquip())
        return 0;
    int nOld = GItem_GetRecord(pItem)->Data;
    if (!nOld && nDelta <= 0)
        return 0;
    int nNew = static_cast<CGItemEquip*>(pItem)->ChangeDurability(nDelta);
    if (bySlot < INVENTORY_EQUIP_SLOT_COUNT)
    {
        if (!nOld)
        {
            if (nNew)
            {
                RemoveParamKeeperItemEntry_2(pItem, pPC, 0);
                GItem_4E3760(pItem, pPC);
                pPC->m_SkillBlock.ReapplyItemBuffs();
                pPC->SendCharStats();
            }
        }
        else if (!nNew)
        {
            RemoveParamKeeperItemEntry_2(pItem, pPC, 0);
            pPC->m_SkillBlock.ReapplyItemBuffs();
            pPC->SendCharStats();
        }
    }
    CMsg* pMsg = pPC->AllocMsgForPeer(0x3052);
    *pMsg << bySlot;
    *pMsg << nNew;
    pPC->SendMsgToPeer(pMsg);
    return 1;
}
