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

// QNO_TQ_BAEKRYOUNG_16.cpp: the quest objects of this .obj (C128: CQNO_TQ_BAEKRYOUNG_17's slots; C133:
// CQNO_TQ_BAEKRYOUNG_13 / 16).

// sub_8F2E10 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_2, g_QNO_CH_HWAN_1_2, "QNO_CH_HWAN_1_2")

// sub_8E4A80 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_TQ_BAEKRYOUNG_12", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_TQ_BAEKRYOUNG_12, g_QNO_TQ_BAEKRYOUNG_12, "QNO_TQ_BAEKRYOUNG_12")

namespace
{
const char* const s_pszBaek11Item = "ITEM_QNO_TQ_BAEKRYEONG_11_03";
const char* const s_pszBaek12Item = "ITEM_QNO_TQ_BAEKRYEONG_12_01";
}  // namespace

// vf55 (0x8E4AF0; C138). The stores in the binary's order: the change mission (kind 10: 100
// _12_01 from _11_03), the NPC mission (kind 4, bit 1: 100 _11_03 at NPC_CH_GENARAL_SP), the kill
// mission (kind 2, bit 2: MOB_TQ_SNAKEMAN, +149 100), the texts and the reward (slot 95 with 1).
int CQNO_TQ_BAEKRYOUNG_12::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_TQ_BAEKRYOUNG_11"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 99;
    m_pCondition->m_nMinLevel = 89;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_GENARAL_SP";
    m_vecNPC2.push_back(std::string("NPC_CH_GENARAL_SP"));
    m_dw484 = 3;
    sQuestMission10* pChange = new sQuestMission10;
    pChange->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pChange->m_dw04 = m_dwID;
    pChange->m_by08 = 0;
    pChange->m_dw09 = QUEST_MISSION_CHANGE_ITEM;
    pChange->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_TQ_BAEKRYOUNG_12_01";
    pChange->m_dwItem2CodeName = (DWORD)(DWORD_PTR)s_pszBaek11Item;
    pChange->m_dw19 = 100;
    pChange->m_dwItemCodeName = (DWORD)(DWORD_PTR)s_pszBaek12Item;
    m_vecMission.push_back(pChange);
    sQuestMission4* pBring = new sQuestMission4;
    pBring->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pBring->m_dw04 = m_dwID;
    pBring->m_by08 = 1;
    pBring->m_dw09 = QUEST_MISSION_GATHER_FROM_NPC;
    pBring->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_TQ_BAEKRYOUNG_12_01";
    pBring->m_adw19[0] = 1;
    pBring->m_dw15 = (DWORD)(DWORD_PTR)"NPC_CH_GENARAL_SP";
    pBring->m_adw45[0] = (DWORD)(DWORD_PTR)s_pszBaek11Item;
    pBring->m_adw19[1] = 100;
    pBring->m_dw6D = 0;
    m_vecMission.push_back(pBring);
    sQuestMission2* pKill = new sQuestMission2;
    pKill->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pKill->m_dw04 = m_dwID;
    pKill->m_by08 = 2;
    pKill->m_dw09 = QUEST_MISSION_KILL_MONSTER;
    pKill->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_TQ_BAEKRYOUNG_12_01";
    pKill->m_nMonsterCount = 1;
    pKill->m_adwMonster[0] = (DWORD)(DWORD_PTR)"MOB_TQ_SNAKEMAN";
    pKill->m_dw149 = 100;
    pKill->m_dw14E = 0;
    m_vecMission.push_back(pKill);
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_CH_GENARAL_SP_QS";
    m_pszTalkProgress = "SN_TALK_QNO_TQ_BAEKRYEONG_12_01";
    m_pszTalkAccept = "SN_TALK_QNO_TQ_BAEKRYEONG_12_02";
    m_pszTalkNoReward = "SN_TALK_QNO_TQ_BAEKRYEONG_12_03";
    m_pszTalkCannot = "SN_TALK_QNO_TQ_BAEKRYEONG_12_04";
    m_pszTalkFail = "SN_TALK_QNO_TQ_BAEKRYEONG_12_05";
    m_pszTalkReward = "SN_TALK_QNO_TQ_BAEKRYEONG_12_06";
    m_pszChatComplete = "SN_TALK_QNO_TQ_BAEKRYEONG_12_07";
    return LoadReward(m_dwID, 1) != 0;
}

