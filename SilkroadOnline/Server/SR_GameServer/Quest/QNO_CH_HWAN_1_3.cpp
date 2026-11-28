#include "SR_GameServer/Quest/QNO_CH_HWAN_1_3.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include <string>

#include "SR_GameServer/GObj.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // sQuestMenuContext, QuestScript::InquireItem

// QNO_CH_HWAN_1_3.cpp: the quest objects of this .obj and the slots of CQNO_CH_HWAN_1_3 (C135).

// sub_8F3130 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_3, g_QNO_CH_HWAN_1_3, "QNO_CH_HWAN_1_3")

// vf55 (0x8F31A0). The stores in the binary's order; the gather mission (kind 1): the item
// from three monsters (50 % each), one needed, paid at the priest.
int CQNO_CH_HWAN_1_3::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_CH_HWAN_1_2"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 95;
    m_pCondition->m_nMinLevel = 95;
    m_pCondition->m_by1D = 1;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 2;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_SHAMAN";
    m_pNPCList->m_apszNPC[1] = "NPC_CH_PRIEST";
    m_vecNPC2.push_back(std::string("NPC_CH_PRIEST"));
    m_dw484 = 1;
    sQuestMission1* pGather = new sQuestMission1;
    pGather->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pGather->m_afDropRatio[0] = 50.0f;
    pGather->m_afDropRatio[1] = 50.0f;
    pGather->m_dw09 = QUEST_MISSION_GATHER_FROM_MONSTER;
    pGather->m_nItemNeed = 1;
    pGather->m_afDropRatio[2] = 50.0f;
    pGather->m_dw04 = m_dwID;
    pGather->m_by08 = 0;
    pGather->m_dwNPCCodeName = (DWORD)(DWORD_PTR)"NPC_CH_PRIEST";
    pGather->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_CH_HWAN_1_3";
    pGather->m_nMonsterCount = 3;
    pGather->m_adwMonster[0] = (DWORD)(DWORD_PTR)"MOB_TQ_TOMBSTONEGHOST_CLON2";
    pGather->m_adwMonster[1] = (DWORD)(DWORD_PTR)"MOB_TQ_TOMBSTONEGHOST_CLON";
    pGather->m_adwMonster[2] = (DWORD)(DWORD_PTR)"MOB_TQ_TOMBSTONEGHOST";
    pGather->m_byPayKind = 0;
    pGather->m_dwItemCodeName = (DWORD)(DWORD_PTR)"ITEM_QNO_CH_HWAN_1_3_01";
    m_vecMission.push_back(pGather);
    m_adwTalkMenuTitle[0] = (DWORD)(DWORD_PTR)"SN_NPC_CH_SHAMAN_QS";
    m_adwTalkMenuTitle[1] = (DWORD)(DWORD_PTR)"SN_NPC_CH_PRIEST_QS";
    m_pszTalkProgress = "SN_TALK_QNO_CH_HWAN_1_3_01";
    m_pszTalkAccept = "SN_TALK_QNO_CH_HWAN_1_3_02";
    m_pszTalkNoReward = "SN_TALK_QNO_CH_HWAN_1_3_03";
    m_pszTalkCannot = "SN_TALK_QNO_CH_HWAN_1_3_04";
    m_pszTalkReward = "SN_TALK_QNO_CH_HWAN_1_3_05";
    m_pszChatDeliver = "SN_TALK_QNO_CH_HWAN_1_3_06";
    m_pszChatComplete = "SN_TALK_QNO_CH_HWAN_1_3_07";
    return LoadReward(m_dwID, 0) != 0;
}

