#include "SR_GameServer/Quest/QNO_TQ_STONEBOARD_4.h"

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
#include "SR_GameServer/Quest/QuestTemplates.h"
#include "SR_GameServer/Quest/QuestBase.h"         // COnEventZoneEntered
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // QuestScript::CreatePartyInstance

// QNO_TQ_STONEBOARD_4.cpp: the quest objects of this .obj.

// sub_8DB530 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_STONEBOARD_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_STONEBOARD_2, g_QNO_TQ_STONEBOARD_2, "QNO_TQ_STONEBOARD_2")

// sub_8DE650 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_STONEBOARD_4", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_STONEBOARD_4, g_QNO_TQ_STONEBOARD_4, "QNO_TQ_STONEBOARD_4")

// QNO_TQ_STONEBOARD_4::OnDeadForGeneral1::vf01 (0x8DBCF0; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_STONEBOARD_4, OnDeadForGeneral1, "MOB_QT_TQ_TOMBGENERAL1", "SN_TALK_QNO_TQ_STONEBOARD_4_09")

// QNO_TQ_STONEBOARD_4::OnDeadForGeneral2::vf01 (0x8DBE50; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_STONEBOARD_4, OnDeadForGeneral2, "MOB_QT_TQ_TOMBGENERAL2", "SN_TALK_QNO_TQ_STONEBOARD_4_12")

// QNO_TQ_STONEBOARD_4::OnDeadForGeneral3::vf01 (0x8DBFB0; template Q006).
QUEST_ON_DEAD_FOR_GENERAL(QNO_TQ_STONEBOARD_4, OnDeadForGeneral3, "MOB_QT_TQ_TOMBGENERAL3", "SN_TALK_QNO_TQ_STONEBOARD_4_15")

// QNO_TQ_STONEBOARD_4::OnAfterActivated::vf01 (0x8DBBD0; template Q007).
QUEST_ON_AFTER_ACTIVATED(QNO_TQ_STONEBOARD_4)

// 0xC676B8: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_TQ_STONEBOARD_4::g_InstanceWorld = { 1, 1 };

// QNO_TQ_STONEBOARD_4::OnInstanceInvitaionAnswered::vf01 (0x8DBAB0; template Q011).
QUEST_ON_INSTANCE_INVITATION_ANSWERED_PARTY(QNO_TQ_STONEBOARD_4)

// ReturnConst_3 (0x8DBAA0; C127): COnEventZoneEntered::Handle (QuestBase.h).
int COnEventZoneEntered::Handle(CGameEventArg* /*pArg*/)
{
    return 3;
}

// ---------------------------------------------------------------------------------------------
// CQNO_TQ_STONEBOARD_4's slots (C127).

namespace
{
const char* const s_pszStone4Item1 = "ITEM_QNO_TQ_STONEBOARD_4_01";
const char* const s_pszStone4Item2 = "ITEM_QNO_TQ_STONEBOARD_4_02";
const char* const s_pszStone4Item3 = "ITEM_QNO_TQ_STONEBOARD_4_03";
const char* const s_pszStone4Full = "SN_TALK_QNO_TQ_STONEBOARD_4_29";

inline void SendStone4Message(IGObj* pPlayer, const char* pszText)
{
    pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)pszText, 1, 0);
}

// A place of the range check (+0A is not set in the binary; 0 here).
inline void SetStone4Place(GOBJ_PLACE* pPlace, WORD wRegionID, float x, float y, float z)
{
    pPlace->dw00 = 0;
    pPlace->dw04 = 0;
    pPlace->wRegionID = wRegionID;
    pPlace->w0A = 0;
    pPlace->x = x;
    pPlace->y = y;
    pPlace->z = z;
}
}  // namespace