// sub_8E4E70 (C138; player in esi, the quest pushed). With quest data and status 7 / 8, below 100
// _12_01 and holding _11_03: one _11_03 of its first stack deleted as a test (DelItem_EXT with
// 1), one _12_01 given, then the _11_03 deleted (the same slot); slot 69 (0, 0) and 1. A failed
// test or deletion asserts (0); a failed give returns 0. One result DWORD serves the three calls.
int CQNO_TQ_BAEKRYOUNG_12::ExchangeKillItem(IGObj* pPlayer)
{
    if (!pPlayer->GetQuestData(m_dwID) ||
        (pPlayer->GetQuestStatus(m_dwID) != 7 && pPlayer->GetQuestStatus(m_dwID) != 8))
        return 0;
    DWORD dwResult = 0;
    if ((unsigned int)QuestScript::InquireItem(pPlayer, s_pszBaek12Item, 2, (DWORD)-1) >= 100 ||
        !QuestScript::InquireItem(pPlayer, s_pszBaek11Item, 2, (DWORD)-1))
        return 0;
    int nSlot = QuestScript::InquireItem(pPlayer, s_pszBaek11Item, 0, (DWORD)-1);
    pPlayer->DelItem_EXT(0, (DWORD)nSlot, 1, (DWORD)(DWORD_PTR)&dwResult, 0, 1);
    if ((WORD)dwResult != 1)
    {
        BSAssertFail();
        return 0;
    }
    pPlayer->AddItem_EXT(0, s_pszBaek12Item, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
    if ((WORD)dwResult != 1)
        return 0;
    pPlayer->DelItem_EXT(0, (DWORD)nSlot, 1, (DWORD)(DWORD_PTR)&dwResult, 0, 0);
    if ((WORD)dwResult != 1)
    {
        BSAssertFail();
        return 0;
    }
    CheckComplete(pPlayer, 0, 0, NULL, 0);
    return 1;
}

// vf24 (0x8E4FC0; C138; player, event, kind, the monster). The party condition (slot 90; its 0
// returned), then CQNO_CA_GORIA_2::OnEvent04's loop (diffed): every kill mission whose handler
// counts the kill runs the item exchange (0 ends the slot with 0; no mission result). eax: the
// handler vector.
int CQNO_TQ_BAEKRYOUNG_12::OnEvent04(IGObj* pPlayer, int nEvent, int nKind, IGObj* pMob)
{
    int nResult = CheckParty(pPlayer);
    if (!nResult)
        return nResult;
    unsigned int nMission = 0;
    for (std::vector<CMissionBase*>::iterator it = m_vecMissionHandler.begin();
         it != m_vecMissionHandler.end(); ++it, ++nMission)
    {
        if (m_vecMission.at(nMission)->m_dw09 != QUEST_MISSION_KILL_MONSTER)
            continue;
        if (!(*it)->OnEvent(m_vecMission.at(nMission), pPlayer, nEvent, nKind, pMob))
            continue;
        if (!ExchangeKillItem(pPlayer))
            return 0;
    }
    return (int)(DWORD_PTR)&m_vecMissionHandler;
}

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

// 0xC8273C: the quest ID of QNO_TQ_BAEKRYOUNG_14 (C138).
DWORD QNO_TQ_BAEKRYEOUNG_14::g_dwQuestID;

// QNO_TQ_BAEKRYEOUNG_14::OnSetupQuest::vf01 (0x8E8110; C138). {player, quest ID}: the quest's ID
// looked up once (with a quest server; "QNO_TQ_BAEKRYOUNG_14"); another quest, a player without
// quest data or with a status other than 1 / 7 / 8, or without handlers: 2. Else the player's
// handlers get an OnEnterWorld (kind 0, event 3) and an OnInstanceInvitaionAnswered (kind 1,
// event 24). 0.
int QNO_TQ_BAEKRYEOUNG_14::OnSetupQuest::Handle(CGameEventArg* pArg)
{
    IGObj* pPlayer = NULL;
    DWORD dwQuestID = 0;
    pArg->Read(&pPlayer, 4);
    pArg->Read(&dwQuestID, 4);
    DWORD dwID = QNO_TQ_BAEKRYEOUNG_14::g_dwQuestID;
    if (g_pEventGameServer && !QNO_TQ_BAEKRYEOUNG_14::g_dwQuestID)
    {
        dwID = g_pEventGameServer->GetQuestIDByCodeName("QNO_TQ_BAEKRYOUNG_14");
        QNO_TQ_BAEKRYEOUNG_14::g_dwQuestID = dwID;
    }
    if (dwID != dwQuestID)
        return 2;
    if (!pPlayer->GetQuestData(dwID) ||
        (pPlayer->GetQuestStatus(QNO_TQ_BAEKRYEOUNG_14::g_dwQuestID) != 1 &&
         pPlayer->GetQuestStatus(QNO_TQ_BAEKRYEOUNG_14::g_dwQuestID) != 7 &&
         pPlayer->GetQuestStatus(QNO_TQ_BAEKRYEOUNG_14::g_dwQuestID) != 8))
        return 2;
    CEventHandlers* pHandlers = pPlayer->GetEventHandlers();
    if (!pHandlers)
        return 2;
    pHandlers->AddHandler(0, 3, new QNO_TQ_BAEKRYEOUNG_14::OnEnterWorld, NULL);
    pHandlers->AddHandler(1, 24, new QNO_TQ_BAEKRYEOUNG_14::OnInstanceInvitaionAnswered, NULL);
    return 0;
}

// QNO_TQ_BAEKRYEOUNG_14::OnEnterWorld::vf01 (0x8E7C60; C138).
QUEST_ON_ENTER_WORLD_SCRIPT_B14(QNO_TQ_BAEKRYEOUNG_14)

// QNO_TQ_BAEKRYEOUNG_14::OnLeaveWorld::vf01 (0x8E7BC0; C138). {player}: 2 when the player is not in
// the quest's instance world; else the handler unlinks itself: 0 at steps 0 .. 6, else 2.
int QNO_TQ_BAEKRYEOUNG_14::OnLeaveWorld::Handle(CGameEventArg* pArg)
{
    IGObj* pPlayer = NULL;
    pArg->Read(&pPlayer, 4);
    GOBJ_POSITION pos;
    if (pPlayer->GetWorldID(&pos)->wGameWorldID != QNO_TQ_BAEKRYEOUNG_14::g_InstanceWorld.wGameWorldID)
        return 2;
    DWORD dwStep = *(DWORD*)pPlayer->GetWorldLayerData("QNO_TQ_BAEKRYEOUNG_14_Step");
    Unlink();
    return dwStep <= 6 ? 0 : 2;
}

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

// QNO_TQ_BAEKRYEOUNG_13::OnSetupQuest::vf01 (0x8E5DB0; C138; the code name QNO_TQ_BAEKRYOUNG_13).
QUEST_ON_SETUP_INSTANCE_NAMED(QNO_TQ_BAEKRYEOUNG_13, "QNO_TQ_BAEKRYOUNG_13")

// QNO_TQ_BAEKRYEOUNG_13::OnEnterWorld::vf01 (0x8E5820; C138): with an OnAfterActivated (kind 1,
// event 23).
QUEST_ON_ENTER_WORLD_SCRIPT(QNO_TQ_BAEKRYEOUNG_13,
    m_pHandlers->AddHandler(1, 23, new QNO_TQ_BAEKRYEOUNG_13::OnAfterActivated, NULL))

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

// ---------------------------------------------------------------------------------------------
// CQNO_TQ_BAEKRYOUNG_13's slots (C133 porter).

namespace
{
const char* const s_pszBaek13Item = "ITEM_QNO_TQ_BAEKRYEONG_13_01";
}  // namespace

// vf55 (0x8E6110). The stores in the binary's order; the instance world (type 1) is needed.
int CQNO_TQ_BAEKRYOUNG_13::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_TQ_BAEKRYOUNG_12"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 99;
    m_pCondition->m_nMinLevel = 89;
    m_pCondition->m_byTimerKind = 2;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 2;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_GENARAL_SP";
    m_pNPCList->m_apszNPC[1] = "NPC_CH_QT_FLAMEMASTER";
    m_by56C = 1;
    const RefGameWorld* pWorld;
    {
        std::string strWorld("INS_QNO_TQ_BAEKRYEONG_13");
        if (!g_pGameReferenceData)
            BSAssertFail();
        pWorld = ((CReferenceData*)g_pGameReferenceData)->FindGameWorldByCodeName(strWorld);
    }
    if (!pWorld || pWorld->Type != 1)
        return 0;
    m_570.wValue = (WORD)pWorld->ID;
    m_570.wSet = 1;
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_TQ_BAEKRYEOUNG_13::OnSetupQuest,
                                             &m_HandlerLinks);
    QNO_TQ_BAEKRYEOUNG_13::g_InstanceWorld.wGameWorldID = (WORD)pWorld->ID;
    QNO_TQ_BAEKRYEOUNG_13::g_InstanceWorld.wRegionID = 1;
    m_vecNPC2.push_back(std::string("NPC_CH_QT_FLAMEMASTER"));
    m_dw484 = 1;
    sQuestMission3* pDeliver = new sQuestMission3;
    pDeliver->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pDeliver->m_dw09 = QUEST_MISSION_DELIVER_ITEM;
    pDeliver->m_dw04 = m_dwID;
    pDeliver->m_by08 = 0;
    pDeliver->m_dw15 = (DWORD)(DWORD_PTR)"NPC_CH_QT_FLAMEMASTER";
    pDeliver->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_TQ_BAEKRYOUNG_13_01";
    pDeliver->m_by19 = 1;
    pDeliver->m_adw1A[0] = 1;
    pDeliver->m_adw42[0] = (DWORD)(DWORD_PTR)s_pszBaek13Item;
    pDeliver->m_by110 = 1;
    pDeliver->m_adwC0[0] = (DWORD)(DWORD_PTR)"SN_TALK_QNO_TQ_BAEKRYEONG_13_08";
    m_vecMission.push_back(pDeliver);
    m_adwTalkMenuTitle[0] = (DWORD)(DWORD_PTR)"SN_NPC_CH_GENARAL_SP_QS";
    m_adwTalkMenuTitle[1] = (DWORD)(DWORD_PTR)"SN_NPC_CH_QT_FLAMEMASTER_QS";
    m_pszTalkProgress = "SN_TALK_QNO_TQ_BAEKRYEONG_13_01";
    m_pszTalkAccept = "SN_TALK_QNO_TQ_BAEKRYEONG_13_02";
    m_pszTalkNoReward = "SN_TALK_QNO_TQ_BAEKRYEONG_13_04";
    m_pszTalkFail = "SN_TALK_QNO_TQ_BAEKRYEONG_13_12";
    return LoadReward(m_dwID, 0) != 0;
}

