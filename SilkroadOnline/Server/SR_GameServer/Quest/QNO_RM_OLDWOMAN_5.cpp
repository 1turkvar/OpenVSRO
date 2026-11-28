#include "SR_GameServer/Quest/QNO_RM_OLDWOMAN_5.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefRecords.h"               // RefGameWorld
#include "ServerCommon/ReferenceData.h"            // CReferenceData::FindGameWorldByCodeName
#include "SR_GameServer/EventHandlers.h"           // CEventHandlers::AddBeforeHandler
#include "SR_GameServer/GameServerExtern.h"        // g_pGameReferenceData
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjChar.h"                // GOBJ_PARTY_INFO
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/MissionBase.h"       // CMissionBase::OnEvent
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // QuestScript::CreatePartyInstance

// 0xD6A9F0: the global event handlers (GameServer_2.cpp).
extern CEventHandlers* g_pGlobalEventHandlers;

// QNO_RM_OLDWOMAN_5.cpp: the quest objects of this .obj and CQNO_RM_OLDWOMAN_6's slots (C127).

// sub_8A3030 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_OLDWOMAN_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_OLDWOMAN_6, g_QNO_RM_OLDWOMAN_6, "QNO_RM_OLDWOMAN_6")

// sub_8A0060 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_RM_OLDWOMAN_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_RM_OLDWOMAN_5, g_QNO_RM_OLDWOMAN_5, "QNO_RM_OLDWOMAN_5")

// QNO_RM_OLDWOMAN_6::OnAfterActivated::vf01 (0x8A1170; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_RM_OLDWOMAN_6)

// 0xC676A0: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_RM_OLDWOMAN_6::g_InstanceWorld = { 1, 1 };

// QNO_RM_OLDWOMAN_6::OnInstanceInvitaionAnswered::vf01 (0x8A1050; template Q011).
QUEST_ON_INSTANCE_INVITATION_ANSWERED_PARTY(QNO_RM_OLDWOMAN_6)

// 0xC826FC: the quest ID of QNO_RM_OLDWOMAN_6 (0 until a handler of the quest looks it up).
DWORD QNO_RM_OLDWOMAN_6::g_dwQuestID;

// QNO_RM_OLDWOMAN_6::OnLeaveWorld::vf01 (0x8A2660; template Q022).
QUEST_ON_LEAVE_WORLD_TIMER(QNO_RM_OLDWOMAN_6)

// ---------------------------------------------------------------------------------------------
// CQNO_RM_OLDWOMAN_6 (C127)

namespace
{
const char* const s_pszOldwoman6Item1 = "ITEM_QNO_RM_OLDWOMAN_7_01";
const char* const s_pszOldwoman6Item3 = "ITEM_QNO_RM_OLDWOMAN_7_03";
const char* const s_pszOldwoman6NPC = "NPC_RM_SLAVE2";
const char* const s_pszOldwoman6Contents = "SN_CON_QNO_RM_OLDWOMAN_6";
const char* const s_pszOldwoman6Full = "SN_TALK_QNO_RM_OLDWOMAN_6_36";

inline int ShowOldwoman6Menu(IGObj* pPlayer, DWORD dwQuestID, const char* pszText,
                             const char* const* ppszAnswer, int nAnswerCount, DWORD dwHandler)
{
    return pPlayer->ShowMenu(dwQuestID, 4, (DWORD)(DWORD_PTR)pszText,
                             (DWORD)(DWORD_PTR)ppszAnswer, (DWORD)nAnswerCount, dwHandler, 0, 0);
}
}  // namespace

