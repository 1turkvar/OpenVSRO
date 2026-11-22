#include "SR_GameServer/GObjPC.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/GParamKeeper.h"
#include "SR_GameServer/GStorageOPPool.h"

// GObjPC_Equip.cpp: the stats of an item a player puts on (sub_4E3760) and takes off
// (RemoveParamKeeperItemEntry_2): the parameters of the item, the base values of the weapon /
// armour parameters, the speed of an equip set and the ranges of the command actor.

// The resistance rates of GObjPC_Params.cpp (0xC640D0); the armour code reads them from 0xC640C8,
// one pair before, by the TypeID group (TID >> 11, from 1).
extern float g_afPCResistRate[6][2];

// sub_4E3760 (item in eax, owner pushed; the inventory operations slot 31, CGObjPC::vf312,
// CGItemEquip::DetachAbilityByItemOptLevel): an equipment item the player may wear (a devil
// spirit also needs the plus bonus 1) puts its stats and the abilities 1 / 2 / 3 onto him; a
// weapon refreshes the ranges, an armour the speed.
void GItem_4E3760(CGItem* pItem, CGObj* pOwner)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pOwner);
    if (!pItem)
        return;
    if (!pItem->IsEquip())
        return;
    WORD wResult;
    if (!GItem_CheckReqLevel(pItem, pPC, &wResult))
        return;
    CGItemEquip* pEquip = static_cast<CGItemEquip*>(pItem);
    if (pItem->IsDevilSpirit() == 1)
    {
        wResult = 2;
        GItemEquip_AttachOptLevelBonus(pEquip, &wResult);
        if (wResult != 1)
            return;
    }
    if (!RemoveParamKeeperItemEntry(pEquip, pPC))
        return;
    if (GItemEquip_ApplyItemAbility(pEquip, pPC, 1, 0) != 1)
        return;
    if (GItemEquip_ApplyItemAbility(pEquip, pPC, 2, 0) != 1)
        return;
    if (GItemEquip_ApplyItemAbility(pEquip, pPC, 3, 1) != 1)
        return;
    if (pItem->IsWeapon())
        pPC->m_AutoCommandActor.RefreshRange();
    else if (pItem->IsArmor())
        pPC->UpdateSpeed();
}

// RemoveParamKeeperItemEntry_2 (0x4E3860; item in eax, owner and mode pushed): the parameters of
// the item (and of its set) leave the player (mode 1 without the notice) and the skill block; a
// weapon resets the base values 33 .. 37 and the ranges, an armour its element pair (by the
// TypeID group), the speed of the equip set (23 / 24, 141: 1 / 9 20 / 80, 2 / 10 10 / 90, 3 / 11
// and none 0 / 100; another type is asserted and logged) and calls slot 314; a shield clears
// 58 / 59.
void RemoveParamKeeperItemEntry_2(CGItem* pItem, CGObj* pOwner, int nMode)
{
    CGObjPC* pPC = static_cast<CGObjPC*>(pOwner);
    if (!pItem->IsEquip())
        BSAssertFail();
    CParamKeeper* pParam = &pPC->m_Param;
    if ((char)nMode == 1)
        pParam->RemoveFromAll((DWORD)pItem);
    else
        pParam->RemoveFromAllAndNotify((DWORD)pItem);
    CGCharSkillBlock* pSkillBlock = &pPC->m_SkillBlock;
    pSkillBlock->RemoveItemResists(pItem);
    if (pItem->IsSetItem())
    {
        DWORD dwSet = *(const DWORD*)((const BYTE*)pItem->m_pRecord->m_pRefObj + 0x1AC);
        pParam->RemoveFromAllAndNotify(dwSet);
        pSkillBlock->RemoveItemResists((CGItem*)dwSet);
    }

    if (pItem->IsWeapon() == 1)
    {
        pParam->Set(33, 0, 0, 15.0f);
        pParam->Set(34, 0, 0, 30.599998f);
        // BUG(GS-674): 36 / 35 get 49.0 / 34.2 here, but 34.2 / 49.0 in slot 346.
        pParam->Set(36, 0, 0, 49.0f);
        pParam->Set(35, 0, 0, 34.2f);
        pParam->Set(37, 0, 0, 54.8f);
        pPC->m_AutoCommandActor.RefreshRange();
        return;
    }

    if (pItem->IsArmor() == 1)
    {
        const float* pafRate = &g_afPCResistRate[0][0] - 2;     // 0xC640C8
        WORD wTypeID;
        WORD wTypeID2;
        const WORD* pwType = pItem->GetTID(&wTypeID);
        WORD wID = (WORD)((*pItem->GetTID(&wTypeID2) >> 11) + 37);
        pParam->Set(wID, 0, 0, (float)(pafRate[2 * (*pwType >> 11)] * 100.0));
        pwType = pItem->GetTID(&wTypeID2);
        wID = (WORD)((*pItem->GetTID(&wTypeID) >> 11) + 43);
        pParam->Set(wID, 0, 0, (float)(pafRate[2 * (*pwType >> 11) + 1] * 100.0));

        BYTE byType = 0;
        float fSpeed = 0.0f;
        float fValue = 100.0f;
        if (GObjPC_GetEquipSetType(pPC, &byType))
        {
            switch (byType)
            {
            case 3:
            case 0x0B:
                break;
            case 2:
            case 0x0A:
                fSpeed = 10.0f;
                fValue = 90.0f;
                break;
            case 1:
            case 9:
                fSpeed = 20.0f;
                fValue = 80.0f;
                break;
            default:
                BSAssertFail();
                LogPrintf(0x2000000,
                          "RemoveParamKeeperItemEntry() - What the hell this equip set type? -_-; "
                          "(btType: %d)",
                          byType);
                break;
            }
        }
        pParam->Set(23, 2, 0, fSpeed);
        pParam->Set(24, 2, 0, fSpeed);
        pParam->Set(141, 0, 0, fValue);
        pPC->UpdateSpeed();
        return;
    }

    if (pItem->IsShield() == 1)
    {
        pParam->Set(58, 0, 0, 0.0f);
        pParam->Set(59, 0, 0, 0.0f);
    }
}