// sub_8E6440 (slot 22, folded with five other quests; this .obj by address).
int CQNO_TQ_BAEKRYOUNG_13::OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer)
{
    return QuestScript::TwoNPCTalk(this, pNPC, nEvent, nKind, pPlayer);
}

// vf28 (0x8E6C40, event 7; group Q087 with CQNO_TQ_BAEKRYOUNG_16's 0x8EC200).
int CQNO_TQ_BAEKRYOUNG_13::OnEvent07(IGObj* pObj, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return pObj->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_QNO_TQ_BAEKRYEONG_13_09", 1, 0);
}

// sub_8FA980 (slot 29, folded; QNO_EU_HWAN_1_1.cpp).
int CQNO_TQ_BAEKRYOUNG_13::OnEvent08(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::ResetDialogQuest(this, pPlayer, NULL);
}

// sub_8E3FB0 (slot 43, folded; QNO_TQ_BAEKRYOUNG_10.cpp).
int CQNO_TQ_BAEKRYOUNG_13::OnEvent26(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* pOther)
{
    return QuestScript::KeepEvent26Value(this, pPlayer, pOther);
}

// vf103 (0x8E64C0; pNPC, event, the answer kind, player; from the asm, Hex-Rays lost the
// arguments). One handler (0). Kind 0: status 4 the progress page with accept / deny (page 1);
// running: "SN_TALK_QNO_TQ_BAEKRYEONG_10_15" (sic, quest 10's text) with the answer "_03"
// (page 0; HasReward is asked and not read: both branches show the same menu); status 2 the
// accept text with "_03" / deny (page 0). Kind 1: the spots. Kind 2, status 4: page 1 accept
// (response 5) gives _01 with a free slot (else the fail text; a failed AddItem_EXT is logged
// and ends) and starts the quest (the accept text), another answer the no-reward text; page 2
// closes and the spots. Kind 2 otherwise: page 0 with the answer 5 deletes one _01 (its slot;
// a failure asserts, is logged and ends), marks the teleport position and enters the instance
// (slot 106); page 2 only closes the menu; then closed and the spots. The binary returns void:
// eax is the last call's here (0 where it ends on a test).
int CQNO_TQ_BAEKRYOUNG_13::OnFirstNPCTalk(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    if (!m_bReady)
        return 0;
    sQuestMenuContext* pMenu = QuestScript::GetMenuContext(pPlayer);
    pPlayer->GetQuestData(m_dwID);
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
            HasReward(pPlayer);
            pMenu->m_dwPage = 0;
            const char* pszAnswer = "SN_TALK_QNO_TQ_BAEKRYEONG_13_03";
            return QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_TQ_BAEKRYEONG_10_15", &pszAnswer,
                                         1, dwHandler);
        }
        if (pPlayer->GetQuestStatus(m_dwID) != 2)
            return 0;
        pMenu->m_dwPage = 0;
        const char* apszAnswer[2] = { "SN_TALK_QNO_TQ_BAEKRYEONG_13_03", "SN_TALK_COMMON_DENY" };
        return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkAccept, apszAnswer, 2, dwHandler);
    }
    if (nKind == 1)
        return UpdateSpots(pPlayer, pNPC);
    if (nKind != 2)
        return 0;
    DWORD dwPage = pMenu->m_dwPage;
    if (pPlayer->GetQuestStatus(m_dwID) == 4)
    {
        if (dwPage == 1)
        {
            DWORD dwResponse = pMenu->m_dwResponse;
            pMenu->m_dwPage = 2;
            if (dwResponse != 5)
                return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkNoReward, &m_apszAnswer[0], 1,
                                             dwHandler);
            // The FindEmptySlotNum count and the AddItem_EXT result share one DWORD (the
            // argument slot of pNPC in the binary; IDA's sp delta is off by 0x10 at the push).
            DWORD dwResult = 0;
            if (!pPlayer->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)&dwResult))
                return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkFail, &m_apszAnswer[0], 1,
                                             dwHandler);
            pPlayer->AddItem_EXT(0, s_pszBaek13Item, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
            if ((WORD)dwResult != 1)
                return g_pEventGameServer->Log(0x2000000, "Failed to add item to player [JID: %d]",
                                               pPlayer->GetJID());
            int nResult = pPlayer->PrepareQuestData(m_dwID, 0, 0);
            if (nResult != 1)
                return nResult;
            StartQuest(pPlayer);
            return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkAccept, &m_apszAnswer[0], 1,
                                         dwHandler);
        }
        if (dwPage != 2)
            return 0;
        pPlayer->TerminateMenu();
        return UpdateSpots(pPlayer, pNPC);
    }
    if (dwPage == 0)
    {
        DWORD dwResponse = pMenu->m_dwResponse;
        pMenu->m_dwPage = 2;
        if (dwResponse == 5)
        {
            pPlayer->TerminateMenu();
            int nSlot = QuestScript::InquireItem(pPlayer, s_pszBaek13Item, 0, 0);
            if (QuestScript::DeleteItem(pPlayer, nSlot, 1, 0) != 1)
            {
                BSAssertFail();
                return g_pEventGameServer->Log(0x2000000, "fail Delete Item : %s[%d] -> %s",
                                               m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
            }
            pPlayer->SaveCurPosAsLastTelPosition();
            EnterInstance(pPlayer);
        }
        else
        {
            pPlayer->TerminateMenu();
        }
    }
    else if (dwPage == 2)
    {
        pPlayer->TerminateMenu();
        return 0;
    }
    pPlayer->TerminateMenu();
    return UpdateSpots(pPlayer, pNPC);
}

