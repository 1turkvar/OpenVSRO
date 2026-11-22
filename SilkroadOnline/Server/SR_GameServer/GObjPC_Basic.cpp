#include "SR_GameServer/GObjPC_Basic.h"

#include <time.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/AQBase.h"
#include "SR_GameServer/AsyncJobMgr.h"
#include "SR_GameServer/CmdSrcNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemCOSSummoner.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/GItemExpendable.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Calls.h"
#include "SR_GameServer/GStorageOP.h"
#include "SR_GameServer/OpenMarketAgent.h"
#include "SR_GameServer/PotionRecovery.h"

namespace
{

inline CCmdSrcNet* PCCmdSource(CGObjPC* pPC)
{
    return (CCmdSrcNet*)pPC->m_pCmdSource;
}

// The inventory slots of the TypeID helpers.
const int INVENTORY_SLOT_WEAPON     = 6;
const int INVENTORY_SLOT_SHIELD     = 7;
const int AVATAR_SLOT_4             = 4;

// dword_C63F44: the inventory slot of each armour index of sub_4EADC0.
const int s_anArmorSlot[7] = { (int)0x80000000, 0, 2, 1, 4, 3, 5 };

// The TypeID of the equipment in an inventory slot (sub_4EAD40 / sub_4EAD80): 0 for an empty
// slot or a broken equipment (+0x190 read without a kind check).
WORD* GetEquipTypeID(WORD* pOut, CGObjChar* pChar, int nSlot)
{
    CGItem* pItem = GStorage_GetItem(&pChar->m_Inventory, nSlot);
    if (!pItem || static_cast<CGItemEquip*>(pItem)->m_bBroken)
    {
        *pOut = 0;
        return pOut;
    }
    pItem->GetTID(pOut);
    return pOut;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Command source

// CGObjPC::vf02 (0x4E5920): the JID of the login data; 0 (asserted) without a source.
DWORD CGObjPC::GetJID()
{
    CCmdSrcNet* pSource = PCCmdSource(this);
    if (!pSource)
    {
        BSAssertFail();
        return 0;
    }
    return pSource->m_Info.dwJID;
}

// CGObjPC::vf335 (0x4E5950)
int CGObjPC::IsGM()
{
    return (BYTE)PCCmdSource(this)->IsGMByLevel();
}

// CGObjPC::vf397 (0x4E5960)
int CGObjPC::vf397(DWORD dwArg1)
{
    return PCCmdSource(this)->HasGMPermission((WORD)dwArg1);
}

// CGObjPC::vf340 / vf341 (0x4E5980 / 0x4E59A0): the extra values 4 / 3 of the source.
int CGObjPC::GetUserExtra4(DWORD dwArg1)
{
    return (BYTE)PCCmdSource(this)->GetExtra(4, (DWORD*)dwArg1);
}

int CGObjPC::GetUserExtra3(DWORD dwArg1)
{
    return (BYTE)PCCmdSource(this)->GetExtra(3, (DWORD*)dwArg1);
}

// ---------------------------------------------------------------------------------------------
// Job and state

// sub_4E5940
BOOL GObjPC_IsStateByte11Set(CGObjPC* pPC)
{
    return pPC->m_pLifeState[0x11] == 1;
}

// CGObjPC::vf337 (0x4E59C0): the job state 3, 1 or 4.
int CGObjPC::IsTraderSideJob()
{
    BYTE byJob = GetJobState();
    return byJob == 3 || byJob == 1 || byJob == 4;
}

// CGObjPC::vf338 (0x4E59E0): the job state 2 or 4 (asked twice).
int CGObjPC::IsThiefSideJob()
{
    if (GetJobState() == 2)
        return 1;
    if (GetJobState() == 4)
        return 1;
    return 0;
}

// CGObjPC::vf332 (0x4E6F30): the DWORD +0x1C of the object +0x1CB0.
int CGObjPC::GetRefObjDword250()
{
    return *(int*)((BYTE*)m_dw1CB0 + 0x1C);
}

// CGObjPC::vf218 (0x4E6F40): the base, then the connection closed with reason 4. The original
// returns what sub_4DF050 leaves in eax.
BYTE CGObjPC::OnDecayed()
{
    BYTE byResult = CGObj::OnDecayed();
    GObjPC_Disconnect(this, 4);
    return byResult;
}

// sub_4E67B0
void GObjPC_ResetOnDie(CGObjPC* pPC)
{
    pPC->m_PotionRecovery.Clear();
    pPC->m_AsyncJobMgr.RemoveJob(0, 6, 6);
    *(DWORD*)(pPC->m_pLifeState + 8) = 0;
}

// ---------------------------------------------------------------------------------------------
// Equipment

// sub_4EAD40
WORD* GObjChar_GetWeaponTypeID(WORD* pOut, CGObjChar* pChar)
{
    return GetEquipTypeID(pOut, pChar, INVENTORY_SLOT_WEAPON);
}

// sub_4EAD80
WORD* GObjChar_GetSlot7TypeID(WORD* pOut, CGObjChar* pChar)
{
    return GetEquipTypeID(pOut, pChar, INVENTORY_SLOT_SHIELD);
}

// sub_4EADC0: the index is compared signed (a negative one reads before the table).
WORD* GObjChar_GetArmorTypeID(int nIndex, CGObjChar* pChar, WORD* pOut)
{
    if (nIndex <= 6)
    {
        CGItem* pItem = GStorage_GetItem(&pChar->m_Inventory, s_anArmorSlot[nIndex]);
        if (pItem && pItem->IsEquip() && !static_cast<CGItemEquip*>(pItem)->m_bBroken)
        {
            pItem->GetTID(pOut);
            return pOut;
        }
    }
    *pOut = 0;
    return pOut;
}

// sub_4EAE20: the missing item's NULL is the 0 stored.
WORD* GObjChar_GetAvatarSlot4TypeID(WORD* pOut, CGObjChar* pChar)
{
    CGItem* pItem = GStorage_GetItem(&pChar->m_AvatarInventory, AVATAR_SLOT_4);
    if (!pItem)
    {
        *pOut = 0;
        return pOut;
    }
    pItem->GetTID(pOut);
    return pOut;
}

// CGObjPC::vf347 (0x4EAE50): sub_59E650 of the skill block with the weapon.
int CGObjPC::vf347()
{
    WORD wTypeID;
    return m_SkillBlock.GetWeaponSkillID(*GObjChar_GetWeaponTypeID(&wTypeID, this));
}

// sub_4EB2D0: 2 (asserted) without a controller.
WORD GObjPC_CheckTrijobEquip(CGObjPC* pPC, BYTE byKind)
{
    void* pController = pPC->m_WorldContext.m_pController;
    if (!pController)
    {
        BSAssertFail();
        return 2;
    }
    WORD wResult = 0;
    WorldContextController_Slot6(pController, pPC, byKind, &wResult);
    return wResult;
}

// ---------------------------------------------------------------------------------------------
// COS and items

// sub_4EB2C0
WORD GObjPC_CanSummonCOS(CGObjPC* pPC, const RefObjCommon* pRefCOS)
{
    return pPC->m_COSManager.CanSummon(pRefCOS);
}

// sub_4EB3F0
BOOL GObjPC_StartSummonDelay(CGObjPC* pPC)
{
    if (pPC->m_dw2180)
        return FALSE;
    pPC->m_dw2180 = 60;
    return TRUE;
}

// sub_4EB410: the cooldown bit of the expendable (TypeID3 / TypeID4): 3-1: 1, 2, 4, 8, 0x10, -,
// 0x20 for 1 .. 7 (other kinds FALSE); 3-2: 0x100 for 1, else 0x40; 3-13-13: bit 0 unless the
// first parameter of the reference is set (then FALSE). The bits are tested against byte 8 of
// the state block of the player.
BOOL GObjPC_CheckItemCooldown(CGObjPC* pPC, int* pnCoolID, CGItem* pItem)
{
    if (!pItem->IsExpendables())
        return FALSE;
    int nMask = pPC->m_pLifeState[8];
    *pnCoolID = 0;
    WORD wTypeID;
    BYTE byType3 = (BYTE)((*pItem->GetTID(&wTypeID) >> 7) & 0x0F);
    BYTE byType4 = (BYTE)((*pItem->GetTID(&wTypeID) >> 11) & 0x1F);
    switch (byType3)
    {
    case 1:
        switch (byType4)
        {
        case 1:
            *pnCoolID = 1;
            break;
        case 2:
            *pnCoolID = 2;
            break;
        case 3:
            *pnCoolID = 4;
            break;
        case 4:
            *pnCoolID = 8;
            break;
        case 5:
            *pnCoolID = 0x10;
            break;
        case 7:
            *pnCoolID = 0x20;
            break;
        default:
            return FALSE;
        }
        return (*pnCoolID & nMask) == 0;
    case 2:
        *pnCoolID = (byType4 != 1) ? 0x40 : 0x100;
        return (*pnCoolID & nMask) == 0;
    case 13:
    {
        if (byType4 != 13)
            return FALSE;
        RefObjItem* pRef = static_cast<RefObjItem*>(pItem->m_pRecord->m_pRefObj);
        if (pRef && pRef->Params[0].Param != 0)
            return FALSE;
        return (*pnCoolID & nMask) == 0;
    }
    default:
        return FALSE;
    }
}

// ---------------------------------------------------------------------------------------------
// The world context controller and the ticks

// sub_4EB590
int GObjPC_CallController8(CGObjPC* pPC, int nValue)
{
    void* pController = pPC->m_WorldContext.m_pController;
    if (!pController)
    {
        BSAssertFail();
        return 0;
    }
    return WorldContextController_Slot8(pController, pPC, nValue);
}

// CGObjPC::vf414 (0x4EB670): controller slot 4.
int CGObjPC::vf414(DWORD dwArg1, DWORD dwArg2)
{
    void* pController = m_WorldContext.m_pController;
    if (!pController)
    {
        BSAssertFail();
        return 0;
    }
    return WorldContextController_Slot4(pController, this, dwArg1, dwArg2);
}

// CGObjPC::vf364 (0x4EB780): controller slot 11.
void CGObjPC::OnTick1s()
{
    void* pController = m_WorldContext.m_pController;
    if (!pController)
    {
        BSAssertFail();
        return;
    }
    WorldContextController_Slot11(pController, this);
}

// CGObjPC::vf365 (0x4EB7A0): sub_4F1550; the controller is only asserted.
void CGObjPC::OnTick10s()
{
    GObjPC_CheckAvatarRentalItems(this);
    if (!m_WorldContext.m_pController)
        BSAssertFail();
}

// CGObjPC::vf366 (0x4EB7C0): the training camp jobs, the rent items of both inventories, the
// open market goods of the ended services (time(0) is called, its value unused), then
// controller slot 12.
void CGObjPC::OnTick60s()
{
    GObjPC_NotifyTrainingCampExpBuff(this, 0);
    GObjPC_NotifyTrainingCampBuffs(this, 0);
    GStorage_UpdateRentItemInEquipSlot(&m_Inventory);
    GStorage_UpdateRentItemInEquipSlot(&m_AvatarInventory);
    time(NULL);
    if (!g_pOpenMarketMgr)
        BSAssertFail();
    COpenMarketMgr::UpdateOpenMarketGoods(0, GetJID());
    void* pController = m_WorldContext.m_pController;
    if (!pController)
    {
        BSAssertFail();
        return;
    }
    WorldContextController_Slot12(pController, this);
}

// CGObjPC::vf367 (0x4EB850)
void CGObjPC::OnTick600s()
{
    GObjPC_SendLocalTime(this);
}

// ---------------------------------------------------------------------------------------------
// Region, kills, queries

// CGObjPC::vf220 (0x4EB220): a player of job state 2 with a cart may not leave a region whose
// info (+0x10) has byte 2 set for one without it (0x300C error 0x0C01, 0).
int CGObjPC::CanChangeRegion(DWORD dwArg1, DWORD dwArg2)
{
    BYTE* pNew = (BYTE*)dwArg2;
    if (!pNew)
        return 0;
    BYTE* pOld = (BYTE*)dwArg1;
    if (pOld && IHaveCart() && GetJobState() == 2 && (*(BYTE**)(pOld + 0x10))[2] &&
        !(*(BYTE**)(pNew + 0x10))[2])
    {
        CMsg* pMsg = AllocMsgForPeer(0x300C);
        WORD wError = 0x0C01;
        *pMsg << wError;
        SendMsgToPeer(pMsg);
        return 0;
    }
    return 1;
}

// CGObjPC::vf421 (0x4EAC40): the experience (sign-extended, no skill experience) of a killed
// player for its game ID, then the COS of the player share the kill. Returns what is left in
// eax.
int CGObjPC::vf421(DWORD dwArg1, DWORD dwArg2)
{
    CGObjChar* pKilled = (CGObjChar*)dwArg1;
    if (!pKilled || !pKilled->IsPC())
        return 0;
    __int64 nExp = (int)dwArg2;
    OffsetExpPoint((int)pKilled->m_dwGameID, (DWORD)nExp, (int)(nExp >> 32), 0, 0, 0);
    m_COSManager.ShareGoldExp(pKilled);
    return 0;
}

// CGObjPC::vf373 (0x4E9440): the job (asserted) gets the player (slot 11), then the result.
void CGObjPC::OnAsyncQueryResult(DWORD dwArg1, DWORD dwArg2)
{
    AQ_Base* pJob = (AQ_Base*)dwArg1;
    if (!pJob)
        BSAssertFail();
    pJob->SetPlayer(this);
    if (dwArg2 == 1)
        GObjPC_OnQuerySucceeded(this, pJob);
    else
        GObjPC_OnQueryFailed(pJob, this);
}
