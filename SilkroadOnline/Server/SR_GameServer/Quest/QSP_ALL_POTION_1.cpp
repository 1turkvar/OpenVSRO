#include "SR_GameServer/Quest/QSP_ALL_POTION_1.h"

#include <string.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/NormalEvent.h"    // g_pEventGameServer
#include "SR_GameServer/Quest/QEV_WINTER_EVENT_2009.h"  // sQuestReward (Slot04, C140)

// QSP_ALL_POTION_1.cpp: the quest object of QSP_ALL_POTION_1 (0x88B0C0 .. 0x88CBF0).

using namespace QuestScript;

namespace
{

const char* const s_pszItem02 = "ITEM_QSP_ALL_POTION_1_02";

// The talk texts of every merchant (slot 17 writes them one by one).
const char* const s_aapszTalk[QSP_POTION_NPC_COUNT][6] =
{
    { "SN_TALK_QSP_ALL_POTION_1_01", "SN_TALK_QSP_ALL_POTION_1_02", "SN_TALK_QSP_ALL_POTION_1_03",
      "SN_TALK_QSP_ALL_POTION_1_04", "SN_TALK_QSP_ALL_POTION_1_05", "SN_TALK_QSP_ALL_POTION_1_23" },
    { "SN_TALK_QSP_ALL_POTION_1_01", "SN_TALK_QSP_ALL_POTION_1_02", "SN_TALK_QSP_ALL_POTION_1_03",
      "SN_TALK_QSP_ALL_POTION_1_04", "SN_TALK_QSP_ALL_POTION_1_05", "SN_TALK_QSP_ALL_POTION_1_23" },
    { "SN_TALK_QSP_ALL_POTION_1_13", "SN_TALK_QSP_ALL_POTION_1_14", "SN_TALK_QSP_ALL_POTION_1_15",
      "SN_TALK_QSP_ALL_POTION_1_16", "SN_TALK_QSP_ALL_POTION_1_17", "SN_TALK_QSP_ALL_POTION_1_24" },
    { "SN_TALK_QSP_ALL_POTION_1_18", "SN_TALK_QSP_ALL_POTION_1_19", "SN_TALK_QSP_ALL_POTION_1_20",
      "SN_TALK_QSP_ALL_POTION_1_21", "SN_TALK_QSP_ALL_POTION_1_22", "SN_TALK_QSP_ALL_POTION_1_25" },
    { "SN_TALK_QSP_ALL_POTION_1_18", "SN_TALK_QSP_ALL_POTION_1_19", "SN_TALK_QSP_ALL_POTION_1_20",
      "SN_TALK_QSP_ALL_POTION_1_21", "SN_TALK_QSP_ALL_POTION_1_22", "SN_TALK_QSP_ALL_POTION_1_25" },
};

// The player handlers of the events 4, 9 and 21.
void RegisterPlayerHandlers(IGObj* pObj, DWORD dwQuestID, sQuestPlayerHandlers* pHandlers)
{
    pHandlers->m_dwEvent04 = (DWORD)(DWORD_PTR)pObj->RegisterEventHandler(1, dwQuestID, 4);
    pHandlers->m_dwEvent09 = (DWORD)(DWORD_PTR)pObj->RegisterEventHandler(1, dwQuestID, 9);
    pHandlers->m_dwEvent21 = (DWORD)(DWORD_PTR)pObj->RegisterEventHandler(1, dwQuestID, 21);
}

void UnregisterPlayerHandlers(IGObj* pObj, DWORD dwQuestID)
{
    sQuestPlayerHandlers* pHandlers = GetPlayerHandlers(pObj, dwQuestID);
    pObj->UnregisterEventHandler(pHandlers->m_dwEvent04);
    pObj->UnregisterEventHandler(pHandlers->m_dwEvent09);
    pObj->UnregisterEventHandler(pHandlers->m_dwEvent21);
}

}  // namespace

// 0xC805D4
const char* const g_apszQSPPotionNPC[QSP_POTION_NPC_COUNT] =
{
    "NPC_CH_POTION", "NPC_WC_POTION", "NPC_KT_POTION", "NPC_EU_POTION", "NPC_CA_POTION"
};

// sub_88B180 (chunk 98)
CQSP_ALL_POTION_1 g_QSP_ALL_POTION_1("QSP_ALL_POTION_1");

CQSP_ALL_POTION_1::CQSP_ALL_POTION_1(const char* pszCodeName)
    : CQuestBase(pszCodeName)
{
    m_pReward = new sQuestReward;
}

// vf03
int CQSP_ALL_POTION_1::OnAccepted(CGObjPC* pPC)
{
    IGObj* pObj = pPC;
    BYTE byStatus = pObj->GetQuestStatus(m_dwID);
    if (byStatus != 1)
        return byStatus;
    int nData = pObj->GetQuestData(m_dwID);
    if (!nData)
        return 0;
    RegisterPlayerHandlers(pObj, m_dwID, GetPlayerHandlers(pObj, m_dwID));
    return UpdateContents(pObj, 0);
}