// vf104 (0x8E6900; pNPC, event, the answer kind, player; checked in the asm). Kind 0: running
// with a reward the pay step 1 and the reward window "_08" (handler 0, page 3). Kind 2 (any
// page and status): the pay step 1, saved, slot 65 with 1; paid: "_09", else logged (or
// "don`t have QuestData" without quest data). The binary returns void: eax is the last call's
// here (0 where it ends on a test).
int CQNO_TQ_BAEKRYOUNG_13::OnSecondNPCTalk(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    if (!m_bReady)
        return 0;
    sQuestMenuContext* pMenu = QuestScript::GetMenuContext(pPlayer);
    sBasicQuestData* pData = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
    if (nKind == 0)
    {
        if (!QuestScript::IsInProgress(pPlayer, m_dwID) || !HasReward(pPlayer))
            return 0;
        pData->m_byPayStep = 1;
        pPlayer->SaveQuestNow(m_dwID);
        int nResult = pPlayer->ShowRewardWindow(m_dwID, 4,
                                                (DWORD)(DWORD_PTR)"SN_TALK_QNO_TQ_BAEKRYEONG_13_08",
                                                m_adwNPCHandler01[0]);
        pMenu->m_dwPage = 3;
        return nResult;
    }
    if (nKind != 2)
        return 0;
    sBasicQuestData* pPay = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
    if (!pPay)
        return g_pEventGameServer->Log(0x2000000,
                                       "fail pay quest. because don`t have QuestData : %d[%d] - >%s",
                                       m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
    pPay->m_byPayStep = 1;
    pPlayer->SaveQuestNow(m_dwID);
    if (!PayQuest(pPlayer, pNPC, 1))
        return g_pEventGameServer->Log(0x2000000, "fail pay quest : %s[%d] -> %s",
                                       m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
    return pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_QNO_TQ_BAEKRYEONG_13_09", 1, 0);
}

// vf105 (0x8E6AD0, group Q044): one minute.
BOOL CQNO_TQ_BAEKRYOUNG_13::CreateInstance(IGObj* pPlayer)
{
    return QuestScript::CreateInstanceUnchecked(this, pPlayer, 60000);
}

// vf106 (0x8E6BB0, group Q086 with sub_902360): the instance by slot 105.
int CQNO_TQ_BAEKRYOUNG_13::EnterInstance(IGObj* pPlayer)
{
    return QuestScript::RaiseInstance(this, pPlayer);
}

// ---------------------------------------------------------------------------------------------
// CQNO_TQ_BAEKRYOUNG_15's slots (C135).

// vf55 (0x8E9BB0). The stores in the binary's order: the instance world INS_QNO_TQ_BAEKRYEONG_15
// (the map find of CReferenceData::FindGameWorldByCodeName is inlined): a missing one or one
// of another type ends the setup with 0; else its ID goes to m_570 and g_InstanceWorld, the
// OnSetupQuest handler is added (event 17), then one dialog mission (kind 6) at NPC_CH_SINMU and
// the texts.
int CQNO_TQ_BAEKRYOUNG_15::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_TQ_BAEKRYOUNG_14"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 98;
    m_pCondition->m_nMinLevel = 88;
    m_pCondition->m_byTimerKind = 2;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 2;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_GENARAL_SP";
    m_pNPCList->m_apszNPC[1] = "NPC_CH_SINMU";
    m_by56C = 1;
    const RefGameWorld* pWorld;
    {
        std::string strWorld("INS_QNO_TQ_BAEKRYEONG_15");
        if (!g_pGameReferenceData)
            BSAssertFail();
        pWorld = ((CReferenceData*)g_pGameReferenceData)->FindGameWorldByCodeName(strWorld);
    }
    if (!pWorld || pWorld->Type != 1)
        return 0;
    m_570.wValue = (WORD)pWorld->ID;
    m_570.wSet = 1;
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_TQ_BAEKRYOUNG_15::OnSetupQuest,
                                             &m_HandlerLinks);
    QNO_TQ_BAEKRYOUNG_15::g_InstanceWorld.wGameWorldID = (WORD)pWorld->ID;
    QNO_TQ_BAEKRYOUNG_15::g_InstanceWorld.wRegionID = 1;
    m_vecMissionNPC.push_back(std::string("NPC_CH_SINMU"));
    m_vecNPC2.push_back(std::string("NPC_CH_GENARAL_SP"));
    m_dw484 = 1;
    sQuestMission6* pDialog = new sQuestMission6;
    pDialog->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pDialog->m_dw04 = m_dwID;
    pDialog->m_by08 = 0;
    pDialog->m_dw09 = QUEST_MISSION_DIALOG;
    pDialog->m_dw15 = (DWORD)(DWORD_PTR)"NPC_CH_SINMU";
    pDialog->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_TQ_BAEKRYOUNG_15_01";
    m_vecMission.push_back(pDialog);
    m_adwTalkMenuTitle[0] = (DWORD)(DWORD_PTR)"SN_NPC_CH_GENARAL_SP_QS";
    m_adwTalkMenuTitle[1] = (DWORD)(DWORD_PTR)"SN_NPC_CH_SINMU_QS";
    m_pszTalkProgress = "SN_TALK_QNO_TQ_BAEKRYEONG_15_01";
    m_pszTalkAccept = "SN_TALK_QNO_TQ_BAEKRYEONG_15_02";
    m_pszTalkNoReward = "SN_TALK_QNO_TQ_BAEKRYEONG_15_16";
    m_pszTalkReward = "SN_TALK_QNO_TQ_BAEKRYEONG_15_09";
    return LoadReward(m_dwID, 0) != 0;
}