// vf55 (0x8A30A0). The stores in the binary's order; without the instance world (or one that is
// not of type 1) 0 before the handler and the missions.
int CQNO_RM_OLDWOMAN_6::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_RM_OLDWOMAN_5"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 20;
    m_pCondition->m_nMinLevel = 10;
    m_pCondition->m_dwFlags |= 0x10000;
    m_by2E = 1;
    m_bRetryAfterDrop = 1;
    m_pCondition->m_byTimerKind = 2;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pNPCList->m_apszNPC[0] = s_pszOldwoman6NPC;
    m_by56C = 1;
    const RefGameWorld* pWorld;
    {
        std::string strWorld("INS_QNO_RM_OLDWOMAN_6");
        if (!g_pGameReferenceData)
            BSAssertFail();
        pWorld = ((CReferenceData*)g_pGameReferenceData)->FindGameWorldByCodeName(strWorld);
    }
    if (!pWorld || pWorld->Type != 1)
        return 0;
    m_570.wValue = (WORD)pWorld->ID;
    m_570.wSet = 1;
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_RM_OLDWOMAN_6::OnSetupQuest,
                                             &m_HandlerLinks);
    QNO_RM_OLDWOMAN_6::g_InstanceWorld.wGameWorldID = (WORD)pWorld->ID;
    QNO_RM_OLDWOMAN_6::g_InstanceWorld.wRegionID = 1;
    m_vecNPC2.push_back(std::string(s_pszOldwoman6NPC));
    m_dw484 = 2;
    sQuestMission2* pKill = new sQuestMission2;
    pKill->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pKill->m_dw09 = QUEST_MISSION_KILL_MONSTER;
    pKill->m_dw04 = m_dwID;
    pKill->m_by08 = 0;
    pKill->m_dw0D = (DWORD)(DWORD_PTR)s_pszOldwoman6Contents;
    pKill->m_nMonsterCount = 1;
    pKill->m_adwMonster[0] = (DWORD)(DWORD_PTR)"MOB_QT_01_TAHOMET";
    pKill->m_dw149 = 1;
    m_vecMission.push_back(pKill);
    sQuestMission4* pGather = new sQuestMission4;
    pGather->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pGather->m_dw04 = m_dwID;
    pGather->m_by08 = 1;
    pGather->m_dw09 = QUEST_MISSION_GATHER_FROM_NPC;
    pGather->m_dw0D = (DWORD)(DWORD_PTR)s_pszOldwoman6Contents;
    pGather->m_adw19[0] = 1;
    pGather->m_dw15 = (DWORD)(DWORD_PTR)s_pszOldwoman6NPC;
    pGather->m_adw45[0] = (DWORD)(DWORD_PTR)s_pszOldwoman6Item3;
    pGather->m_adw19[1] = 1;
    pGather->m_dw6D = 0;
    m_vecMission.push_back(pGather);
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_RM_SLAVE2_QS";
    m_pszTalkProgress = "SN_TALK_QNO_RM_OLDWOMAN_6_01";
    m_pszTalkAccept = "SN_TALK_QNO_RM_OLDWOMAN_6_03";
    m_pszTalkNoReward = "SN_TALK_QNO_RM_OLDWOMAN_6_04";
    m_pszTalkCannot = "SN_TALK_QNO_RM_OLDWOMAN_6_07";
    m_pszTalkFail = "SN_TALK_QNO_RM_OLDWOMAN_6_27";
    m_pszTalkReward = "SN_TALK_QNO_RM_OLDWOMAN_6_19";
    m_pszChatComplete = "SN_TALK_QNO_RM_OLDWOMAN_6_21";
    m_pszTalkParty = "SN_TALK_QNO_RM_OLDWOMAN_6_06";
    return LoadReward(m_dwID, 1) != 0;
}

// vf24 (0x8A3480; player, event, kind, the monster). Every kill mission's handler checks the
// kill (CMissionBase::OnEvent); a counted one marks the missions (100), completes the quest,
// updates the result of mission kind 4 and, while the player holds _7_03, turns it into
// _7_01 (a failed AddItem_EXT asserts). eax: 0 without quest data or party, else the handler
// vector (the loop's end test).
int CQNO_RM_OLDWOMAN_6::OnEvent04(IGObj* pPlayer, int nEvent, int nKind, IGObj* pMob)
{
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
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
        if (QuestScript::InquireItem(pPlayer, s_pszOldwoman6Item3, 2, (DWORD)-1))
        {
            DWORD dwResult = 0;
            QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszOldwoman6Item3, pPlayer);
            pPlayer->AddItem_EXT(0, s_pszOldwoman6Item1, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
            if ((WORD)dwResult != 1)
                BSAssertFail();
        }
    }
    return (int)(DWORD_PTR)&m_vecMissionHandler;
}

