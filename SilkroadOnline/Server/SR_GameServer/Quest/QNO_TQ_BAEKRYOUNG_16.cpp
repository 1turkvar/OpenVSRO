#include "SR_GameServer/Quest/QNO_TQ_BAEKRYOUNG_16.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include <list>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataObj.h"               // RefObjCommon::Country
#include "ServerCommon/RefRecords.h"               // RefGameWorld
#include "ServerCommon/ReferenceData.h"            // FindGameWorldByCodeName / FindRefObj
#include "SR_GameServer/EventHandlers.h"           // CEventHandlers::AddBeforeHandler
#include "SR_GameServer/GameServerExtern.h"        // g_pGameReferenceData
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjChar.h"                // GOBJ_PARTY_INFO
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/MissionBase.h"       // CMissionBase::OnEvent
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // QuestScript::CreatePartyInstance

// QNO_TQ_BAEKRYOUNG_16.cpp: the quest objects of this .obj (C128: CQNO_TQ_BAEKRYOUNG_17's slots).

// sub_8F2E10 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_2, g_QNO_CH_HWAN_1_2, "QNO_CH_HWAN_1_2")

// sub_8E4A80 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_12", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_12, g_QNO_TQ_BAEKRYOUNG_12, "QNO_TQ_BAEKRYOUNG_12")

// sub_8E60A0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_13", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_13, g_QNO_TQ_BAEKRYOUNG_13, "QNO_TQ_BAEKRYOUNG_13")

// sub_8E8440 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_14", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_14, g_QNO_TQ_BAEKRYOUNG_14, "QNO_TQ_BAEKRYOUNG_14")

// sub_8E9B40 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_15", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_15, g_QNO_TQ_BAEKRYOUNG_15, "QNO_TQ_BAEKRYOUNG_15")

// sub_8EB940 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_16", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_16, g_QNO_TQ_BAEKRYOUNG_16, "QNO_TQ_BAEKRYOUNG_16")

// sub_8EF710 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_17", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_17, g_QNO_TQ_BAEKRYOUNG_17, "QNO_TQ_BAEKRYOUNG_17")

// sub_8F2470 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_1, g_QNO_CH_HWAN_1_1, "QNO_CH_HWAN_1_1")

// 0xC676C0: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYEOUNG_13::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYEOUNG_13::OnInstanceInvitaionAnswered::vf01 (0x8E5140; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYEOUNG_13)

// 0xC676C4: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYEOUNG_14::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYEOUNG_14::OnInstanceInvitaionAnswered::vf01 (0x8E6DA0; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYEOUNG_14)

// 0xC676C8: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYOUNG_15::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYOUNG_15::OnInstanceInvitaionAnswered::vf01 (0x8E8E40; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYOUNG_15)

// 0xC676CC: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_BAEKRYEOUNG_16::g_InstanceWorld = { 1, 1 };

// QNO_TQ_BAEKRYEOUNG_16::OnInstanceInvitaionAnswered::vf01 (0x8EA5B0; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_TQ_BAEKRYEOUNG_16)

// 0xC676D0: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_CH_HWAN_1_1::g_InstanceWorld = { 1, 1 };

// QNO_CH_HWAN_1_1::OnInstanceInvitaionAnswered::vf01 (0x8F0F60; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_CH_HWAN_1_1)

// QNO_TQ_BAEKRYOUNG_17::OnAfterActivated::vf01 (0x8EC8D0; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_TQ_BAEKRYOUNG_17)

// 0xC8274C: the quest ID of QNO_CH_HWAN_1_1 (0 until a handler of the quest looks it up).
DWORD QNO_CH_HWAN_1_1::g_dwQuestID;

// QNO_CH_HWAN_1_1::OnLeaveWorld::vf01 (0x8F1BD0; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_CH_HWAN_1_1)

