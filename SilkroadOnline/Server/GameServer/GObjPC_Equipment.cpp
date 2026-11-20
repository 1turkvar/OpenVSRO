#include "GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/GCharAutoCommandActor.h"
#include "GameServer/GItem.h"
#include "GameServer/GItemEquip.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GStorageOP.h"
#include "GameServer/PotionRecovery.h"
#include "GameServer/StorageUpdate.h"
#include "GameServer/GObjPC_Calls.h"

// GObjPC_Equipment.cpp: the weapon, the ammunition and the armor of a player (0x4EBE30 ..
// 0x4EC600, 0x4EEF20, 0x4EF000, 0x4EF3B0 .. 0x4EF450). Inventory slot 6 is the weapon, slot 7
// the shield or the ammunition, slots 0 .. 5 the armor.

namespace
{

const int PC_SLOT_WEAPON = 6;
const int PC_SLOT_SECOND = 7;

// dword_C63F44: the inventory slot of each equipment kind of slot 400 (kind 0 is 0x80000000,
// no slot).
const DWORD s_adwEquipKindSlot[7] = { 0x80000000, 0, 2, 1, 4, 3, 5 };

// slot 372 / 399 / 400: the item of the slot is missing or not broken.
inline BOOL PC_IsSlotUsable(CGObjPC* pPC, int nSlot)
{
    CGItem* pItem = pPC->m_Inventory.GetItem(nSlot);
    if (!pItem)
        return TRUE;
    return static_cast<CGItemEquip*>(pItem)->m_bBroken == 0;
}

// The parameter of the character truncated to an int (fistp with the rounding control set to
// truncation), as a WORD / as the low DWORD of the 64-bit conversion.
inline WORD Param_ToWord(CGObjPC* pPC, WORD wID)
{
    return (WORD)(int)pPC->m_Param.GetValue(wID);
}
inline DWORD Param_ToDword64(CGObjPC* pPC, WORD wID)
{
    return (DWORD)(__int64)pPC->m_Param.GetValue(wID);
}

} // namespace

// sub_4EC220 (player in eax; CheckSkillPreEngageCondition_2, sub_5857B0): the ammunition of
// slot 7, NULL when the item there is no bullet.
CGItem* GObjPC_GetAmmo(CGObjPC* pPC)
{
    CGItem* pItem = pPC->m_Inventory.GetItem(PC_SLOT_SECOND);
    if (!pItem)
        return NULL;
    return pItem->IsBullet() ? pItem : NULL;
}

// sub_4EC250 (player in eax; CGObjPC::vf371, CheckSkillPreEngageCondition_2, sub_5857B0): the
// count of the ammunition, -1 without one (asserted for an item that is no bullet).
int GObjPC_GetAmmoCount(CGObjPC* pPC)
{
    CGItem* pItem = pPC->m_Inventory.GetItem(PC_SLOT_SECOND);
    if (!pItem)
        return -1;
    if (!pItem->IsBullet())
    {
        BSAssertFail();
        return -1;
    }
    return pItem->GetStockCount();
}

// sub_4EC340 (ammunition in ecx, player pushed; AutoReloadMagazine): the next stack of the same
// TypeID from slot 13 on is moved to slot 7 (operation 0 as a request of the player, slot 386);
// without one the empty ammunition is deleted (DelItem_EXT), the player disconnected when that
// fails. 1 on success.
int GObjPC_ReloadAmmo(CGItem* pAmmo, CGObjPC* pPC)
{
    if (!pAmmo || pAmmo->IsBullet() != 1)
        BSAssertFail();
    int nEnd = pPC->m_Inventory.m_nSize;
    BYTE bySlot = 0xFF;
    WORD wTypeID;
    CGItem* pNext = GStorage_FindItemHasSameTID(&pPC->m_Inventory, TRUE, 13, nEnd,
                                                *GObj_GetTID(pAmmo, &wTypeID), &bySlot);
    if (pNext && bySlot != 0xFF)
    {
        STORAGE_UPDATE update;
        update.m_bySrcSlot = bySlot;
        update.m_byOperation = 0;
        update.m_bySlot = PC_SLOT_SECOND;
        update.m_wCount = (WORD)pNext->GetStockCount();
        CMsg msg;
        msg.Reset(0);
        StorageUpdate_WriteRequest(&msg, &update, 0);
        pPC->StorageOperation((DWORD)&msg);
        return 1;
    }

    WORD wResult = 1;
    if (pPC->DelItem_EXT(0, PC_SLOT_SECOND, (DWORD)-1, (DWORD)&wResult, 2, 0))
        return 1;
    LogPrintf(0x1000000, "::AutoReloadMagazine() call DelItem_EXT() returned fail!!.");
    GObjPC_Disconnect(pPC, 4);
    return 0;
}