// vf22 (0x8A3690; pNPC, event, the answer kind, player). One NPC (handler 0). Kind 0: the
// progress page 1 (status 4); in progress without a reward the instance page 1 ("_07", or
// "_02" once entered: the menu BYTE +0), with a reward the reward window (page 3) or "_27";
// status 2 the reward window. Kind 2: status 4 page 1 accepts (the kind-4 items given, the
// quest started with the game day, "_24"); else by page: 1 the instance entry of the party
// leader (slot 104), 2 the gather items (the game day, the deliver chat), 3 the pay (the items
// _7_01 deleted), 4 / 10 the kind-8 items, 20 the page 10 "_18". eax: the call results; the
// paths the binary leaves without a call return 0.
int CQNO_RM_OLDWOMAN_6::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    if (!m_bReady)
        return 0;
    sQuestMenuContext* pMenu = QuestScript::GetMenuContext(pPlayer);
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
    DWORD dwHandler = m_adwNPCHandler01[0];
    if (nKind == 1)
        return UpdateSpots(pPlayer, pNPC);
    if (nKind == 2)
    {
        if (pPlayer->GetQuestStatus(m_dwID) == 4)
        {
            DWORD dwPage = pMenu->m_dwPage;
            if (dwPage == 2)
            {
                pPlayer->TerminateMenu();
                return UpdateSpots(pPlayer, pNPC);
            }
            if (dwPage != 1)
                return 0;
            DWORD dwResponse = pMenu->m_dwResponse;
            pMenu->m_dwPage = 2;
            if (dwResponse != 5)
                return ShowOldwoman6Menu(pPlayer, m_dwID, m_pszTalkNoReward, &m_apszAnswer[0], 1,
                                         dwHandler);
            BYTE byKinds = GetMissionKinds(pPlayer);
            if ((byKinds & 2) &&
                GiveMissionItems(pPlayer, (IGObj*)(DWORD_PTR)m_adwNPCHandler01[0], byKinds) == 2)
                return 2;   // eax: slot 83's result
            if (pPlayer->PrepareQuestData(m_dwID, 0, 0) == 1)
            {
                StartQuest(pPlayer);
                ShowOldwoman6Menu(pPlayer, m_dwID, m_pszTalkAccept, &m_apszAnswer[0], 1, dwHandler);
                sBasicQuestData* pNew = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
                if (pNew)
                {
                    pNew->m_by09 = (BYTE)g_pEventGameServer->GetGameDay();
                    pPlayer->SaveQuestNow(m_dwID);
                }
            }
            return pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_QNO_RM_OLDWOMAN_6_24",
                                                  1, 0);
        }
        BOOL bPaid = FALSE;
        switch (pMenu->m_dwPage)
        {
        case 0:
            pPlayer->TerminateMenu();
            UpdateSpots(pPlayer, pNPC);
            break;
        case 1:
        {
            if (pMenu->m_dwResponse != 5)
            {
                pMenu->m_dwPage = 0;
                return ShowOldwoman6Menu(pPlayer, m_dwID, "SN_TALK_QNO_RM_OLDWOMAN_6_05",
                                         &m_apszAnswer[0], 1, dwHandler);
            }
            GOBJ_PARTY_INFO info;
            const char* pszText = "SN_TALK_QNO_RM_OLDWOMAN_6_26";
            if (pPlayer->GetPartyInfo((DWORD)(DWORD_PTR)&info))
            {
                if (GetStartState(pPlayer, 1) == 5)
                {
                    pszText = "SN_TALK_QNO_RM_OLDWOMAN_6_35";
                }
                else if (*(const DWORD*)info.ab0D == pPlayer->GetJID())
                {
                    if (CheckParty(pPlayer))
                    {
                        pPlayer->TerminateMenu();
                        TryCreateInstance(pPlayer);
                        pMenu->m_by00 = 1;
                        return 0;   // eax: the party info destructor's
                    }
                    pszText = "SN_TALK_QNO_RM_OLDWOMAN_6_06";
                }
            }
            pMenu->m_dwPage = 0;
            return ShowOldwoman6Menu(pPlayer, m_dwID, pszText, &m_apszAnswer[0], 1, dwHandler);
        }
        case 2:
            pData->m_by09 = (BYTE)g_pEventGameServer->GetGameDay();
            pPlayer->SaveQuestNow(m_dwID);
            pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)m_pszChatDeliver, 1, 0);
            pPlayer->TerminateMenu();
            UpdateSpots(pPlayer, pNPC);
            break;
        case 3:
        {
            sBasicQuestData* pPayData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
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
            if (!PayQuest(pPlayer, pNPC, 1))
            {
                g_pEventGameServer->Log(0x2000000, "fail pay quest : %s[%d] -> %s",
                                        m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
                break;
            }
            // the stacks of _7_01 deleted one item at a time (DelItem_EXT count 1)
            while (QuestScript::InquireItem(pPlayer, s_pszOldwoman6Item1, 1, (DWORD)-1))
            {
                int nSlot = QuestScript::InquireItem(pPlayer, s_pszOldwoman6Item1, 0, (DWORD)-1);
                if (QuestScript::DeleteItem(pPlayer, nSlot, 1, 0) != 1)
                    break;
            }
            bPaid = TRUE;
            break;
        }
        case 4:
            pPlayer->TerminateMenu();
            TryCreateInstance(pPlayer);
            // fall through: the kind-8 items as page 10
        case 10:
            if (GiveMissionItems(pPlayer, (IGObj*)(DWORD_PTR)m_adwNPCHandler01[0], 8) == 2)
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
            pMenu->m_dwPage = 10;
            return ShowOldwoman6Menu(pPlayer, m_dwID, "SN_TALK_QNO_RM_OLDWOMAN_6_18",
                                     &m_apszAnswer[0], 1, dwHandler);
        default:
            break;
        }
        pPlayer->TerminateMenu();
        if (bPaid && m_dw48C)
            pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_COMMON_END", 1, 0);
        return UpdateSpots(pPlayer, pNPC);
    }
    if (nKind != 0)
        return 0;
    if (pPlayer->GetQuestStatus(m_dwID) == 4)
    {
        pMenu->m_dwPage = 1;
        return ShowOldwoman6Menu(pPlayer, m_dwID, m_pszTalkProgress, &m_apszAnswer[1], 2,
                                 dwHandler);
    }
    if (QuestScript::IsInProgress(pPlayer, m_dwID))
    {
        if (!HasReward(pPlayer))
        {
            BOOL bFirst = pMenu->m_by00 == 0;
            pMenu->m_dwPage = 1;
            const char* apszAnswer[2] = {"SN_TALK_QNO_RM_OLDWOMAN_6_28", "SN_TALK_COMMON_DENY"};
            return ShowOldwoman6Menu(pPlayer, m_dwID,
                                     bFirst ? "SN_TALK_QNO_RM_OLDWOMAN_6_07"
                                            : "SN_TALK_QNO_RM_OLDWOMAN_6_02",
                                     apszAnswer, 2, dwHandler);
        }
        pData->m_byPayStep = 1;
        pPlayer->SaveQuestNow(m_dwID);
        if (CanPayQuest(pPlayer))
        {
            int nResult = pPlayer->ShowRewardWindow(m_dwID, 4, (DWORD)(DWORD_PTR)m_pszTalkReward,
                                                    dwHandler);
            pMenu->m_dwPage = 3;
            return nResult;
        }
        pMenu->m_dwPage = 0;
        return ShowOldwoman6Menu(pPlayer, m_dwID, m_pszTalkFail, &m_apszAnswer[0], 1, dwHandler);
    }
    if (pPlayer->GetQuestStatus(m_dwID) != 2)
        return 0;
    pMenu->m_dwPage = 3;
    return pPlayer->ShowRewardWindow(m_dwID, 4, (DWORD)(DWORD_PTR)m_pszTalkReward, dwHandler);
}