// vf22 (0x8F3460; from the asm; pNPC, event, kind, player). The quest data is read once
// (unused). Kind 0: status 4 the progress page 1 (two answers); running at NPC_CH_SHAMAN the
// "cannot" text (page 2), at another NPC holding the item with a reward the reward window
// (page 3, handler 1), else page 2 without a menu; status 2 the reward window. Kind 1: the
// spots. Kind 2, status 4: page 1 with the answer 5 gives the mission items (kinds 8: result 2
// ends), prepares the quest data, starts it with the accept text (saved when there is data)
// and sends the deliver text; another answer the no-reward text; page 2 closes and updates the
// spots. Kind 2 otherwise: page 2 closes (and the spots), page 3 pays (step 1, slot 65 with 1;
// the logs as in the item quests, BUG(GS-2464)); then the menu closes, COMMON_END after a pay
// (m_dw48C) and the spots. The binary returns void: eax is the last call's result here (the
// status / kind / page values it leaves otherwise; 0 when not ready).
int CQNO_CH_HWAN_1_3::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    if (!m_bReady)
        return 0;   // eax not set
    sQuestMenuContext* pContext = QuestScript::GetMenuContext(pPlayer);
    pPlayer->GetQuestData(m_dwID);
    if (nKind == 0)
    {
        if (pPlayer->GetQuestStatus(m_dwID) == 4)
        {
            pContext->m_dwPage = 1;
            return pPlayer->ShowMenu(m_dwID, 4, (DWORD)(DWORD_PTR)m_pszTalkProgress,
                                     (DWORD)(DWORD_PTR)&m_apszAnswer[1], 2, m_adwNPCHandler01[0], 0, 0);
        }
        if (pPlayer->GetQuestStatus(m_dwID) == 1 || pPlayer->GetQuestStatus(m_dwID) == 7 ||
            pPlayer->GetQuestStatus(m_dwID) == 8)
        {
            if (!g_pEventGameServer->CompareText("NPC_CH_SHAMAN", pNPC->GetCodeName()))
            {
                pContext->m_dwPage = 2;
                return pPlayer->ShowMenu(m_dwID, 4, (DWORD)(DWORD_PTR)m_pszTalkCannot,
                                         (DWORD)(DWORD_PTR)&m_apszAnswer[0], 1, m_adwNPCHandler01[0],
                                         0, 0);
            }
            if ((unsigned int)QuestScript::InquireItem(pPlayer, "ITEM_QNO_CH_HWAN_1_3_01", 2,
                                                       (DWORD)-1) < 1 ||
                !HasReward(pPlayer))
            {
                pContext->m_dwPage = 2;
                return 0;   // eax: InquireSameItem's / HasReward's 0
            }
        }
        else if (pPlayer->GetQuestStatus(m_dwID) != 2)
        {
            return 0;       // eax: the status
        }
        pContext->m_dwPage = 3;
        return pPlayer->ShowRewardWindow(m_dwID, 4, (DWORD)(DWORD_PTR)m_pszTalkReward,
                                         m_adwNPCHandler01[1]);
    }
    if (nKind == 1)
        return UpdateSpots(pPlayer, pNPC);
    if (nKind != 2)
        return 0;           // eax: nKind - 2
    if (pPlayer->GetQuestStatus(m_dwID) == 4)
    {
        if (pContext->m_dwPage == 1)
        {
            int nAnswer = (int)pContext->m_dwResponse - 5;
            pContext->m_dwPage = 2;
            if (nAnswer)
                return pPlayer->ShowMenu(m_dwID, 4, (DWORD)(DWORD_PTR)m_pszTalkNoReward,
                                         (DWORD)(DWORD_PTR)&m_apszAnswer[0], 1, m_adwNPCHandler01[0],
                                         0, 0);
            BYTE byKinds = GetMissionKinds(pPlayer);
            if ((byKinds & 8) &&
                GiveMissionItems(pPlayer, (IGObj*)(DWORD_PTR)m_adwNPCHandler01[0], byKinds) == 2)
                return 2;   // eax: the result
            if (pPlayer->PrepareQuestData(m_dwID, 0, 0) == 1)
            {
                StartQuest(pPlayer);
                pPlayer->ShowMenu(m_dwID, 4, (DWORD)(DWORD_PTR)m_pszTalkAccept,
                                  (DWORD)(DWORD_PTR)&m_apszAnswer[0], 1, m_adwNPCHandler01[0], 0, 0);
                if (pPlayer->GetQuestData(m_dwID))
                    pPlayer->SaveQuestNow(m_dwID);
            }
            return pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)m_pszChatDeliver, 1, 0);
        }
        if (pContext->m_dwPage != 2)
            return 0;       // eax: the page - 1
        pPlayer->TerminateMenu();
        return UpdateSpots(pPlayer, pNPC);
    }
    BOOL bPaid = FALSE;
    if (pContext->m_dwPage == 2)
    {
        pPlayer->TerminateMenu();
        UpdateSpots(pPlayer, pNPC);
    }
    else if (pContext->m_dwPage == 3)
    {
        sBasicQuestData* pData = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
        if (pData)
        {
            pData->m_byPayStep = 1;
            pPlayer->SaveQuestNow(m_dwID);
            if (PayQuest(pPlayer, pNPC, 1))
                bPaid = TRUE;
            else
                g_pEventGameServer->Log(0x2000000, "fail pay quest : %s[%d] -> %s",
                                        m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
        }
        else
        {
            g_pEventGameServer->Log(0x2000000,
                                    "fail pay quest. because don`t have QuestData : %d[%d] - >%s",
                                    m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
        }
    }
    pPlayer->TerminateMenu();
    if (bPaid && m_dw48C)
        pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_COMMON_END", 1, 0);
    return UpdateSpots(pPlayer, pNPC);
}