// AutoReloadMagazine (0x4EC290, player in ebx, used count pushed; sub_5857B0): the ammunition
// loses nUsed (the count stays at least 0); an empty one is reloaded, the player disconnected
// when that fails. 0 without ammunition (asserted) or on that failure.
int GObjPC_AutoReloadMagazine(CGObjPC* pPC, int nUsed)
{
    CGItem* pAmmo = pPC->m_Inventory.GetItem(PC_SLOT_SECOND);
    if (!pAmmo || !pAmmo->IsBullet())
    {
        BSAssertFail();
        return 0;
    }
    if (pAmmo->GetStockCount() <= 0)
        BSAssertFail();
    int nCount = pAmmo->GetStockCount() - nUsed;
    if (nCount < 0)
        nCount = 0;
    pAmmo->SetStockCount(nCount);
    if (nCount > 0 || GObjPC_ReloadAmmo(pAmmo, pPC))
        return 1;
    LogPrintf(0x1000000, "AutoReloadMagazine() failed!! on ::ConsumeAmmo() UserLogOut!");
    GObjPC_Disconnect(pPC, 4);
    return 0;
}

// 334 (0x4EBE30): 0x303D with the attack and defense values of the parameters; the weapon's
// mastery skill level scales parameters 13 / 14 by 1 + level / 100. The parameters 5, 6, 11 and
// 9 are read before the message is tested.
void CGObjPC::SendCharStats()
{
    CMsg* pMsg = AllocMsgForPeer(0x303D);
    float fParam13 = m_Param.GetValue(13);
    float fParam14 = m_Param.GetValue(14);
    CGItem* pWeapon = m_Inventory.GetItem(PC_SLOT_WEAPON);
    if (pWeapon)
    {
        WORD wTypeID;
        GObj_GetTID(pWeapon, &wTypeID);
        DWORD dwSkillID = SkillBlock_GetWeaponSkillID(&m_SkillBlock, wTypeID);
        const CSkillData* pSkill = SkillBlock_GetUsableSkill(&m_SkillBlock, dwSkillID);
        if (pSkill)
        {
            int nLevel = SkillData_GetMasteryLevel(pSkill, &m_SkillBlock);
            double dFactor = (double)nLevel / 100.0 + 1.0;
            fParam13 = (float)(fParam13 * dFactor);
            fParam14 = (float)(dFactor * fParam14);
        }
    }
    WORD wParam5 = Param_ToWord(this, 5);
    WORD wParam6 = Param_ToWord(this, 6);
    WORD wParam11 = Param_ToWord(this, 11);
    WORD wParam9 = Param_ToWord(this, 9);
    if (!pMsg)
        return;
    WORD wParam2 = Param_ToWord(this, 2);
    WORD wParam1 = Param_ToWord(this, 1);
    DWORD dwParam4 = Param_ToDword64(this, 4);
    DWORD dwParam3 = Param_ToDword64(this, 3);
    DWORD dwParam16 = Param_ToDword64(this, 16);
    DWORD dwParam15 = Param_ToDword64(this, 15);
    DWORD dwParam14 = (DWORD)(__int64)fParam14;
    DWORD dwParam13 = (DWORD)(__int64)fParam13;

    pMsg->WriteBytes(&dwParam13, 4);
    pMsg->WriteBytes(&dwParam14, 4);
    pMsg->WriteBytes(&dwParam15, 4);
    pMsg->WriteBytes(&dwParam16, 4);
    pMsg->WriteBytes(&wParam5, 2);
    pMsg->WriteBytes(&wParam6, 2);
    pMsg->WriteBytes(&wParam11, 2);
    pMsg->WriteBytes(&wParam9, 2);
    pMsg->WriteBytes(&dwParam3, 4);
    pMsg->WriteBytes(&dwParam4, 4);
    pMsg->WriteBytes(&wParam1, 2);
    pMsg->WriteBytes(&wParam2, 2);
    SendMsgToPeer(pMsg);
}

