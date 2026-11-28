#include "SR_GameServer/Quest/QNO_CH_HWAN_2_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefRecords.h"               // RefGameWorld
#include "ServerCommon/ReferenceData.h"            // CReferenceData::FindGameWorldByCodeName
#include "SR_GameServer/EventHandlers.h"           // CEventHandlers::AddHandler / AddBeforeHandler
#include "SR_GameServer/GameServerExtern.h"        // g_pGameReferenceData
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // QuestScript::HwanItemTalk, CreateJobInstance

// QNO_CH_HWAN_2_1.cpp: the quest objects of this .obj (C128: CQNO_CH_HWAN_2_1's slots and the
// folded slot 104 sub_902360).

// sub_8FF9F0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_6, g_QNO_EU_HWAN_1_6, "QNO_EU_HWAN_1_6")

// sub_8FEE50 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_5, g_QNO_EU_HWAN_1_5, "QNO_EU_HWAN_1_5")

// sub_901940 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_2_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_2_1, g_QNO_CH_HWAN_2_1, "QNO_CH_HWAN_2_1")

// sub_8FCBF0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_4_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_4_1, g_QNO_EU_HWAN_1_4_1, "QNO_EU_HWAN_1_4_1")

// 0xC676DC: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_EU_HWAN_1_5::g_InstanceWorld = { 1, 1 };

// QNO_EU_HWAN_1_5::OnInstanceInvitaionAnswered::vf01 (0x8FDD10; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_EU_HWAN_1_5)

// 0xC676E0: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_CH_HWAN_2_1::g_InstanceWorld = { 1, 1 };

// QNO_CH_HWAN_2_1::OnInstanceInvitaionAnswered::vf01 (0x900200; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_CH_HWAN_2_1)

// 0xC82768: the quest ID of QNO_EU_HWAN_1_5 (0 until a handler of the quest looks it up).
DWORD QNO_EU_HWAN_1_5::g_dwQuestID;

// QNO_EU_HWAN_1_5::OnLeaveWorld::vf01 (0x8FE610; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_EU_HWAN_1_5)

// 0xC8276C: the quest ID of QNO_CH_HWAN_2_1 (0 until a handler of the quest looks it up).
DWORD QNO_CH_HWAN_2_1::g_dwQuestID;

// QNO_CH_HWAN_2_1::OnLeaveWorld::vf01 (0x9010A0; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_CH_HWAN_2_1)

// CQNO_EU_HWAN_1_5::vf29 (0x8FF810; template Q012): slot 29 (OnEvent08).
QUEST_DROP_TAKE_ITEMS(CQNO_EU_HWAN_1_5, "ITEM_QNO_EU_HWAN_1_5_01", "ITEM_QNO_CH_HWAN_1_5_02")

// ---------------------------------------------------------------------------------------------
// CQNO_CH_HWAN_2_1's slots (C128).

namespace
{
const char* const s_pszHwan21Item = "ITEM_QNO_CH_WHAN_2_1_01";
}  // namespace

// vf55 (0x9019B0). The stores in the binary's order; without the instance world 0 before the
// handler and the missions (its type is not checked).
int CQNO_CH_HWAN_2_1::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_CH_HWAN_1_6"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 100;
    m_pCondition->m_nMinLevel = 100;
    m_pCondition->m_byTimerKind = 1;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_GENARAL";
    m_by56C = 1;
    const RefGameWorld* pWorld;
    {
        std::string strWorld("INS_QNO_CH_HWAN_2_1");
        if (!g_pGameReferenceData)
            BSAssertFail();
        pWorld = ((CReferenceData*)g_pGameReferenceData)->FindGameWorldByCodeName(strWorld);
    }
    if (!pWorld)
        return 0;
    m_570.wValue = (WORD)pWorld->ID;
    m_570.wSet = 1;
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_CH_HWAN_2_1::OnSetupQuest,
                                             &m_HandlerLinks);
    QNO_CH_HWAN_2_1::g_InstanceWorld.wGameWorldID = (WORD)pWorld->ID;
    QNO_CH_HWAN_2_1::g_InstanceWorld.wRegionID = 1;
    m_vecNPC2.push_back(std::string("NPC_CH_GENARAL"));
    m_dw484 = 2;
    sQuestMission2* pKill = new sQuestMission2;
    pKill->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pKill->m_dw09 = QUEST_MISSION_KILL_MONSTER;
    pKill->m_dw04 = m_dwID;
    pKill->m_by08 = 0;
    pKill->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_CH_HWAN_2_1";
    pKill->m_nMonsterCount = 1;
    pKill->m_adwMonster[0] = (DWORD)(DWORD_PTR)"MOB_QT_CH_SOLDIER_02_1";
    pKill->m_dw109 = 1;
    pKill->m_ab10D[0] = 1;
    pKill->m_dw149 = 1;
    m_vecMission.push_back(pKill);
    sQuestMission8* pCatch = new sQuestMission8;
    pCatch->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pCatch->m_dw04 = m_dwID;
    pCatch->m_by08 = 1;
    pCatch->m_dw09 = QUEST_MISSION_CATCH_MONSTER;
    pCatch->m_dw15 = (DWORD)(DWORD_PTR)"NPC_CH_GENARAL";
    pCatch->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_CH_HWAN_2_1";
    pCatch->m_adw19[0] = 1;
    pCatch->m_adw19[1] = 50;
    pCatch->m_adw45[0] = (DWORD)(DWORD_PTR)s_pszHwan21Item;
    pCatch->m_dw71 = 0;
    pCatch->m_by79 = 1;
    pCatch->m_dw7A = (DWORD)(DWORD_PTR)s_pszHwan21Item;
    m_vecMission.push_back(pCatch);
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_CH_GENARAL_QS";
    m_pszTalkProgress = "SN_TALK_QNO_CH_HWAN_2_1_01";
    m_pszTalkAccept = "SN_TALK_QNO_CH_HWAN_2_1_03";
    m_pszTalkNoReward = "SN_TALK_QNO_CH_HWAN_2_1_02";
    m_pszTalkCannot = "SN_TALK_QNO_CH_HWAN_2_1_04";
    m_pszTalkFail = "SN_TALK_QNO_CH_HWAN_2_1_06";
    m_pszTalkReward = "SN_TALK_QNO_CH_HWAN_2_1_10";
    m_pszChatComplete = "SN_TALK_QNO_CH_HWAN_2_1_12";
    return LoadReward(m_dwID, 1) && RegisterAtItem(s_pszHwan21Item) != 0;
}

