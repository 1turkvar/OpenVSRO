#include "SR_GameServer/Quest/QTUTORIAL2_CH_5.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include "SR_GameServer/GObj.h"

// QTUTORIAL2_CH_5.cpp: the quest objects of this .obj.

// sub_881620 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_CH_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_CH_5, g_QTUTORIAL2_CH_5, "QTUTORIAL2_CH_5")

// sub_8821A0 (player in esi): eax is the AddItem_EXT result.
int QTutorial2_GiveWeapon(IGObj* pPlayer)
{
    DWORD dwWeapon = 0;
    DWORD dwType = 0;
    DWORD dwResult = 0;
    pPlayer->GetEquipedWeaponType((DWORD)(DWORD_PTR)&dwWeapon, (DWORD)(DWORD_PTR)&dwType);
    const char* pszWeapon;
    switch (dwType)
    {
    case 3:
        pszWeapon = "ITEM_CH_BLADE_01_C";
        break;
    case 4:
        pszWeapon = "ITEM_CH_SPEAR_01_C";
        break;
    case 5:
        pszWeapon = "ITEM_CH_TBLADE_01_C";
        break;
    case 6:
        pszWeapon = "ITEM_CH_BOW_01_C";
        break;
    default:
        pszWeapon = "ITEM_CH_SWORD_01_C";
        break;
    }
    return pPlayer->AddItem_EXT(0, pszWeapon, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
}