// vf22 (0x8E9F20; from the asm: IDA lost the stack arguments; pNPC, event, the answer kind,
// player). Handler 0; the quest data is asked and not read. Kind 0: status 4 the progress
// page 1 (two answers); running "_36" with the answer "_03" (page 0; HasReward is asked and both
// branches show the same); status 2 the reward text with REWARD (page 3). Kind 1: the spots.
// Kind 2, status 4: page 1 (page 2) with the answer 5 prepares the quest data and starts the
// quest with the accept text, another answer the no-reward text; page 2 closes and updates
// the spots. Kind 2 otherwise, by page: 0 (page 2) closes the menu, saves the position as the
// last teleport position and raises the instance (slot 104); 2 only closes; 3 pays (step 1,
// slot 65 with 1; the logs as in the item quests, BUG(GS-2464)); 20 "_11" with "_12" (page 30);
// 30 the reward window "_13" (page 3); 0, 3 and the other pages then close the menu, send
// COMMON_END after a pay (m_dw48C) and update the spots. The binary returns void: eax is the
// last call's result here (0 not ready, the page / status values otherwise).
int CQNO_TQ_BAEKRYOUNG_15::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    if (!m_bReady)
        return 0;   // eax not set
    sQuestMenuContext* pMenu = QuestScript::GetMenuContext(pPlayer);
    pPlayer->GetQuestData(m_dwID);
    if (nKind == 0)
    {
        if (pPlayer->GetQuestStatus(m_dwID) == 4)
        {
            pMenu->m_dwPage = 1;
            return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkProgress, &m_apszAnswer[1], 2,
                                         m_adwNPCHandler01[0]);
        }
        if (pPlayer->GetQuestStatus(m_dwID) == 1 || pPlayer->GetQuestStatus(m_dwID) == 7 ||
            pPlayer->GetQuestStatus(m_dwID) == 8)
        {
            HasReward(pPlayer);     // both branches of the binary show the same page
            pMenu->m_dwPage = 0;
            const char* pszAnswer = "SN_TALK_QNO_TQ_BAEKRYEONG_15_03";
            return QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_TQ_BAEKRYEONG_15_36",
                                         &pszAnswer, 1, m_adwNPCHandler01[0]);
        }
        if (pPlayer->GetQuestStatus(m_dwID) != 2)
            return 0;       // eax: the status (its low byte)
        pMenu->m_dwPage = 3;
        return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkReward, &m_apszAnswer[5], 1,
                                     m_adwNPCHandler01[0]);
    }
    if (nKind == 1)
        return UpdateSpots(pPlayer, pNPC);
    if (nKind != 2)
        return 0;           // eax: nKind - 2
    if (pPlayer->GetQuestStatus(m_dwID) == 4)
    {
        if (pMenu->m_dwPage == 1)
        {
            int nAnswer = (int)pMenu->m_dwResponse - 5;
            pMenu->m_dwPage = 2;
            if (nAnswer)
                return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkNoReward, &m_apszAnswer[0],
                                             1, m_adwNPCHandler01[0]);
            int nResult = pPlayer->PrepareQuestData(m_dwID, 0, 0);
            if (nResult != 1)
                return nResult;
            StartQuest(pPlayer);
            return QuestScript::ShowMenu(pPlayer, m_dwID, m_pszTalkAccept, &m_apszAnswer[0], 1,
                                         m_adwNPCHandler01[0]);
        }
        if (pMenu->m_dwPage != 2)
            return 0;       // eax: the page - 2
        pPlayer->TerminateMenu();
        return UpdateSpots(pPlayer, pNPC);
    }
    BOOL bPaid = FALSE;
    switch (pMenu->m_dwPage)
    {
    case 0:
        pMenu->m_dwPage = 2;
        pPlayer->TerminateMenu();
        pPlayer->SaveCurPosAsLastTelPosition();
        EnterInstance(pPlayer);
        break;
    case 2:
        pPlayer->TerminateMenu();
        return 0;           // eax: TerminateMenu's (void)
    case 3:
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
            // BUG(GS-2464): %d with the code name.
            g_pEventGameServer->Log(0x2000000,
                                    "fail pay quest. because don`t have QuestData : %d[%d] - >%s",
                                    m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
        }
        break;
    }
    case 20:
    {
        pMenu->m_dwPage = 30;
        const char* pszAnswer = "SN_TALK_QNO_TQ_BAEKRYEONG_15_12";
        return QuestScript::ShowMenu(pPlayer, m_dwID, "SN_TALK_QNO_TQ_BAEKRYEONG_15_11",
                                     &pszAnswer, 1, m_adwNPCHandler01[0]);
    }
    case 30:
        pMenu->m_dwPage = 3;
        return pPlayer->ShowRewardWindow(m_dwID, 4,
                                         (DWORD)(DWORD_PTR)"SN_TALK_QNO_TQ_BAEKRYEONG_15_13",
                                         m_adwNPCHandler01[0]);
    default:
        break;
    }
    pPlayer->TerminateMenu();
    if (bPaid && m_dw48C)
        pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_COMMON_END", 1, 0);
    return UpdateSpots(pPlayer, pNPC);
}