// 0xC82738: the quest ID of QNO_TQ_BAEKRYEOUNG_13 (0 until a handler of the quest looks it up).
DWORD QNO_TQ_BAEKRYEOUNG_13::g_dwQuestID;

// QNO_TQ_BAEKRYEOUNG_13::OnLeaveWorld::vf01 (0x8E5770; template Q024).
QUEST_ON_LEAVE_WORLD_STEP(QNO_TQ_BAEKRYEOUNG_13)

// 0xC82740: the quest ID of QNO_TQ_BAEKRYOUNG_15 (0 until a handler of the quest looks it up).
DWORD QNO_TQ_BAEKRYOUNG_15::g_dwQuestID;

// QNO_TQ_BAEKRYOUNG_15::OnLeaveWorld::vf01 (0x8E9210; template Q024).
QUEST_ON_LEAVE_WORLD_STEP(QNO_TQ_BAEKRYOUNG_15)

// 0xC82744: the quest ID of QNO_TQ_BAEKRYEOUNG_16 (0 until a handler of the quest looks it up).
DWORD QNO_TQ_BAEKRYEOUNG_16::g_dwQuestID;

// QNO_TQ_BAEKRYEOUNG_16::OnLeaveWorld::vf01 (0x8EB0B0; template Q024).
QUEST_ON_LEAVE_WORLD_STEP(QNO_TQ_BAEKRYEOUNG_16)

// ---------------------------------------------------------------------------------------------
// CQNO_TQ_BAEKRYOUNG_17's slots (C128).

namespace
{
const char* const s_pszBaek17Item1 = "ITEM_QNO_TQ_BAEKRYEONG_17_01";
const char* const s_pszBaek17Item2 = "ITEM_QNO_TQ_BAEKRYEONG_17_02";

// The instance worlds of the quest (the binary's switch on the index; another index asserts).
const char* const s_apszBaek17World[BAEKRYOUNG17_WORLD_LAYER_COUNT] =
{
    "INS_QNO_TQ_BAEKRYEONG_17_1", "INS_QNO_TQ_BAEKRYEONG_17_2", "INS_QNO_TQ_BAEKRYEONG_17_3"
};

inline int ShowBaek17Menu(CBasicQuest* pQuest, IGObj* pPlayer, const char* pszText)
{
    return QuestScript::ShowMenu(pPlayer, pQuest->m_dwID, pszText, &pQuest->m_apszAnswer[0], 1,
                                 pQuest->m_adwNPCHandler01[0]);
}
}  // namespace