// vf17: the talk tables are written before the flags; the first two handlers of a merchant are
// zeroed before its lookup (the third is not).
int CQSP_ALL_POTION_1::Slot17()
{
    DWORD dwID = g_pEventGameServer->GetQuestIDByCodeName(m_strCodeName.c_str());
    m_dwID = dwID;
    if (!dwID)
        return 0;
    memcpy(m_aapszTalk, s_aapszTalk, sizeof(m_aapszTalk));
    m_by2D = 1;
    m_byGlobalEvent = 1;
    for (int i = 0; i < QSP_POTION_NPC_COUNT; ++i)
    {
        CGObjChar* pChar = g_pEventGameServer->FindNPCByCodeName(g_apszQSPPotionNPC[i]);
        m_apNPC[i] = pChar;
        DWORD* pHandler = m_aadwHandler[i];
        pHandler[0] = 0;
        pHandler[1] = 0;
        if (!pChar)
            continue;
        IGObj* pNPC = pChar;
        pHandler[0] = (DWORD)(DWORD_PTR)pNPC->RegisterEventHandler(1, m_dwID, 18);
        pHandler[1] = (DWORD)(DWORD_PTR)pNPC->RegisterEventHandler(1, m_dwID, 1);
        pHandler[2] = (DWORD)(DWORD_PTR)pNPC->RegisterEventHandler(1, m_dwID, 11);
        RegisterAtNPC(g_apszQSPPotionNPC[i]);
    }
    return LoadReward(m_dwID, this) != 0;
}

// vf20
void CQSP_ALL_POTION_1::SendNpcIDs(IGObj* pObj)
{
    QuestScript::SendNpcIDs(pObj, m_dwID, m_vecNPCName);
}

// vf21 (0x88B490)
int CQSP_ALL_POTION_1::RegisterAtNPC(const char* pszCodeName)
{
    return RegisterAtRefObj(pszCodeName);
}

// sub_88B230
DWORD CQSP_ALL_POTION_1::GetTalkHandler(IGObj* pNPC)
{
    for (int i = 0; i < QSP_POTION_NPC_COUNT; ++i)
    {
        if ((IGObj*)m_apNPC[i] == pNPC)
            return m_aadwHandler[i][1];
    }
    BSAssertFail();
    return 0;
}

// sub_88B260
const char* CQSP_ALL_POTION_1::GetTalkText(IGObj* pNPC, int nIndex)
{
    for (int i = 0; i < QSP_POTION_NPC_COUNT; ++i)
    {
        if ((IGObj*)m_apNPC[i] == pNPC)
            return m_aapszTalk[i][nIndex];
    }
    BSAssertFail();
    return NULL;
}

// sub_88C1A0: the quest data is fetched and not used.
int CQSP_ALL_POTION_1::StartQuest(IGObj* pPlayer)
{
    pPlayer->GetQuestData(m_dwID);
    sQuestPlayerHandlers* pHandlers = GetPlayerHandlers(pPlayer, m_dwID);
    pPlayer->UpdateQuestStatus(m_dwID, 1, 0, 1);
    RegisterPlayerHandlers(pPlayer, m_dwID, pHandlers);
    UpdateContents(pPlayer, 1);
    pPlayer->UpdateQuestStartDataAll(m_dwID);
    pPlayer->SaveQuestNow(m_dwID);
    g_pEventGameServer->LogChar(pPlayer, 200, m_dwID, 0, 0);
    return 0;   // eax: LogChar's (void)
}

// sub_88C270
int CQSP_ALL_POTION_1::CloseQuest(IGObj* pPlayer)
{
    UnregisterPlayerHandlers(pPlayer, m_dwID);
    WORD wCount = pPlayer->GetQuestAchievementCount(m_dwID);
    g_pEventGameServer->LogChar(pPlayer, 201, m_dwID, wCount, 0);
    return pPlayer->UpdateQuestStatus(m_dwID, 4, 1, 1);
}

// sub_88C300: the dropped quest gets status 4 (not 6). A failed deletion returns
// BSAssertFail's eax.
int CQSP_ALL_POTION_1::DropQuest(IGObj* pPlayer)
{
    UnregisterPlayerHandlers(pPlayer, m_dwID);
    if (!DeleteAllItems(pPlayer, s_pszItem02))
        return 0;
    pPlayer->UpdateQuestStatus(m_dwID, 4, 1, 1);
    pPlayer->SaveQuestNow(m_dwID);
    g_pEventGameServer->LogChar(pPlayer, 202, m_dwID, 0, 0);
    return 0;   // eax: LogChar's (void)
}

// sub_88C430
int CQSP_ALL_POTION_1::UpdateContents(IGObj* pPlayer, DWORD dwArg)
{
    int nData = pPlayer->GetQuestData(m_dwID);
    if (!nData)
        return 0;
    BYTE byStatus = pPlayer->GetQuestStatus(m_dwID);
    if (byStatus != 1)
        return byStatus;
    int nCount = InquireItem(pPlayer, s_pszItem02, 2, (DWORD)-1);
    return pPlayer->UpdateQuestContentsString(m_dwID, 1, (DWORD)(DWORD_PTR)"SN_CON_QSP_ALL_POTION_1",
                                              1, (DWORD)nCount, 0, 0, 1, dwArg);
}

// sub_88C4A0
int CQSP_ALL_POTION_1::LoadReward(DWORD dwQuestID, CQSP_ALL_POTION_1* pQuest)
{
    return LoadRewardGroups(dwQuestID, pQuest->m_pReward);
}

// vf04 (0x88B630; C140 porter). The reward block deleted (sQuestReward's destructor sub_871CF0) and
// cleared. The binary returns nothing (0 here).
int CQSP_ALL_POTION_1::Slot04()
{
    if (m_pReward)
    {
        delete m_pReward;
        m_pReward = NULL;
    }
    return 0;
}