// vf55 (0x8DE6C0). The stores in the binary's order; without the instance world (or one that is
// not of type 1) 0 before the handler and the mission.
int CQNO_TQ_STONEBOARD_4::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_TQ_STONEBOARD_3"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 90;
    m_pCondition->m_nMinLevel = 80;
    m_pCondition->m_dwFlags |= 0x10000;
    m_by2E = 0;
    m_bRetryAfterDrop = 1;
    m_pCondition->m_byTimerKind = 2;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_SHAMAN";
    m_by56C = 1;
    const RefGameWorld* pWorld;
    {
        std::string strWorld("INS_QNO_TQ_STONEBOARD_4");
        if (!g_pGameReferenceData)
            BSAssertFail();
        pWorld = ((CReferenceData*)g_pGameReferenceData)->FindGameWorldByCodeName(strWorld);
    }
    if (!pWorld || pWorld->Type != 1)
        return 0;
    m_570.wValue = (WORD)pWorld->ID;
    m_570.wSet = 1;
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_TQ_STONEBOARD_4::OnSetupQuest,
                                             &m_HandlerLinks);
    QNO_TQ_STONEBOARD_4::g_InstanceWorld.wGameWorldID = (WORD)pWorld->ID;
    QNO_TQ_STONEBOARD_4::g_InstanceWorld.wRegionID = 1;
    m_vecNPC2.push_back(std::string("NPC_CH_SHAMAN"));
    m_dw484 = 1;
    sQuestMission2* pKill = new sQuestMission2;
    pKill->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pKill->m_dw04 = m_dwID;
    pKill->m_by08 = 0;
    pKill->m_dw09 = QUEST_MISSION_KILL_MONSTER;
    pKill->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_TQ_STONEBOARD_4_01";
    pKill->m_nMonsterCount = 1;
    pKill->m_adwMonster[0] = (DWORD)(DWORD_PTR)"MOB_QT_TQ_TOMBGENERAL4";
    pKill->m_dw149 = 1;
    m_vecMission.push_back(pKill);
    m_pszTalkReward = "SN_TALK_QNO_TQ_STONEBOARD_4_20";
    m_pszTalkParty = "SN_TALK_QNO_TQ_STONEBOARD_4_20";
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_CH_SHAMAN_QS";
    m_pszTalkProgress = "SN_TALK_QNO_TQ_STONEBOARD_4_01";
    m_pszTalkAccept = "SN_TALK_QNO_TQ_STONEBOARD_4_02";
    m_pszTalkNoReward = "SN_TALK_QNO_TQ_STONEBOARD_4_05";
    m_pszTalkCannot = "SN_TALK_QNO_TQ_STONEBOARD_4_06";
    m_pszTalkFail = "SN_TALK_QNO_TQ_STONEBOARD_4_07";
    m_pszChatDeliver = "SN_TALK_QNO_TQ_STONEBOARD_4_21";
    m_pszChatComplete = "SN_TALK_QNO_TQ_STONEBOARD_4_22";
    return LoadReward(m_dwID, 0) && RegisterAtItem(s_pszStone4Item3) != 0;
}

// vf24 (0x8DEA40; player, event, kind, the monster; group Q083 with CQNO_TQ_ORNAMENT_4's
// 0x8DA060). As CQNO_RM_OLDWOMAN_6::OnEvent04: a counted kill marks the missions (100),
// completes the quest and updates the result of mission kind 4; while the player holds _01 it
// and _03 are removed and _02 given (a failed AddItem_EXT is logged with the JID). eax: 0
// without quest data or party, else the handler vector (the loop's end test).
int CQNO_TQ_STONEBOARD_4::OnEvent04(IGObj* pPlayer, int nEvent, int nKind, IGObj* pMob)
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
        if (QuestScript::InquireItem(pPlayer, s_pszStone4Item1, 2, (DWORD)-1))
        {
            DWORD dwResult = 0;
            QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszStone4Item1, pPlayer);
            QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszStone4Item3, pPlayer);
            pPlayer->AddItem_EXT(0, s_pszStone4Item2, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
            if ((WORD)dwResult != 1)
                g_pEventGameServer->Log(0x2000000, "Failed to add item to player [JID: %d]",
                                        pPlayer->GetJID());
        }
    }
    return (int)(DWORD_PTR)&m_vecMissionHandler;
}