// vf55 (0x8EF780). The stores in the binary's order. The three instance worlds are looked up
// (the map find of CReferenceData::FindGameWorldByCodeName is inlined): a missing one or one
// not of type 1 returns 0; each goes to g_aBaekryoung17WorldLayer (layer 1), the first also to
// m_570. Then the OnSetupQuest handler, one kill mission and the texts; the reward (slot 95
// with 0).
int CQNO_TQ_BAEKRYOUNG_17::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_TQ_BAEKRYOUNG_16"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 100;
    m_pCondition->m_nMinLevel = 90;
    m_pCondition->m_dwFlags |= 0x10000;
    m_by2E = 0;
    m_bRetryAfterDrop = 1;
    m_pCondition->m_byTimerKind = 2;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_MOONSHADOW";
    m_by56C = 1;
    for (int i = 0; i < BAEKRYOUNG17_WORLD_LAYER_COUNT; ++i)
    {
        std::string strWorld(s_apszBaek17World[i]);
        if (!g_pGameReferenceData)
            BSAssertFail();
        const RefGameWorld* pWorld =
            ((CReferenceData*)g_pGameReferenceData)->FindGameWorldByCodeName(strWorld);
        if (!pWorld || pWorld->Type != 1)
            return 0;
        g_aBaekryoung17WorldLayer[i].wWorldID = (WORD)pWorld->ID;
        g_aBaekryoung17WorldLayer[i].wLayer = 1;
        if (i == 0)
        {
            m_570.wValue = (WORD)pWorld->ID;
            m_570.wSet = 1;
        }
    }
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_TQ_BAEKRYOUNG_17::OnSetupQuest,
                                             &m_HandlerLinks);
    m_vecNPC2.push_back(std::string("NPC_CH_MOONSHADOW"));
    m_dw484 = 1;
    sQuestMission2* pKill = new sQuestMission2;
    pKill->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pKill->m_dw04 = m_dwID;
    pKill->m_by08 = 0;
    pKill->m_dw09 = QUEST_MISSION_KILL_MONSTER;
    pKill->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_TQ_BAEKRYOUNG_17_01";
    pKill->m_nMonsterCount = 1;
    pKill->m_adwMonster[0] = (DWORD)(DWORD_PTR)"MOB_QT_TQ_WHITESNAKE";
    pKill->m_dw149 = 1;
    m_vecMission.push_back(pKill);
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_CH_MOONSHADOW_QS";
    m_pszTalkProgress = "SN_TALK_QNO_TQ_BAEKRYEONG_17_01";
    m_pszTalkAccept = "SN_TALK_QNO_TQ_BAEKRYEONG_17_02";
    m_pszTalkNoReward = "SN_TALK_QNO_TQ_BAEKRYEONG_17_03";
    m_pszTalkCannot = "SN_TALK_QNO_TQ_BAEKRYEONG_17_04";
    m_pszTalkFail = "SN_TALK_QNO_TQ_BAEKRYEONG_17_05";
    m_pszTalkReward = "SN_TALK_QNO_TQ_BAEKRYEONG_17_06";
    m_pszChatComplete = "SN_TALK_QNO_TQ_BAEKRYEONG_17_16";
    m_pszTalkParty = "SN_TALK_QNO_TQ_BAEKRYEONG_17_17";
    return LoadReward(m_dwID, 0) ? 1 : 0;
}

// vf24 (0x8EFBD0; player, event, kind, the monster). As CQNO_TQ_STONEBOARD_4::OnEvent04 (group
// Q083) with one item: a counted kill marks the missions (100), completes the quest and
// updates the result of mission kind 4; while the player holds _01 it is removed and _02 given
// (a failed AddItem_EXT is logged with the JID). eax: 0 without quest data or party, else the
// handler vector (the loop's end test).
int CQNO_TQ_BAEKRYOUNG_17::OnEvent04(IGObj* pPlayer, int nEvent, int nKind, IGObj* pMob)
{
    sBasicQuestData* pData = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
    if (!pData)
        return 0;
    pPlayer->SetEventResultInfo(m_dwID, 0, 0);
    if (!CheckParty(pPlayer))
        return 0;
    unsigned int nMission = 0;
    for (std::vector<CMissionBase*>::iterator it = m_vecMissionHandler.begin();
         it != m_vecMissionHandler.end(); ++it, ++nMission)
    {
        if (m_vecMission.at(nMission)->m_dw09 != QUEST_MISSION_KILL_MONSTER)
            continue;
        sQuestMissionHead* pMission = m_vecMission.at(nMission);
        if (!(*it)->OnEvent(pMission, pPlayer, nEvent, nKind, pMob))
            continue;
        pData->m_byMissionMask = 100;
        pPlayer->SaveQuestNow(m_dwID);
        CheckComplete(pPlayer, 0, 1, NULL, 0);
        UpdateMissionResult(pPlayer, 4, pMission->m_by08, 1);
        if (QuestScript::InquireItem(pPlayer, s_pszBaek17Item1, 2, (DWORD)-1))
        {
            QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszBaek17Item1, pPlayer);
            DWORD dwResult = 0;
            pPlayer->AddItem_EXT(0, s_pszBaek17Item2, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
            if ((WORD)dwResult != 1)
                g_pEventGameServer->Log(0x2000000, "Failed to add item to player [JID: %d]",
                                        pPlayer->GetJID());
        }
    }
    return (int)(DWORD_PTR)&m_vecMissionHandler;
}