// sub_8FA980 (slot 29, folded; QNO_EU_HWAN_1_1.cpp).
int CQNO_TQ_BAEKRYOUNG_15::OnEvent08(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/,
                                     IGObj* /*pOther*/)
{
    return QuestScript::ResetDialogQuest(this, pPlayer, NULL);
}

// sub_8E3FB0 (slot 43, folded; QNO_TQ_BAEKRYOUNG_10.cpp).
int CQNO_TQ_BAEKRYOUNG_15::OnEvent26(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* pOther)
{
    return QuestScript::KeepEvent26Value(this, pPlayer, pOther);
}

// vf103 (0x8EA390, group Q044): 5 minutes.
BOOL CQNO_TQ_BAEKRYOUNG_15::CreateInstance(IGObj* pPlayer)
{
    return QuestScript::CreateInstanceUnchecked(this, pPlayer, 300000);
}

// sub_902360 (slot 104, folded; QNO_CH_HWAN_2_1.cpp).
int CQNO_TQ_BAEKRYOUNG_15::EnterInstance(IGObj* pPlayer)
{
    return QuestScript::RaiseInstance(this, pPlayer);
}

// ---------------------------------------------------------------------------------------------
// CQNO_TQ_BAEKRYOUNG_16's slots (C133 porter).