// vf22 (0x8DEC80; pNPC, event, the answer kind, player). One NPC (handler 0). Kind 0: status 4
// the progress page 1 in a valid party (slot 90), else the party text (page 2); in progress
// without a reward: holding _01 the "cannot" text, else once a game day (the BYTE m_by09
// against the WORD of the day) the page 20; with a reward the reward window (page 3) or the
// fail text; status 2 the reward window. Kind 2: status 4 page 1 accepts with two free slots
// (_01 and _03 given, the accept page 30 with the answer "_03", the game day); else by page.
// eax: the call results; the paths the binary leaves without a call return 0.
int CQNO_TQ_STONEBOARD_4::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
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
            if (CheckParty(pPlayer))
            {
                pMenu->m_dwPage = 1;
                return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkProgress, &m_apszAnswer[1],
                                             2, dwHandler);
            }
            pMenu->m_dwPage = 2;
            return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkParty, &m_apszAnswer[0], 1,
                                         dwHandler);
        }
        if (QuestScript::IsInProgress(pPlayer, m_dwID))
        {
            if (!HasReward(pPlayer))
            {
                if (QuestScript::InquireItem(pPlayer, s_pszStone4Item1, 2, (DWORD)-1))
                {
                    pMenu->m_dwPage = 0;
                    return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkCannot,
                                                 &m_apszAnswer[0], 1, dwHandler);
                }
                WORD wDay = (WORD)g_pEventGameServer->GetGameDay();
                if (pData->m_by09 == wDay)
                {
                    pMenu->m_dwPage = 0;
                    return QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_TQ_STONEBOARD_4_11",
                                                 &m_apszAnswer[0], 1, dwHandler);
                }
                pMenu->m_dwPage = 20;
                const char* pszAnswer = "SN_TALK_QNO_TQ_STONEBOARD_4_17";
                QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_TQ_STONEBOARD_4_11", &pszAnswer,
                                      1, dwHandler);
                pData->m_by09 = (BYTE)wDay;
                return pPlayer->SaveQuestNow(m_dwID);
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
            return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkFail, &m_apszAnswer[0], 1,
                                         dwHandler);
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
        DWORD dwSlots = 0;
        if ((BYTE)pPlayer->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)&dwSlots) < 2)
            return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkFail, &m_apszAnswer[0], 1,
                                         dwHandler);
        DWORD dwResult = 0;
        pPlayer->AddItem_EXT(0, s_pszStone4Item1, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
        if ((WORD)dwResult == 1)
            pPlayer->AddItem_EXT(0, s_pszStone4Item3, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
        if ((WORD)dwResult != 1)
            return g_pEventGameServer->Log(0x2000000, "Failed to add item to player [JID: %d]",
                                           pPlayer->GetJID());
        if (pPlayer->PrepareQuestData(m_dwID, 0, 0) != 1)
            return 0;
        StartQuest(pPlayer);
        pMenu->m_dwPage = 30;
        const char* pszAnswer = "SN_TALK_QNO_TQ_STONEBOARD_4_03";
        QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkAccept, &pszAnswer, 1, dwHandler);
        sBasicQuestData* pNew = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
        if (!pNew)
            return 0;
        pNew->m_by09 = (BYTE)g_pEventGameServer->GetGameDay();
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
        pData->m_by09 = (BYTE)g_pEventGameServer->GetGameDay();
        pPlayer->SaveQuestNow(m_dwID);
        pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)m_pszChatDeliver, 1, 0);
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
        if (!PayQuest(pPlayer, pNPC, 1))
        {
            g_pEventGameServer->Log(0x2000000, "fail pay quest : %s[%d] -> %s",
                                    m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
            break;
        }
        QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszStone4Item2, pPlayer);
        bPaid = TRUE;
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
        pMenu->m_dwPage = 10;
        return QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_TQ_STONEBOARD_4_18",
                                     &m_apszAnswer[0], 1, dwHandler);
    case 30:
        pMenu->m_dwPage = 2;
        return QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_TQ_STONEBOARD_4_04",
                                     &m_apszAnswer[0], 1, dwHandler);
    default:
        break;
    }
    pPlayer->TerminateMenu();
    if (bPaid && m_dw48C)
        SendStone4Message(pPlayer, "SN_TALK_COMMON_END");
    return UpdateSpots(pPlayer, pNPC);
}

// vf103 (0x8DF3A0): 32 minutes; the members' quest data first; a member without an earlier run
// needs _01 and _03. The binary returns a char.
BOOL CQNO_TQ_STONEBOARD_4::CreateInstance(IGObj* pLeader)
{
    return QuestScript::CreatePartyInstance(this, pLeader, 1920000, s_pszStone4Full,
                                            s_pszStone4Item1, TRUE, s_pszStone4Item3);
}