// vf22 (0x8EFE00; pNPC, event, the answer kind, player). One NPC (handler 0). Kind 0: status 4
// the progress page 1 (no party check); running with a reward the reward window (page 3) or
// the fail text; without one in a valid party (slot 90) the party leader gets the page 20
// (_24 with the answer _23; saved), another member _26, no party info _25 (page 2); not in
// a valid party _25; status 2 the reward window. Kind 1: the spots. Kind 2, status 4: page 1
// accepts with a free slot (_01 given; a failed AddItem_EXT is logged and ends), page 2
// closes. Else by page: 3 pays (_02 taken, slot 105; then 6740100 exp at the NPC's ID, the
// achievement, status 4 saved and slot 62), 10 gives the mission items of kind 8, 20 in a
// shared party: the leader whose start state is 5 gets _28 (page 2); otherwise (also a member
// that is not the leader: _18, or without party info: _26) m_bStarted 1 and slot 104 enter
// the instance, the menu closed. The binary returns void: eax is the last call's result here.
int CQNO_TQ_BAEKRYOUNG_17::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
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
            if (HasReward(pPlayer))
            {
                pData->m_byPayStep = 1;
                pPlayer->SaveQuestNow(m_dwID);
                if (!CanPayQuest(pPlayer))
                {
                    pMenu->m_dwPage = 0;
                    return ShowBaek17Menu(this, pPlayer, m_pszTalkFail);
                }
                int nResult = pPlayer->ShowRewardWindow(m_dwID, 4,
                                                        (DWORD)(DWORD_PTR)m_pszTalkReward,
                                                        dwHandler);
                pMenu->m_dwPage = 3;
                return nResult;
            }
            if (!CheckParty(pPlayer))
            {
                pMenu->m_dwPage = 2;
                return ShowBaek17Menu(this, pPlayer, "SN_TALK_QNO_TQ_BAEKRYEONG_17_25");
            }
            GOBJ_PARTY_INFO info;
            if (!pPlayer->GetPartyInfo((DWORD)(DWORD_PTR)&info))
            {
                pMenu->m_dwPage = 2;
                return ShowBaek17Menu(this, pPlayer, "SN_TALK_QNO_TQ_BAEKRYEONG_17_25");
            }
            if (*(const DWORD*)info.ab0D != pPlayer->GetJID())
            {
                pMenu->m_dwPage = 0;
                return ShowBaek17Menu(this, pPlayer, "SN_TALK_QNO_TQ_BAEKRYEONG_17_26");
            }
            pMenu->m_dwPage = 20;
            const char* pszAnswer = "SN_TALK_QNO_TQ_BAEKRYEONG_17_23";
            QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_TQ_BAEKRYEONG_17_24", &pszAnswer, 1,
                                  dwHandler);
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
            return ShowBaek17Menu(this, pPlayer, m_pszTalkNoReward);
        DWORD dwResult = 0;     // the free slot count, then the AddItem_EXT result
        if ((BYTE)pPlayer->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)&dwResult) < 1)
            return ShowBaek17Menu(this, pPlayer, m_pszTalkFail);
        pPlayer->AddItem_EXT(0, s_pszBaek17Item1, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
        if ((WORD)dwResult != 1)
            return g_pEventGameServer->Log(0x2000000, "Failed to add item to player [JID: %d]",
                                           pPlayer->GetJID());
        if (pPlayer->PrepareQuestData(m_dwID, 0, 0) != 1)
            return 0;
        StartQuest(pPlayer);
        return ShowBaek17Menu(this, pPlayer, m_pszTalkAccept);
    }
    BOOL bPaid = FALSE;
    switch (pMenu->m_dwPage)
    {
    case 0:
    case 2:
        pPlayer->TerminateMenu();
        UpdateSpots(pPlayer, pNPC);
        break;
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
        pPayData->m_byPayStep = 1;
        pPlayer->SaveQuestNow(m_dwID);
        QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszBaek17Item2, pPlayer);
        if (!PayRing(pPlayer))
        {
            g_pEventGameServer->Log(0x2000000, "fail pay quest : %s[%d] -> %s",
                                    m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
            break;
        }
        pPlayer->OffsetExpPoint((int)pNPC->GetGameID(), 6740100, 0, 0, 0, 0);
        bPaid = TRUE;
        pPlayer->AddQuestAchievementCount(m_dwID);
        pPlayer->UpdateQuestStatus(m_dwID, 4, 1, 1);
        pPlayer->SaveQuestNow(m_dwID);
        CloseQuest(pPlayer);
        break;
    }
    case 10:
        if (GiveMissionItems(pPlayer, (IGObj*)(DWORD_PTR)dwHandler, 8) == 2)
        {
            pMenu->m_dwPage = 0;
        }
        else
        {
            pPlayer->TerminateMenu();
            UpdateSpots(pPlayer, pNPC);
        }
        break;
    case 20:
    {
        if (!IsInSharedParty(pPlayer))
        {
            pMenu->m_dwPage = 2;
            return ShowBaek17Menu(this, pPlayer, "SN_TALK_QNO_TQ_BAEKRYEONG_17_25");
        }
        {
            GOBJ_PARTY_INFO info;
            if (pPlayer->GetPartyInfo((DWORD)(DWORD_PTR)&info))
            {
                if (*(const DWORD*)info.ab0D == pPlayer->GetJID())
                {
                    if (GetStartState(pPlayer, 1) == 5)
                    {
                        pMenu->m_dwPage = 2;
                        return ShowBaek17Menu(this, pPlayer, "SN_TALK_QNO_TQ_BAEKRYEONG_17_28");
                    }
                }
                else
                {
                    pMenu->m_dwPage = 0;
                    ShowBaek17Menu(this, pPlayer, "SN_TALK_QNO_TQ_BAEKRYEONG_17_18");
                }
            }
            else
            {
                pMenu->m_dwPage = 2;
                QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_TQ_BAEKRYEONG_17_26",
                                      &m_apszAnswer[1], 2, dwHandler);
            }
        }
        BYTE* pbyStarted = (BYTE*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
        if (pbyStarted)
            *pbyStarted = 1;    // sBasicQuestData::m_bStarted
        EnterInstance(pPlayer);
        pPlayer->TerminateMenu();
        return 0;   // the binary's eax: TerminateMenu's (void)
    }
    default:
        break;
    }
    pPlayer->TerminateMenu();
    if (bPaid && m_dw48C)
        pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_COMMON_END", 1, 0);
    return UpdateSpots(pPlayer, pNPC);
}