// vf55 (0x8EB9B0). The stores in the binary's order (CQNO_TQ_BAEKRYOUNG_14's setup with its
// own texts; the NPC count is 1 with two NPC names, as the binary). The catch monster is
// needed too.
int CQNO_TQ_BAEKRYOUNG_16::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_TQ_BAEKRYOUNG_15"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 99;
    m_pCondition->m_nMinLevel = 89;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pCondition->m_byTimerKind = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_MOONSHADOW";
    m_pNPCList->m_apszNPC[1] = "NPC_CH_GENARAL_SP";
    m_by56C = 1;
    const RefGameWorld* pWorld;
    {
        std::string strWorld("INS_QNO_TQ_BAEKRYEONG_16_1");
        if (!g_pGameReferenceData)
            BSAssertFail();
        pWorld = ((CReferenceData*)g_pGameReferenceData)->FindGameWorldByCodeName(strWorld);
    }
    if (!pWorld || pWorld->Type != 1)
        return 0;
    m_570.wValue = (WORD)pWorld->ID;
    m_570.wSet = 1;
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_TQ_BAEKRYEOUNG_16::OnSetupQuest,
                                             &m_HandlerLinks);
    QNO_TQ_BAEKRYEOUNG_16::g_InstanceWorld.wGameWorldID = (WORD)pWorld->ID;
    QNO_TQ_BAEKRYEOUNG_16::g_InstanceWorld.wRegionID = 1;
    m_vecNPC2.push_back(std::string("NPC_CH_MOONSHADOW"));
    m_dw484 = 1;
    sQuestMission8* pCatch = new sQuestMission8;
    pCatch->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pCatch->m_dw04 = m_dwID;
    pCatch->m_by08 = 0;
    pCatch->m_dw09 = QUEST_MISSION_CATCH_MONSTER;
    pCatch->m_dw15 = (DWORD)(DWORD_PTR)"NPC_CH_MOONSHADOW";
    pCatch->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_TQ_BAEKRYOUNG_16_01";
    pCatch->m_dw6D = 30;
    m_vecMission.push_back(pCatch);
    m_adwTalkMenuTitle[0] = (DWORD)(DWORD_PTR)"SN_NPC_CH_MOONSHADOW_QS";
    m_adwTalkMenuTitle[1] = (DWORD)(DWORD_PTR)"SN_NPC_CH_GENARAL_SP_QS";
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_TALK_QNO_TQ_BAEKRYEONG_16_01";
    m_pszTalkFail = "SN_TALK_QNO_TQ_BAEKRYEONG_16_20";
    m_pszTalkReward = "SN_TALK_QNO_TQ_BAEKRYEONG_16_19";
    return LoadReward(m_dwID, 0) && SetCatchMonster("NPC_CH_QT_MOONSHADOW_COS", 15) != 0;
}

