#include "SR_GameServer/Quest/QNO_EU_GENERAL_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include <string>

#include "SR_GameServer/EventHandlers.h"           // CEventHandlers::AddBeforeHandler
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QNO_EU_EASTEU_5.h"   // CQNO_EU_EASTEU_5::SaveGameDayEvent05
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // QuestScript::TimedItemTick, HandInTimedItem

// QNO_EU_GENERAL_1.cpp: the quest objects of this .obj.

// sub_8B88F0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_GENERAL_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_GENERAL_2, g_QNO_EU_GENERAL_2, "QNO_EU_GENERAL_2")

// sub_8B7920 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_GENERAL_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_GENERAL_1, g_QNO_EU_GENERAL_1, "QNO_EU_GENERAL_1")

// 0xC8270C: the quest game server of the handlers (set by the setup).
Quest::CGameServer* QNO_EU_GENERAL_1::g_pQuestServer = NULL;

// ---------------------------------------------------------------------------------------------
// CQNO_EU_GENERAL_1's slots (C132).

namespace
{
const char* const s_pszGeneral1Fetch = "ITEM_QNO_EU_GENERAL_1_01";
const char* const s_pszGeneral1Item = "ITEM_QNO_EU_GENERAL_1_02";
}  // namespace

// vf55 (0x8B7990). The stores in the binary's order (CQNO_EU_EASTEU_14_1's setup without the
// previous quest).
int CQNO_EU_GENERAL_1::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_byBlockOperation = 0;
    m_pCondition->m_dwPartyLevel = 23;
    m_pCondition->m_nMinLevel = 13;
    m_pCondition->m_dwFlags |= 1;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pCondition->m_byTimerKind = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_EU_GENERAL";
    QNO_EU_GENERAL_1::g_pQuestServer = g_pEventGameServer;
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_EU_GENERAL_1::OnSetupQuest,
                                             &m_HandlerLinks);
    g_pGlobalEventHandlers->AddBeforeHandler(18, new QNO_EU_GENERAL_1::OnAbortQuest,
                                             &m_HandlerLinks);
    m_vecNPC2.push_back(std::string("NPC_EU_GENERAL"));
    m_dw484 = 1;
    sQuestMission8* pMission = new sQuestMission8;
    pMission->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pMission->m_dw04 = m_dwID;
    pMission->m_by08 = 0;
    pMission->m_dw09 = QUEST_MISSION_CATCH_MONSTER;
    pMission->m_dw15 = (DWORD)(DWORD_PTR)"NPC_EU_GENERAL";
    pMission->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_EU_GENERAL_1";
    pMission->m_adw19[0] = 1;
    pMission->m_adw19[1] = 5;
    pMission->m_adw45[0] = (DWORD)(DWORD_PTR)s_pszGeneral1Fetch;
    pMission->m_dw6D = 20;
    pMission->m_by79 = 1;
    pMission->m_dw7A = (DWORD)(DWORD_PTR)s_pszGeneral1Item;
    m_vecMission.push_back(pMission);
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_EU_GENERAL_QS";
    m_pszTalkProgress = "SN_TALK_QNO_EU_GENERAL_1_01";
    m_pszTalkAccept = "SN_TALK_QNO_EU_GENERAL_1_02";
    m_pszTalkNoReward = "SN_TALK_QNO_EU_GENERAL_1_03";
    m_pszTalkFail = "SN_TALK_QNO_EU_GENERAL_1_09";
    m_pszTalkCannot = "SN_TALK_QNO_EU_GENERAL_1_04";
    m_pszTalkReward = "SN_TALK_QNO_EU_GENERAL_1_10";
    m_pszChatComplete = "SN_TALK_QNO_EU_GENERAL_1_11";
    return LoadReward(m_dwID, 0) != 0;
}

// vf32 (0x8B7C40; event 14, group Q079).
int CQNO_EU_GENERAL_1::OnEvent14(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::TimedItemTick(this, pPlayer, s_pszGeneral1Item, "SN_TALK_QNO_EU_GENERAL_1_14",
                                      "SN_TALK_QNO_EU_GENERAL_1_15", "SN_TALK_QNO_EU_GENERAL_1_16");
}