// vf103 (0x8F0680): 23 minutes; world 0 of g_aBaekryoung17WorldLayer; the members' quest data
// first; a member without an earlier run needs _01; each added member saves its teleport
// position (slot 153). The binary returns a char.
BOOL CQNO_TQ_BAEKRYOUNG_17::CreateInstance(IGObj* pLeader)
{
    return QuestScript::CreatePartyInstance(this, pLeader, 1380000,
                                            "SN_TALK_QNO_TQ_BAEKRYEONG_17_28", s_pszBaek17Item1,
                                            TRUE, NULL, &g_aBaekryoung17WorldLayer[0], TRUE);
}

// vf104 (0x8F0970, group Q081).
int CQNO_TQ_BAEKRYOUNG_17::EnterInstance(IGObj* pPlayer)
{
    return QuestScript::LeaderRaiseInstance(this, pPlayer, "SN_TALK_QNO_TQ_BAEKRYEONG_17_21",
                                            "SN_TALK_QNO_TQ_BAEKRYEONG_17_26");
}

// vf29 (0x8F0AF0; event 8). As template Q012, but m_bStarted becomes 1 and the quest data is
// not checked: +C 0, m_bStarted 1, the missions 0xFF, the reward key 0, saved; DropQuest (1);
// a ready quest updates the spots, takes _01 and _02 and gives a counted start back. eax:
// DropQuest's result, or (ready) the condition.
int CQNO_TQ_BAEKRYOUNG_17::OnEvent08(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/,
                                     IGObj* /*pOther*/)
{
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
    pData->m_w0C = 0;
    pData->m_bStarted = 1;
    pData->m_byMissionMask = 0xFF;
    pData->m_byRewardKey = 0;
    pPlayer->SaveQuestNow(m_dwID);
    int nResult = DropQuest(pPlayer, 1);
    if (!m_bReady)
        return nResult;
    UpdateSpots(pPlayer, NULL);
    QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszBaek17Item1, pPlayer);
    QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszBaek17Item2, pPlayer);
    sQuestCondition* pCond = m_pCondition;
    if (pCond->m_nRepeatMax > 0 && pCond->m_nRepeatLeft < pCond->m_nRepeatMax)
        ++pCond->m_nRepeatLeft;
    return (int)(DWORD_PTR)pCond;
}

