#include "SR_GameServer/Quest/QTUTORIAL2_CH_3.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

#include <string.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GameServerExtern.h"        // Util_StrCmpNoCase
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/MissionBase.h"
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QEV_WINTER_EVENT_2009.h"  // sQuestReward
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // sQuestMenuContext

#include "SR_GameServer/Quest/QTutorial2Step3.inl"

// The texts of the quest (sQTutorial2Step3Text).
const sQTutorial2Step3Text CQTUTORIAL2_CH_3::s_Text =
{
    "QTUTORIAL2_CH_3",
    "QTUTORIAL2_CH_2",
    "QTUTORIAL2_CH_4",
    "ITEM_CH_NECKLACE_01_A",
    "SN_CON_QTUTORIAL2_CH_3",
    "NPC_CH_ACCESSORY",
    "NPC_CH_SOLDIER_SO1",
    "SN_NPC_CH_ACCESSORY_QS",
    "SN_NPC_CH_SOLDIER_SO1_QS",
    {
        NULL,
        "SN_TALK_QTUTORIAL2_CH_3_01",
        "SN_TALK_QTUTORIAL2_CH_3_02",
        "SN_TALK_QTUTORIAL2_CH_3_03",
        "SN_TALK_QTUTORIAL2_CH_3_04",
        NULL,
        "SN_TALK_QTUTORIAL2_CH_3_06",
        "SN_TALK_QTUTORIAL2_CH_3_07",
        "SN_TALK_QTUTORIAL2_CH_3_08",
        "SN_TALK_QTUTORIAL2_CH_3_09",
    },
    {
        NULL,
        "SN_TALK_QTUTORIAL2_CH_4_01",
        "SN_TALK_QTUTORIAL2_CH_4_02",
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
        "SN_TALK_QTUTORIAL2_CH_4_08",
        NULL,
        "SN_TALK_QTUTORIAL2_CH_4_10",
    },
    0,
};

// The slots of the template (QTutorial2Step3.inl) for this quest.
template class CQTutorial2Step3<CQTUTORIAL2_CH_3>;

// sub_87F200
BOOL CQTUTORIAL2_CH_3::GiveHelmet(DWORD* pdwResult, IGObj* pPlayer)
{
    BYTE byArmor = pPlayer->GetCurArmorType(0);
    const char* pszHelmet = NULL;
    if (pPlayer->GetGender())
    {
        if (pPlayer->GetGender() == 1)
        {
            if (byArmor == 1)
                pszHelmet = "ITEM_CH_M_CLOTHES_01_HA_A";
            else if (byArmor == 2)
                pszHelmet = "ITEM_CH_M_LIGHT_01_HA_A";
            else
                pszHelmet = "ITEM_CH_M_HEAVY_01_HA_A";
        }
    }
    else if (byArmor == 1)
    {
        pszHelmet = "ITEM_CH_W_CLOTHES_02_HA_A";
    }
    else if (byArmor == 2)
    {
        pszHelmet = "ITEM_CH_W_LIGHT_01_HA_A";
    }
    else
    {
        pszHelmet = "ITEM_CH_W_HEAVY_01_HA_A";
    }
    if (pszHelmet)
        pPlayer->AddItem_EXT(0, pszHelmet, 1, pdwResult, 0, 0, 0, 0, 0, 1, 0, 0);
    return (WORD)*pdwResult == 1;
}

// sub_87ECC0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_CH_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_CH_3, g_QTUTORIAL2_CH_3, "QTUTORIAL2_CH_3")

// sub_87F5D0 (C125; slot 70 of CQTUTORIAL2_CH_2 / CH_3 / EU_2 / EU_3): CBasicQuest::UpdateSpots
// with other in-progress marks: at the first NPC the progress mark (2), at the second one the
// reward mark (3) with a reward, else 2; no marks at the other NPCs. eax: the last call's (a
// running quest without NPC: GetQuestStatus's, here the status; the status 4 path without NPC
// or at the first NPC: that NPC).
int CBasicQuest::UpdateTutorialSpots(IGObj* pPlayer, IGObj* pNPC)
{
    if (!m_bReady)
        return 0;
    if (pPlayer->GetQuestStatus(m_dwID) == 4)
    {
        int nGrade = g_pEventGameServer->GetLevelGrade(pPlayer->GetLevel(),
                                                       (BYTE)m_pCondition->m_dwPartyLevel);
        if (!CanStart(pPlayer, pNPC, 1) || nGrade == 4)
            return pPlayer->UnregisterSpotByQuest(m_dwID);
        IGObj* pFirst = m_apNPC[0];
        if (pFirst && pFirst == pNPC)
        {
            DWORD dwKind = (int)pPlayer->GetLevel() >= (int)m_pCondition->m_dwPartyLevel ? 1 : 4;
            return pPlayer->RegisterSpot_Object(m_dwID, pFirst->GetGameID(), 1, dwKind, 1);
        }
        if (!pNPC || pFirst == pNPC)
            return (int)(DWORD_PTR)pFirst;
        if (!HasReward(pPlayer))
            return 0;
        return pPlayer->RegisterSpot_Object(m_dwID, pNPC->GetGameID(), 1, 3, 1);
    }
    BYTE byStatus = pPlayer->GetQuestStatus(m_dwID);
    if (byStatus != 1)
    {
        byStatus = pPlayer->GetQuestStatus(m_dwID);
        if (byStatus != 7)
            byStatus = pPlayer->GetQuestStatus(m_dwID);
    }
    if (byStatus == 1 || byStatus == 7 || byStatus == 8)
    {
        if (!pNPC)
            return byStatus;
        BOOL bReward = HasReward(pPlayer);
        if (!g_pEventGameServer->CompareText(pNPC->GetCodeName(), m_pNPCList->m_apszNPC[0]))
            return pPlayer->RegisterSpot_Object(m_dwID, pNPC->GetGameID(), 1, 2, 1);
        int nResult = g_pEventGameServer->CompareText(pNPC->GetCodeName(), m_pNPCList->m_apszNPC[1]);
        if (nResult)
            return nResult;
        return pPlayer->RegisterSpot_Object(m_dwID, pNPC->GetGameID(), 1, bReward ? 3 : 2, 1);
    }
    if (pPlayer->GetQuestStatus(m_dwID) == 6 && !m_bRetryAfterDrop)
    {
        pPlayer->UpdateQuestStatus(m_dwID, 4, 1, 1);
        pPlayer->SaveQuestNow(m_dwID);
        int nGrade = g_pEventGameServer->GetLevelGrade(pPlayer->GetLevel(),
                                                       (BYTE)m_pCondition->m_dwPartyLevel);
        if (CanStart(pPlayer, pNPC, 1) && nGrade != 4 && m_apNPC[0])
        {
            IGObj* pFirst = m_apNPC[0];
            DWORD dwKind = (int)pPlayer->GetLevel() >= (int)m_pCondition->m_dwPartyLevel ? 1 : 4;
            return pPlayer->RegisterSpot_Object(m_dwID, pFirst->GetGameID(), 1, dwKind, 1);
        }
    }
    return pPlayer->UnregisterSpotByQuest(m_dwID);
}