// 371 (0x4EC510): 1 unless the weapon (asserted to be a 3-1-2-6 item) is of kind 6 (bits 11 ..
// 15) and there is no ammunition.
int CGObjPC::HasAmmo()
{
    CGItem* pWeapon = m_Inventory.GetItem(PC_SLOT_WEAPON);
    if (!pWeapon)
        return 1;
    WORD wTypeID;
    WORD w = *GObj_GetTID(pWeapon, &wTypeID);
    if ((w & 2) || (w & 0x1C) != 0x0C || (w & 0x60) != 0x20 || (w & 0x780) != 0x300)
        BSAssertFail();
    if ((*GObj_GetTID(pWeapon, &wTypeID) & 0xF800) != 0x3000)
        return 1;
    return GObjPC_GetAmmoCount(this) != -1 ? 1 : 0;
}

// 372 (0x4EC5A0): the weapon is missing or not broken.
int CGObjPC::vf372()
{
    return PC_IsSlotUsable(this, PC_SLOT_WEAPON);
}

// 399 (0x4EC5D0): the item of slot 7 is missing or not broken.
int CGObjPC::vf399()
{
    return PC_IsSlotUsable(this, PC_SLOT_SECOND);
}

// 400 (0x4EC600): the same for the slot of an equipment kind; 0 for a kind above 6 (a negative
// kind reads before the table, as the original).
int CGObjPC::vf400(DWORD dwArg1)
{
    if ((int)dwArg1 > 6)
        return 0;
    return PC_IsSlotUsable(this, (int)s_adwEquipKindSlot[(int)dwArg1]);
}

// 146 (0x4EEF20): the armor type (TypeID bits 7 .. 10) of the first item before slot 6, or with
// a vector of end slots the first item before the last of them (every entry is looked up, the
// last result counts). 0 without an item.
BYTE CGObjPC::GetCurArmorType(DWORD dwArg1)
{
    const std::vector<DWORD>* pvecEnd = (const std::vector<DWORD>*)dwArg1;
    BYTE bySlot = 0xFF;
    CGItem* pItem = NULL;
    if (!pvecEnd)
    {
        pItem = GStorage_GetFirstItem(&m_Inventory, PC_SLOT_WEAPON, &bySlot);
    }
    else
    {
        if (!pvecEnd->size())
            return 0;
        for (unsigned int i = 0; i < pvecEnd->size(); ++i)
            pItem = GStorage_GetFirstItem(&m_Inventory, (int)(*pvecEnd)[i], &bySlot);
    }
    if (!pItem)
        return 0;
    WORD wTypeID;
    return (BYTE)((*GObj_GetTID(pItem, &wTypeID) >> 7) & 0x0F);
}

// 154 (0x4EF000): bits 7 .. 10 and 11 .. 15 of the TypeID of the weapon (sub_4EAD40).
BOOL CGObjPC::GetEquipedWeaponType(DWORD dwArg1, DWORD dwArg2)
{
    WORD wTypeID;
    GObjChar_GetWeaponTypeID(&wTypeID, this);
    DWORD dwTypeID = wTypeID;
    *(DWORD*)dwArg1 = (dwTypeID >> 7) & 0x0F;
    *(DWORD*)dwArg2 = dwTypeID >> 11;
    return (BOOL)(dwTypeID >> 11);
}

// sub_4EF3B0 (player in eax, out pushed; RemoveParamKeeperItemEntry, _2): the armor type of the
// set when the six armor slots hold armor of one type (asserted when none was found); FALSE
// otherwise.
BOOL GObjPC_GetEquipSetType(CGObjPC* pPC, BYTE* pbyType)
{
    BYTE byType = 0xFF;
    for (int i = 0; i < 6; ++i)
    {
        CGItem* pItem = pPC->m_Inventory.GetItem(i);
        if (!pItem || !pItem->IsArmor())
            return FALSE;
        WORD wTypeID;
        BYTE byItemType = (BYTE)((*GObj_GetTID(pItem, &wTypeID) >> 7) & 0x0F);
        if (!i)
            byType = byItemType;
        else if (byType != byItemType)
            return FALSE;
    }
    if (byType == 0xFF)
        BSAssertFail();
    *pbyType = byType;
    return TRUE;
}

// sub_4EF450 (HP in ecx, MP in eax, flag in edx, player pushed; CGItemExpendable::vf308): the
// potion recovery +0x1D58.
void GObjPC_AddPotionRecovery(CGObjPC* pPC, int nHP, int nMP, BOOL bOverTime)
{
    reinterpret_cast<CPotionRecovery*>(pPC->m_alst1D58)->Add(bOverTime, nHP, nMP);
}