// vf105 (0x8F0B90): GiveRing with the player (in esi).
int CQNO_TQ_BAEKRYOUNG_17::PayRing(IGObj* pPlayer)
{
    return GiveRing(pPlayer);
}

// sub_8F0BA0 (player in esi). A PC with a free slot gets ITEM_EU_RING_10_C (a European
// character: RefObjCommon::Country) or ITEM_CH_RING_10_C with the magic options MATTR_LUCK and
// MATTR_ATHANASIA (value 3, used; the list is the tenth argument of AddItem_EXT, the layout of
// PC_ADD_ITEM_MAGIC_OPT). A missing reference object asserts. 1 when AddItem_EXT gives 1; else
// asserted, 0.
int CQNO_TQ_BAEKRYOUNG_17::GiveRing(IGObj* pPlayer)
{
    DWORD dwResult = 0;
    if (!pPlayer || !pPlayer->IsPC() ||
        !(BYTE)pPlayer->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)&dwResult))
        return 0;
    sQuestParam param;
    std::list<sQuestParam> listOpt;
    param.m_strName.assign(std::string("MATTR_LUCK"), 0, std::string::npos);
    param.m_dw20 = 1;
    param.m_dwValue = 3;
    listOpt.push_back(param);
    param.m_strName.assign(std::string("MATTR_ATHANASIA"), 0, std::string::npos);
    param.m_dw20 = 1;
    param.m_dwValue = 3;
    listOpt.push_back(param);
    CReferenceData* pRefData = reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData());
    RefObjCommon* pRefObj = pRefData->FindRefObj((int)pPlayer->GetRefObjID());
    if (!pRefObj)
        BSAssertFail();
    const char* pszRing = pRefObj->Country ? "ITEM_EU_RING_10_C" : "ITEM_CH_RING_10_C";
    pPlayer->AddItem_EXT(0, pszRing, 1, &dwResult, 0, 0, 0, 0, (int)(DWORD_PTR)&listOpt, 1, 0, 0);
    if ((WORD)dwResult != 1)
    {
        BSAssertFail();
        return 0;
    }
    return 1;
}

// ---------------------------------------------------------------------------------------------
// CQNO_CH_HWAN_1_1's slots (C132).