// vf39 (0x8B7D50; event 25).
int CQNO_EU_GENERAL_1::OnEvent25(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* pOther)
{
    return QuestScript::HandInTimedItem(this, pPlayer, pOther, s_pszGeneral1Item,
                                        "SN_TALK_QNO_EU_GENERAL_1_13");
}

// vf22 (0x8B7E30; pNPC, event, the answer kind, player): CQNO_EU_EASTEU_14_1::OnEvent01 with
// the general's texts; the give-again page is 10 at once (the page 20 text "_13" is not
// reached from the talk), the page 3 pay removes _01 and _02. The pay path's order (the
// item test after the save) is the binary's; the status 1 / 7 / 8 path uses the quest data
// read at the start (NULL is dereferenced as in the binary).
int CQNO_EU_GENERAL_1::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    if (!m_bReady)
        return 0;
    sQuestMenuContext* pMenu = QuestScript::GetMenuContext(pPlayer);
    sBasicQuestData* pData = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
    DWORD dwHandler = m_adwNPCHandler01[0];
    if (nKind == 0)
    {
        if (pPlayer->GetQuestStatus(m_dwID) == 4)
        {
            pMenu->m_dwPage = 1;
            return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkProgress, &m_apszAnswer[1], 2,
                                         dwHandler);
        }
        if (QuestScript::IsInProgress(pPlayer, m_dwID))
        {
            int nCount = QuestScript::InquireItem(pPlayer, s_pszGeneral1Item, 2, (DWORD)-1);
            if (HasReward(pPlayer) && nCount > 0)
            {
                pData->m_byPayStep = 1;
                pPlayer->SaveQuestNow(m_dwID);
                if (!QuestScript::InquireItem(pPlayer, s_pszGeneral1Item, 2, (DWORD)-1))
                {
                    pMenu->m_dwPage = 0;
                    return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkCannot, &m_apszAnswer[0],
                                                 1, dwHandler);
                }
                if (!CanPayQuest(pPlayer))
                {
                    pMenu->m_dwPage = 0;
                    // BUG(GS-3752): the "cannot pay" text of QNO_EU_IVY_1, not this quest's.
                    return QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_EU_IVY_1_05",
                                                 &m_apszAnswer[0], 1, dwHandler);
                }
                int nResult = pPlayer->ShowRewardWindow(m_dwID, 4, (DWORD)(DWORD_PTR)m_pszTalkReward,
                                                        dwHandler);
                pMenu->m_dwPage = 3;
                return nResult;
            }
            if (QuestScript::InquireItem(pPlayer, s_pszGeneral1Fetch, 2, (DWORD)-1))
            {
                pMenu->m_dwPage = 0;
                return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkCannot, &m_apszAnswer[0], 1,
                                             dwHandler);
            }
            WORD wDay = (WORD)g_pEventGameServer->GetGameDay();
            if (pData->m_w0C == wDay)
            {
                pMenu->m_dwPage = 0;
                return QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_EU_GENERAL_1_08",
                                             &m_apszAnswer[0], 1, dwHandler);
            }
            pMenu->m_dwPage = 10;
            const char* pszAnswer = "SN_TALK_QNO_EU_GENERAL_1_06";
            QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_EU_GENERAL_1_05", &pszAnswer, 1,
                                  dwHandler);
            pData->m_w0C = wDay;
            return pPlayer->SaveQuestNow(m_dwID);
        }
        if (pPlayer->GetQuestStatus(m_dwID) != 2)
            return 0;
        pMenu->m_dwPage = 3;
        return pPlayer->ShowRewardWindow(m_dwID, 4, (DWORD)(DWORD_PTR)m_pszTalkReward, dwHandler);
    }
    if (nKind == 1)
        return UpdateSpots(pPlayer, pNPC);
    if (nKind != 2)
        return 0;
    if (pPlayer->GetQuestStatus(m_dwID) == 4)
    {
        if (pMenu->m_dwPage != 1)
        {
            if (pMenu->m_dwPage != 2)
                return 0;
            pPlayer->TerminateMenu();
            return UpdateSpots(pPlayer, pNPC);
        }
        DWORD dwResponse = pMenu->m_dwResponse;
        pMenu->m_dwPage = 2;
        if (dwResponse != 5)
            return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkNoReward, &m_apszAnswer[0], 1,
                                         dwHandler);
        BYTE byKinds = GetMissionKinds(pPlayer);
        if ((byKinds & 8) && GiveMissionItems(pPlayer, (IGObj*)(DWORD_PTR)dwHandler, byKinds) == 2)
            return 0;
        if (pPlayer->PrepareQuestData(m_dwID, 0, 0) != 1)
            return 0;
        StartQuest(pPlayer);
        QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkAccept, &m_apszAnswer[0], 1, dwHandler);
        sBasicQuestData* pNewData = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
        if (!pNewData)
            return 0;
        pNewData->m_w0C = (WORD)g_pEventGameServer->GetGameDay();
        return pPlayer->SaveQuestNow(m_dwID);
    }
    BOOL bPaid = FALSE;
    switch (pMenu->m_dwPage)
    {
    case 0:
        pPlayer->TerminateMenu();
        UpdateSpots(pPlayer, pNPC);
        break;
    case 2:
        // The binary goes to the status 4 page 2 code: one TerminateMenu, then slot 70.
        pPlayer->TerminateMenu();
        return UpdateSpots(pPlayer, pNPC);
    case 3:
    {
        sBasicQuestData* pPayData = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
        if (!pPayData)
        {
            // BUG(GS-2464): the code name is formatted with %d (as GS-2463).
            g_pEventGameServer->Log(0x2000000,
                                    "fail pay quest. because don`t have QuestData : %d[%d] - >%s",
                                    m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
            break;
        }
        if (!QuestScript::InquireItem(pPlayer, s_pszGeneral1Item, 2, (DWORD)-1))
        {
            // BUG(GS-2464): the code name is formatted with %d (as GS-2463). The menu stays.
            g_pEventGameServer->Log(0x2000000,
                                    "fail pay quest. because don`t have Catch Mob : %d[%d] - >%s",
                                    m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
            return 0;
        }
        pPayData->m_byPayStep = 1;
        pPlayer->SaveQuestNow(m_dwID);
        if (PayQuest(pPlayer, pNPC, 1))
        {
            QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszGeneral1Fetch, pPlayer);
            QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszGeneral1Item, pPlayer);
            bPaid = TRUE;
        }
        else
        {
            g_pEventGameServer->Log(0x2000000, "fail pay quest : %s[%d] -> %s",
                                    m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
        }
        break;
    }
    case 10:
        if (GiveMissionItems(pPlayer, (IGObj*)(DWORD_PTR)dwHandler, 8) == 2)
        {
            pMenu->m_dwPage = 0;
        }
        else
        {
            pData->m_w0C = (WORD)g_pEventGameServer->GetGameDay();
            pPlayer->SaveQuestNow(m_dwID);
            pPlayer->TerminateMenu();
            UpdateSpots(pPlayer, pNPC);
        }
        break;
    case 20:
        pMenu->m_dwPage = 10;
        return QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_EU_GENERAL_1_13",
                                     &m_apszAnswer[0], 1, dwHandler);
    default:
        break;
    }
    pPlayer->TerminateMenu();
    if (bPaid && m_dw48C)
        pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_COMMON_END", 1, 0);
    return UpdateSpots(pPlayer, pNPC);
}

// vf41 (0x8B8520; event 29: pOther the killed monster): no running test, no hit text.
int CQNO_EU_GENERAL_1::OnEvent29(IGObj* pPlayer, int /*nEvent*/, int nKind, IGObj* pOther)
{
    return QuestScript::TryTimedItemDrop(this, pPlayer, nKind, pOther, "MOB_AM_ROGUE",
                                         s_pszGeneral1Item, 20, "SN_TALK_QNO_EU_GENERAL_1_12", NULL,
                                         "SN_TALK_QNO_EU_GENERAL_1_19", NULL);
}

// sub_8AEC40 (slot 23, folded; QNO_EU_EASTEU_12.cpp).
int CQNO_EU_GENERAL_1::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    return CQNO_EU_EASTEU_5::SaveGameDayEvent05(this, pObj, nEvent, nKind, pPlayer);
}

// sub_8BA940 (slot 42, folded; QNO_EU_IVY_1.cpp).
int CQNO_EU_GENERAL_1::OnEvent30(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::ResendCatchTime(this, pPlayer);
}