// vf01 (0x8DF690; player, item). Both range checks are made before the test. The leader's slot
// 103 result is not read. Always 0.
int CQNO_TQ_STONEBOARD_4::CheckRaise(DWORD dwPlayer, DWORD dwItem)
{
    IGObj* pPlayer = (IGObj*)(DWORD_PTR)dwPlayer;
    IGObj* pItem = (IGObj*)(DWORD_PTR)dwItem;
    if (g_pEventGameServer->CompareText(s_pszStone4Item3, pItem->GetCodeName()))
        return 0;
    if (!pPlayer->GetQuestData(m_dwID) || !QuestScript::IsInProgress(pPlayer, m_dwID) ||
        pPlayer->GetTeleportState())
        return 0;
    GOBJ_POSITION pos;
    if (pPlayer->GetWorldID(&pos)->wGameWorldID != 1)
        return 0;
    if (!QuestScript::InquireItem(pPlayer, s_pszStone4Item1, 2, (DWORD)-1) ||
        !QuestScript::InquireItem(pPlayer, s_pszStone4Item3, 2, (DWORD)-1))
        return 0;
    GOBJ_PLACE placePlayer;
    GOBJ_PLACE placeTomb1;
    GOBJ_PLACE placeTomb2;
    SetStone4Place(&placePlayer, 0, 0.0f, 0.0f, 0.0f);
    SetStone4Place(&placeTomb1, 0, 0.0f, 0.0f, 0.0f);
    SetStone4Place(&placeTomb2, 0, 0.0f, 0.0f, 0.0f);
    GetObjPlace(pPlayer, &placePlayer);
    SetStone4Place(&placeTomb1, 0x8007, -3.0f, 11.0f, 674.0f);
    SetStone4Place(&placeTomb2, 0x8007, 2.0f, 11.0f, 1090.0f);
    BOOL bNear1 = g_pEventGameServer->IsInRange(&placePlayer, &placeTomb1, 600);
    BOOL bNear2 = g_pEventGameServer->IsInRange(&placePlayer, &placeTomb2, 600);
    if (!bNear1 && !bNear2)
    {
        SendStone4Message(pPlayer, "SN_TALK_QNO_TQ_STONEBOARD_4_25");
        return 0;
    }
    if (!IsInSharedParty(pPlayer))
    {
        SendStone4Message(pPlayer, "SN_TALK_QNO_TQ_STONEBOARD_4_23");
        return 0;
    }
    GOBJ_PARTY_INFO info;
    if (pPlayer->GetPartyInfo((DWORD)(DWORD_PTR)&info))
    {
        if (*(const DWORD*)info.ab0D != pPlayer->GetJID())
        {
            SendStone4Message(pPlayer, "SN_TALK_QNO_TQ_STONEBOARD_4_24");
            return 0;
        }
        CreateInstance(pPlayer);
    }
    return 0;
}

// vf23 (0x8DF9A0, event 5; the player in the fourth argument). Not ready: BSAssertFail's eax; a
// kind other than 0 asserts and goes on. eax: CBasicQuest::OnEvent05's without quest data, the
// quest block reset's, or the condition block.
int CQNO_TQ_STONEBOARD_4::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    sBasicQuestData* pData = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
    sQuestMenuContext* pMenu = QuestScript::GetMenuContext(pPlayer);
    if (!pData)
        return CBasicQuest::OnEvent05(pObj, nEvent, nKind, pPlayer);
    if (!m_bReady)
        return BSAssertFail();
    if (nKind)
    {
        BSAssertFail();
    }
    else
    {
        StartQuest(pPlayer);
        pMenu->m_dwPage = 30;
        const char* pszAnswer = "SN_TALK_QNO_TQ_STONEBOARD_4_03";
        QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkAccept, &pszAnswer, 1, m_adwNPCHandler01[0]);
        sBasicQuestData* pNew = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
        if (pNew)
        {
            pNew->m_by09 = (BYTE)g_pEventGameServer->GetGameDay();
            pPlayer->SaveQuestNow(m_dwID);
        }
    }
    if ((GetMissionKinds(pPlayer) & 1) || (GetMissionKinds(pPlayer) & 4) ||
        (GetMissionKinds(pPlayer) & 8) || m_pCondition->m_byResetBlock == 1)
        return pPlayer->ResetQuestBlock();
    return (int)(DWORD_PTR)m_pCondition;
}

// vf29 (0x8DFAE0, event 8; group Q084 with CQNO_TQ_ORNAMENT_4's 0x8DAFE0; the shape of group
// Q069 with three items). The quest data is not checked for NULL. eax: slot 63's result when
// the quest is not ready, else the condition block (read by the repeat test).
int CQNO_TQ_STONEBOARD_4::OnEvent08(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    sBasicQuestData* pData = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
    pData->m_w0C = 0;
    pData->m_bStarted = 0;
    pData->m_byMissionMask = 0xFF;
    pData->m_byRewardKey = 0;
    pPlayer->SaveQuestNow(m_dwID);
    int nResult = DropQuest(pPlayer, 1);
    if (!m_bReady)
        return nResult;
    UpdateSpots(pPlayer, NULL);
    QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszStone4Item1, pPlayer);
    QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszStone4Item2, pPlayer);
    QuestScript_RemoveItems((DWORD)(DWORD_PTR)s_pszStone4Item3, pPlayer);
    sQuestCondition* pCond = m_pCondition;
    if (pCond->m_nRepeatMax > 0 && pCond->m_nRepeatLeft < pCond->m_nRepeatMax)
        ++pCond->m_nRepeatLeft;
    return (int)(DWORD_PTR)pCond;
}
