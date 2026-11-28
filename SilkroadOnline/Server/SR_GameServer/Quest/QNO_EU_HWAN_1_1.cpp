#include "SR_GameServer/Quest/QNO_EU_HWAN_1_1.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefRecords.h"               // RefGameWorld
#include "ServerCommon/ReferenceData.h"            // CReferenceData::FindGameWorldByCodeName
#include "SR_GameServer/EventHandlers.h"           // CEventHandlers::AddBeforeHandler
#include "SR_GameServer/GameServerExtern.h"        // g_pGameReferenceData
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/MissionBase.h"       // CMissionBase::OnEvent
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // QuestScript::HwanItemTalk, HwanKillMissions

// QNO_EU_HWAN_1_1.cpp: the quest objects of this .obj.

// sub_8FABE0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_2", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_2, g_QNO_EU_HWAN_1_2, "QNO_EU_HWAN_1_2")

// sub_8F75D0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_5", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_5, g_QNO_CH_HWAN_1_5, "QNO_CH_HWAN_1_5")

// sub_8F8310 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_6, g_QNO_CH_HWAN_1_6, "QNO_CH_HWAN_1_6")

// sub_8FA120 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_EU_HWAN_1_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_EU_HWAN_1_1, g_QNO_EU_HWAN_1_1, "QNO_EU_HWAN_1_1")

// sub_8F5370 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_1_4_1", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_1_4_1, g_QNO_CH_HWAN_1_4_1, "QNO_CH_HWAN_1_4_1")

// 0xC676D4: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_CH_HWAN_1_5::g_InstanceWorld = { 1, 1 };

// QNO_CH_HWAN_1_5::OnInstanceInvitaionAnswered::vf01 (0x8F6490; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_CH_HWAN_1_5)

// 0xC676D8: the instance world of the quest (set by its SetupConfig).
GOBJ_POSITION QNO_EU_HWAN_1_1::g_InstanceWorld = { 1, 1 };

// QNO_EU_HWAN_1_1::OnInstanceInvitaionAnswered::vf01 (0x8F8C10; template Q003).
QUEST_ON_INSTANCE_INVITATION_ANSWERED(QNO_EU_HWAN_1_1)

// 0xC82758: the quest ID of QNO_CH_HWAN_1_5 (0 until a handler of the quest looks it up).
DWORD QNO_CH_HWAN_1_5::g_dwQuestID;

// QNO_CH_HWAN_1_5::OnLeaveWorld::vf01 (0x8F6D90; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_CH_HWAN_1_5)

// 0xC8275C: the quest ID of QNO_EU_HWAN_1_1 (0 until a handler of the quest looks it up).
DWORD QNO_EU_HWAN_1_1::g_dwQuestID;

// QNO_EU_HWAN_1_1::OnLeaveWorld::vf01 (0x8F9880; template Q008).
QUEST_ON_LEAVE_WORLD(QNO_EU_HWAN_1_1)

// CQNO_CH_HWAN_1_5::vf29 (0x8F8130; template Q012): slot 29 (OnEvent08).
QUEST_DROP_TAKE_ITEMS(CQNO_CH_HWAN_1_5, "ITEM_QNO_CH_HWAN_1_5_01", "ITEM_QNO_CH_HWAN_1_5_02")

// ---------------------------------------------------------------------------------------------
// CQNO_CH_HWAN_1_5's slots (C132; slot 29 is the template Q012 above).

namespace
{
const char* const s_pszChHwan15Item = "ITEM_QNO_CH_HWAN_1_5_01";
}  // namespace