// vf55 (0x8F24E0). The stores in the binary's order; without the instance world 0 before the
// handler and the mission.
int CQNO_CH_HWAN_1_1::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 95;
    m_pCondition->m_nMinLevel = 95;
    m_pCondition->m_byTimerKind = 1;
    m_pCondition->m_dwFlags |= 0x100;
    m_pCondition->m_byCountry = 0;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_GENARAL";
    m_by56C = 1;
    const RefGameWorld* pWorld;
    {
        std::string strWorld("INS_QNO_CH_HWAN_1_1");
        if (!g_pGameReferenceData)
            BSAssertFail();
        pWorld = ((CReferenceData*)g_pGameReferenceData)->FindGameWorldByCodeName(strWorld);
    }
    if (!pWorld)
        return 0;
    m_570.wValue = (WORD)pWorld->ID;
    m_570.wSet = 1;
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_CH_HWAN_1_1::OnSetupQuest,
                                             &m_HandlerLinks);
    QNO_CH_HWAN_1_1::g_InstanceWorld.wGameWorldID = (WORD)pWorld->ID;
    QNO_CH_HWAN_1_1::g_InstanceWorld.wRegionID = 1;
    m_vecNPC2.push_back(std::string("NPC_CH_GENARAL"));
    m_dw484 = 1;
    sQuestMission2* pKill = new sQuestMission2;
    pKill->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pKill->m_dw04 = m_dwID;
    pKill->m_dw09 = QUEST_MISSION_KILL_MONSTER;
    pKill->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_CH_HWAN_1_1";
    pKill->m_nMonsterCount = 1;
    pKill->m_adwMonster[0] = (DWORD)(DWORD_PTR)"MOB_QT_CH_SOLDIER_01_1";
    pKill->m_dw109 = 1;
    pKill->m_ab10D[0] = 1;
    pKill->m_dw149 = 1;
    pKill->m_by08 = 0;
    m_vecMission.push_back(pKill);
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_CH_GENARAL_QS";
    m_pszTalkProgress = "SN_TALK_QNO_CH_HWAN_1_1_01";
    m_pszTalkAccept = "SN_TALK_QNO_CH_HWAN_1_1_02";
    m_pszTalkNoReward = "SN_TALK_QNO_CH_HWAN_1_1_03";
    m_pszTalkCannot = "SN_TALK_QNO_CH_HWAN_1_1_04";
    m_pszTalkReward = "SN_TALK_QNO_CH_HWAN_1_1_07";
    m_pszChatComplete = "SN_TALK_QNO_CH_HWAN_1_1_09";
    return LoadReward(m_dwID, 0) != 0;
}

// vf22 (0x8F27E0, group Q088).
int CQNO_CH_HWAN_1_1::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    return QuestScript::HwanItemTalk(this, pNPC, nKind, pPlayer, NULL, 0,
                                     "SN_TALK_QNO_CH_HWAN_1_1_05");
}

// vf103 (0x8F2BA0, group Q026): 12 minutes.
BOOL CQNO_CH_HWAN_1_1::CreateInstance(IGObj* pPlayer)
{
    return QuestScript::CreateJobInstance(this, pPlayer, 720000, "SN_TALK_QNO_CH_HWAN_1_1_10");
}

// sub_902360 (slot 104, folded; QNO_CH_HWAN_2_1.cpp).
int CQNO_CH_HWAN_1_1::EnterInstance(IGObj* pPlayer)
{
    return QuestScript::RaiseInstance(this, pPlayer);
}

// sub_8FA980 (slot 29, folded; QNO_EU_HWAN_1_1.cpp).
int CQNO_CH_HWAN_1_1::OnEvent08(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::ResetDialogQuest(this, pPlayer, NULL);
}

// sub_90B300 (slot 32, folded; QNO_EU_HWAN_2_5.cpp).
int CQNO_CH_HWAN_1_1::OnEvent14(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::CountDownInWorld(this, pPlayer);
}

// sub_908350 (slot 42, folded; QNO_EU_HWAN_2_1.cpp).
int CQNO_CH_HWAN_1_1::OnEvent30(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::ResendInstanceTime(this, pPlayer);
}

// sub_8E3FB0 (slot 43, folded; QNO_TQ_BAEKRYOUNG_10.cpp).
int CQNO_CH_HWAN_1_1::OnEvent26(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* pOther)
{
    return QuestScript::KeepEvent26Value(this, pPlayer, pOther);
}