// vf103 (0x8A3E40): 22 minutes; the members' quest data first.
BOOL CQNO_RM_OLDWOMAN_6::CreateInstance(IGObj* pLeader)
{
    return QuestScript::CreatePartyInstance(this, pLeader, 1320000, s_pszOldwoman6Full,
                                            s_pszOldwoman6Item3, TRUE);
}

// vf104 (0x8A4110). Slot 103 is called through the vftable.
int CQNO_RM_OLDWOMAN_6::TryCreateInstance(IGObj* pPlayer)
{
    if (!pPlayer->GetQuestData(m_dwID) || !QuestScript::IsInProgress(pPlayer, m_dwID) ||
        pPlayer->GetTeleportState())
        return 0;
    GOBJ_POSITION pos;
    if (pPlayer->GetWorldID(&pos)->wGameWorldID != 1 || !IsInSharedParty(pPlayer))
        return 0;
    GOBJ_PARTY_INFO info;
    if (pPlayer->GetPartyInfo((DWORD)(DWORD_PTR)&info) &&
        *(const DWORD*)info.ab0D == pPlayer->GetJID())
        CreateInstance(pPlayer);
    return 0;
}

// vf23 (0x8A4260, event 5; the player in the fourth argument). eax: CBasicQuest::OnEvent05's
// without quest data, else the menu context.
int CQNO_RM_OLDWOMAN_6::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
    if (!pData)
        return CBasicQuest::OnEvent05(pObj, nEvent, nKind, pPlayer);
    pData->m_by09 = (BYTE)g_pEventGameServer->GetGameDay();
    pPlayer->SaveQuestNow(m_dwID);
    CBasicQuest::OnEvent05(pObj, nEvent, nKind, pPlayer);
    sQuestMenuContext* pMenu = QuestScript::GetMenuContext(pPlayer);
    pMenu->m_dwPage = 0;
    return (int)(DWORD_PTR)pMenu;
}

// vf29 (0x8A42F0, event 8; group Q069 with CQNO_CA_THIEF_2's 0x8C59A0). The quest data is not
// checked for NULL. eax: slot 63's result when the quest is not ready, else the condition
// block (read by the repeat test).
int CQNO_RM_OLDWOMAN_6::OnEvent08(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(m_dwID);
    pData->m_w0C = 0;
    pData->m_bStarted = 0;
    pData->m_byMissionMask = 0xFF;
    pData->m_byRewardKey = 0;
    pPlayer->SaveQuestNow(m_dwID);
    int nResult = DropQuest(pPlayer, 1);
    if (!m_bReady)
        return nResult;
    UpdateSpots(pPlayer, NULL);
    QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszOldwoman6Item1, pPlayer);
    sQuestCondition* pCond = m_pCondition;
    if (pCond->m_nRepeatMax > 0 && pCond->m_nRepeatLeft < pCond->m_nRepeatMax)
        ++pCond->m_nRepeatLeft;
    return (int)(DWORD_PTR)pCond;
}