// vf22 (0x8EBE30; = CQNO_TQ_BAEKRYOUNG_14's 0x8E8890 with "_16_41").
int CQNO_TQ_BAEKRYOUNG_16::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    return QuestScript::InstanceRewardTalk(this, pNPC, nKind, pPlayer,
                                           "SN_TALK_QNO_TQ_BAEKRYEONG_16_41");
}

// vf23 (0x8EC220; checked in the asm: slot 61 again after the base).
int CQNO_TQ_BAEKRYOUNG_16::OnEvent05(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    return QuestScript::RestartThenEvent05(this, pObj, nEvent, nKind, pPlayer, TRUE);
}

// vf28 (0x8EC200, event 7; group Q087).
int CQNO_TQ_BAEKRYOUNG_16::OnEvent07(IGObj* pObj, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return pObj->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_QNO_TQ_BAEKRYEONG_16_09", 1, 0);
}

// vf29 (0x8EC120; = CQNO_TQ_BAEKRYOUNG_14's 0x8E8B80 with QNO_TQ_BAEKRYOUNG_15).
int CQNO_TQ_BAEKRYOUNG_16::OnEvent08(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::ResetInstancePair(this, pPlayer, "QNO_TQ_BAEKRYOUNG_15");
}

// sub_8EC2B0 (slot 32, folded with CQNO_TQ_BAEKRYOUNG_14).
int CQNO_TQ_BAEKRYOUNG_16::OnEvent14(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::InstanceCatchTick(this, pPlayer);
}

// sub_8EC3E0 (slot 39, folded with CQNO_TQ_BAEKRYOUNG_14: BAEKRYOUNG_14's COS, BUG(GS-3852)).
int CQNO_TQ_BAEKRYOUNG_16::OnEvent25(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* pOther)
{
    return QuestScript::InstanceCatchLost(this, pPlayer, pOther, "NPC_CH_QT_FLAMEMASTER_COS");
}

// sub_8EC4C0 (slot 42, folded with CQNO_TQ_BAEKRYOUNG_14).
int CQNO_TQ_BAEKRYOUNG_16::OnEvent30(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::InstanceCatchRespawn(this, pPlayer);
}

// sub_8E3FB0 (slot 43, folded; QNO_TQ_BAEKRYOUNG_10.cpp).
int CQNO_TQ_BAEKRYOUNG_16::OnEvent26(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* pOther)
{
    return QuestScript::KeepEvent26Value(this, pPlayer, pOther);
}

// vf103 (0x8EBCD0, group Q044): 35 minutes.
BOOL CQNO_TQ_BAEKRYOUNG_16::CreateInstance(IGObj* pPlayer)
{
    return QuestScript::CreateInstanceUnchecked(this, pPlayer, 2100000);
}

// sub_8EBDB0 (slot 104, folded with CQNO_TQ_BAEKRYOUNG_14): no world test.
int CQNO_TQ_BAEKRYOUNG_16::EnterInstance(IGObj* pPlayer)
{
    return QuestScript::RaiseInstance(this, pPlayer, FALSE);
}