// vf55 (0x8F7640). The stores in the binary's order; without the instance world (or one that is
// not of type 1) 0 before the handler and the missions.
int CQNO_CH_HWAN_1_5::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_CH_HWAN_1_4_1"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 95;
    m_pCondition->m_nMinLevel = 95;
    m_pCondition->m_byTimerKind = 1;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_SHAMAN";
    m_by56C = 1;
    const RefGameWorld* pWorld;
    {
        std::string strWorld("INS_QNO_CH_HWAN_1_5");
        if (!g_pGameReferenceData)
            BSAssertFail();
        pWorld = ((CReferenceData*)g_pGameReferenceData)->FindGameWorldByCodeName(strWorld);
    }
    if (!pWorld || pWorld->Type != 1)
        return 0;
    m_570.wValue = (WORD)pWorld->ID;
    m_570.wSet = 1;
    g_pGlobalEventHandlers->AddBeforeHandler(17, new QNO_CH_HWAN_1_5::OnSetupQuest,
                                             &m_HandlerLinks);
    QNO_CH_HWAN_1_5::g_InstanceWorld.wGameWorldID = (WORD)pWorld->ID;
    QNO_CH_HWAN_1_5::g_InstanceWorld.wRegionID = 1;
    m_vecNPC2.push_back(std::string("NPC_CH_SHAMAN"));
    m_dw484 = 2;
    sQuestMission2* pKill = new sQuestMission2;
    pKill->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pKill->m_dw09 = QUEST_MISSION_KILL_MONSTER;
    pKill->m_dw04 = m_dwID;
    pKill->m_by08 = 0;
    pKill->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_CH_HWAN_1_5";
    pKill->m_nMonsterCount = 1;
    pKill->m_adwMonster[0] = (DWORD)(DWORD_PTR)"MOB_QT_CH_CHARGHOST_01";
    pKill->m_dw109 = 1;
    pKill->m_ab10D[0] = 1;
    pKill->m_dw149 = 1;
    m_vecMission.push_back(pKill);
    sQuestMission4* pBring = new sQuestMission4;
    pBring->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pBring->m_dw04 = m_dwID;
    pBring->m_by08 = 1;
    pBring->m_dw09 = QUEST_MISSION_GATHER_FROM_NPC;
    pBring->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_CH_HWAN_1_5";
    pBring->m_adw19[0] = 1;
    pBring->m_dw15 = (DWORD)(DWORD_PTR)"NPC_CH_SHAMAN";
    pBring->m_adw45[0] = (DWORD)(DWORD_PTR)s_pszChHwan15Item;
    pBring->m_adw19[1] = 1;
    pBring->m_dw6D = 0;
    m_vecMission.push_back(pBring);
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_CH_SHAMAN_QS";
    m_pszTalkProgress = "SN_TALK_QNO_CH_HWAN_1_5_01";
    m_pszTalkAccept = "SN_TALK_QNO_CH_HWAN_1_5_02";
    m_pszTalkNoReward = "SN_TALK_QNO_CH_HWAN_1_5_05";
    m_pszTalkCannot = "SN_TALK_QNO_CH_HWAN_1_5_04";
    m_pszTalkReward = "SN_TALK_QNO_CH_HWAN_1_5_06";
    m_pszChatComplete = "SN_TALK_QNO_CH_HWAN_1_5_07";
    m_pszTalkFail = "SN_TALK_QNO_CH_HWAN_1_5_08";
    return LoadReward(m_dwID, 1) != 0;
}

// vf22 (0x8F7A00, group Q028): one _01 given at the accept; the "cannot" text is the literal
// "_03" with the answer "_04" (m_pszTalkCannot); the pay removes ITEM_QNO_CH_HWAN_1_5_02.
int CQNO_CH_HWAN_1_5::OnEvent01(IGObj* pNPC, int /*nEvent*/, int nKind, IGObj* pPlayer)
{
    return QuestScript::HwanItemTalk(this, pNPC, nKind, pPlayer, s_pszChHwan15Item, 1,
                                     "SN_TALK_QNO_CH_HWAN_1_5_04", "SN_TALK_QNO_CH_HWAN_1_5_03",
                                     "ITEM_QNO_CH_HWAN_1_5_02");
}

// sub_8F7E70 (slot 24; folded with the slots 24 of CQNO_CH_HWAN_2_5 and CQNO_EU_HWAN_1_5 / 2_5,
// which forward to the same helper).
int CQNO_CH_HWAN_1_5::OnEvent04(IGObj* pPlayer, int nEvent, int nKind, IGObj* pMob)
{
    return QuestScript::HwanKillMissions(this, pPlayer, nEvent, nKind, pMob);
}

// vf103 (0x8F8010, group Q029): 12 minutes, no job test; the text of QNO_CH_HWAN_1_1 (_10), as
// the binary.
BOOL CQNO_CH_HWAN_1_5::CreateInstance(IGObj* pPlayer)
{
    return QuestScript::CreateJobInstance(this, pPlayer, 720000, "SN_TALK_QNO_CH_HWAN_1_1_10",
                                          FALSE);
}

// sub_902360 (slot 104, folded; QNO_CH_HWAN_2_1.cpp).
int CQNO_CH_HWAN_1_5::EnterInstance(IGObj* pPlayer)
{
    return QuestScript::RaiseInstance(this, pPlayer);
}

// sub_9055D0 (slot 32, folded; QNO_EU_HWAN_2_1.cpp by address): QuestScript::CountDownInWorld
// with the tick text (byte_AE07FC, the empty string).
int CQNO_CH_HWAN_1_5::OnEvent14(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* /*pOther*/)
{
    return QuestScript::CountDownInWorld(this, pPlayer, "");
}

// sub_8E3FB0 (slot 43, folded; QNO_TQ_BAEKRYOUNG_10.cpp by address).
int CQNO_CH_HWAN_1_5::OnEvent26(IGObj* pPlayer, int /*nEvent*/, int /*nKind*/, IGObj* pOther)
{
    return QuestScript::KeepEvent26Value(this, pPlayer, pOther);
}