// vf22 (0x901DA0, group Q104).
int CQNO_CH_HWAN_2_1::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    return QuestScript::HwanItemTalk(this, pNPC, nKind, pPlayer, s_pszHwan21Item, 50,
                                     "SN_TALK_QNO_CH_HWAN_2_1_05");
}

// vf103 (0x902230, group Q026): 15 minutes; the text of QNO_CH_HWAN_1_1 (_10), as the binary.
BOOL CQNO_CH_HWAN_2_1::CreateInstance(IGObj* pPlayer)
{
    return QuestScript::CreateJobInstance(this, pPlayer, 900000, "SN_TALK_QNO_CH_HWAN_1_1_10");
}

// sub_902360 (slot 104; folded with the slots 104 of CQNO_CH_HWAN_1_1 / 1_5 / 2_5 and
// CQNO_EU_HWAN_1_1 / 1_5, which forward to the same helper).
int CQNO_CH_HWAN_2_1::EnterInstance(IGObj* pPlayer)
{
    return QuestScript::RaiseInstance(this, pPlayer);
}

// vf29 (0x9023F0, group Q105).
QUEST_DROP_RESET_TAKE_ITEM(CQNO_CH_HWAN_2_1, s_pszHwan21Item)

// vf01 (0x902480, group Q106).
QUEST_CHECK_RAISE_ASK_DATA(CQNO_CH_HWAN_2_1, s_pszHwan21Item)

// vf41 (0x9024D0; event 29: the player, the killed monster in the fourth argument). With quest
// data and the status 7 or 1: for MOB_QT_CH_SOLDIER_02_1 / _02_2 the object kept in the world
// layer data QNO_CH_HWAN_2_1_SOLDIER / _SOLDIER_DOCTOR (its low DWORD) gets ActivateAI(0) and
// an OnTimer_Second (kind 1, event 31, once after 10000 ms). eax: AddHandler's 0, else the
// last value the binary computed (the quest data, the status, the compare or the layer data).
int CQNO_CH_HWAN_2_1::OnEvent29(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* pMob)
{
    static const char* const s_apszMob[2] = { "MOB_QT_CH_SOLDIER_02_1", "MOB_QT_CH_SOLDIER_02_2" };
    static const char* const s_apszLayer[2] =
    {
        "QNO_CH_HWAN_2_1_SOLDIER", "QNO_CH_HWAN_2_1_SOLDIER_DOCTOR"
    };
    int nResult = pPlayer->GetQuestData(m_dwID);
    if (!nResult)
        return 0;
    if (pPlayer->GetQuestStatus(m_dwID) != 7)
    {
        BYTE byStatus = pPlayer->GetQuestStatus(m_dwID);
        if (byStatus != 1)
            return byStatus;
    }
    int i = 0;
    for (;;)
    {
        nResult = g_pEventGameServer->CompareText(pMob->GetCodeName(), s_apszMob[i]);
        if (!nResult)
            break;
        if (++i >= 2)
            return nResult;
    }
    __int64* pLayerData = pPlayer->GetWorldLayerData(s_apszLayer[i]);
    IGObj* pSoldier = (IGObj*)(DWORD_PTR)*(const DWORD*)pLayerData;
    if (!pSoldier)
        return (int)(DWORD_PTR)pLayerData;
    pSoldier->ActivateAI(0);
    QNO_CH_HWAN_2_1::OnTimer_Second* pTimer = new QNO_CH_HWAN_2_1::OnTimer_Second;
    pTimer->SetTimer(10000, 0);
    return pSoldier->GetEventHandlers()->AddHandler(1, 31, pTimer, NULL);
}

// vf32 (0x902640; event 14). In the quest's instance world (the WORD of the player's world
// against m_570): a set mission mask and the seconds left are each counted down by one and
// saved. The binary returns void (0 here).
int CQNO_CH_HWAN_2_1::OnEvent14(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    if (!pPlayer)
        return 0;
    sBasicQuestData* pData = QuestScript::GetQuestData<sBasicQuestData>(pPlayer, m_dwID);
    if (!pData)
        return 0;
    GOBJ_POSITION pos;
    if (pPlayer->GetWorldID(&pos)->wGameWorldID != m_570.wValue)
        return 0;
    if (pData->m_byMissionMask)
    {
        --pData->m_byMissionMask;
        pPlayer->SaveQuestNow(m_dwID);
    }
    if (pData->m_byRemainTime)
    {
        --pData->m_byRemainTime;
        pPlayer->SaveQuestNow(m_dwID);
    }
    return 0;
}
