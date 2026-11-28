#include "SR_GameServer/Quest/QNO_CH_HWAN_2_3.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GameExtern.h"              // GameReferenceData_FindObjByCodeName
#include "SR_GameServer/GameServerExtern.h"        // GetSingleton_CGameReferenceData
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // QuestScript::InquireItem

// QNO_CH_HWAN_2_3.cpp: the quest objects of this .obj and the slots of CQNO_CH_HWAN_2_3 (C135).

// sub_902BF0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QNO_CH_HWAN_2_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQNO_CH_HWAN_2_3, g_QNO_CH_HWAN_2_3, "QNO_CH_HWAN_2_3")

namespace
{
const char* const s_pszHwan23Item1 = "ITEM_QNO_CH_WHAN_2_3_01";
const char* const s_pszHwan23Item2 = "ITEM_QNO_CH_WHAN_2_3_02";
}  // namespace

// vf55 (0x902C60). The stores in the binary's order: the change mission (kind 10, _01 -> _02,
// one each) and the gather mission (kind 1, 100 _01 from the goats, 100 % each, not all taken).
// The fail text is QNO_TQ_BAEKRYEONG_4's (as the binary).
int CQNO_CH_HWAN_2_3::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QNO_CH_HWAN_2_2"));
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 100;
    m_pCondition->m_nMinLevel = 100;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_SHAMAN";
    m_vecNPC2.push_back(std::string("NPC_CH_SHAMAN"));
    m_dw484 = 2;
    sQuestMission10* pChange = new sQuestMission10;
    pChange->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pChange->m_dw04 = m_dwID;
    pChange->m_by08 = 0;
    pChange->m_dw09 = QUEST_MISSION_CHANGE_ITEM;
    pChange->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_CH_HWAN_2_3";
    pChange->m_dwItem2CodeName = (DWORD)(DWORD_PTR)s_pszHwan23Item1;
    pChange->m_dw19 = 1;
    pChange->m_dwItemCodeName = (DWORD)(DWORD_PTR)s_pszHwan23Item2;
    pChange->m_dw21 = 1;
    m_vecMission.push_back(pChange);
    sQuestMission1* pGather = new sQuestMission1;
    pGather->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pGather->m_afDropRatio[0] = 100.0f;
    pGather->m_afDropRatio[1] = 100.0f;
    pGather->m_dw04 = m_dwID;
    pGather->m_by08 = 1;
    pGather->m_dw09 = QUEST_MISSION_GATHER_FROM_MONSTER;
    pGather->m_dwNPCCodeName = (DWORD)(DWORD_PTR)"NPC_CH_SHAMAN";
    pGather->m_dw0D = (DWORD)(DWORD_PTR)"SN_CON_QNO_CH_HWAN_2_3";
    pGather->m_nMonsterCount = 2;
    pGather->m_adwMonster[0] = (DWORD)(DWORD_PTR)"MOB_RM_GOAT_CLON";
    pGather->m_adwMonster[1] = (DWORD)(DWORD_PTR)"MOB_RM_GOAT";
    pGather->m_nItemNeed = 100;
    pGather->m_dwItemCodeName = (DWORD)(DWORD_PTR)s_pszHwan23Item1;
    pGather->m_bTakeAll = 0;
    m_vecMission.push_back(pGather);
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_CH_SHAMAN_QS";
    m_pszTalkProgress = "SN_TALK_QNO_CH_HWAN_2_3_01";
    m_pszTalkAccept = "SN_TALK_QNO_CH_HWAN_2_3_02";
    m_pszTalkNoReward = "SN_TALK_QNO_CH_HWAN_2_3_03";
    m_pszTalkFail = "SN_TALK_QNO_TQ_BAEKRYEONG_4_09";
    m_pszTalkCannot = "SN_TALK_QNO_CH_HWAN_2_3_04";
    m_pszTalkReward = "SN_TALK_QNO_CH_HWAN_2_3_05";
    m_pszChatDeliver = "SN_TALK_QNO_CH_HWAN_2_3_06";
    m_pszChatComplete = "SN_TALK_QNO_CH_HWAN_2_3_08";
    return LoadReward(m_dwID, 1) != 0;
}

// vf01 (0x902F80; from the pseudocode; player, item). Only the item _01, with quest data and
// without _02. No selected target: UIIT_SKILL_USE_FAIL_NONESELECTETARGET. The player's and the
// target's places (slot 86) must be within 300 and the status 7 or 1. The target (read again)
// must be one of MOB_CH_YEOHA_CLON / MOB_CH_YEOHA (each reference object looked up first: a
// missing one asserts, 0); another target gets _09: 0. Without _01 left: 1. Else one _02 given:
// saved, slot 69, 1; a failed AddItem_EXT is logged: 0.
int CQNO_CH_HWAN_2_3::CheckRaise(DWORD dwPlayer, DWORD dwItem)
{
    IGObj* pPlayer = (IGObj*)(DWORD_PTR)dwPlayer;
    IGObj* pItem = (IGObj*)(DWORD_PTR)dwItem;
    if (g_pEventGameServer->CompareText(s_pszHwan23Item1, pItem->GetCodeName()) ||
        !pPlayer->GetQuestData(m_dwID) ||
        QuestScript::InquireItem(pPlayer, s_pszHwan23Item2, 2, (DWORD)-1))
        return 0;
    IGObj* pTarget = (IGObj*)(DWORD_PTR)pPlayer->GetCurSelectedObj();
    if (!pTarget)
    {
        pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"UIIT_SKILL_USE_FAIL_NONESELECTETARGET", 1, 0);
        return 0;
    }
    // The places with the members the binary zeroes (the target's w0A and floats are stack
    // values there; 0 here).
    GOBJ_PLACE placePlayer = { 0 };
    GOBJ_PLACE placeTarget = { 0 };
    GetObjPlace(pPlayer, &placePlayer);
    GetObjPlace(pTarget, &placeTarget);
    if (!g_pEventGameServer->IsInRange(&placePlayer, &placeTarget, 300) ||
        (pPlayer->GetQuestStatus(m_dwID) != 7 && pPlayer->GetQuestStatus(m_dwID) != 1))
        return 0;
    IGObj* pMob = (IGObj*)(DWORD_PTR)pPlayer->GetCurSelectedObj();
    if (!pMob)
        return 0;
    const char* apszMob[2] = { "MOB_CH_YEOHA_CLON", "MOB_CH_YEOHA" };
    for (int i = 0; ; )
    {
        const char* pszMob = apszMob[i];
        const BYTE* pRefMob;
        {
            std::string strMob(pszMob);
            pRefMob = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(), strMob);
        }
        if (!pRefMob)
        {
            BSAssertFail();
            return 0;
        }
        if (!g_pEventGameServer->CompareText(pszMob, pMob->GetCodeName()))
            break;
        if (++i >= 2)
        {
            pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_QNO_CH_HWAN_2_3_09", 1, 0);
            return 0;
        }
    }
    DWORD dwResult = 0;
    if (!QuestScript::InquireItem(pPlayer, s_pszHwan23Item1, 2, (DWORD)-1))
        return 1;
    pPlayer->AddItem_EXT(0, s_pszHwan23Item2, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
    if ((WORD)dwResult == 1)
    {
        pPlayer->SaveQuestNow(m_dwID);
        CheckComplete(pPlayer, 0, 0, NULL, 0);
        return 1;
    }
    g_pEventGameServer->Log(0x2000000, "Failed to add item to player [JID: %d]", pPlayer->GetJID());
    return 0;
}

// vf27 (0x9032A0; event 9: player, event, kind, the deleted item). With both objects and quest
// data, the item _01 sends _07 and runs CBasicQuest::OnEvent09. The binary returns void: the
// base's result, else 0 (the binary leaves the last call's eax).
int CQNO_CH_HWAN_2_3::OnEvent09(IGObj* pPlayer, int nEvent, int nKind, IGObj* pItem)
{
    if (!pPlayer || !pItem || !pPlayer->GetQuestData(m_dwID))
        return 0;
    if (g_pEventGameServer->CompareText(s_pszHwan23Item1, pItem->GetCodeName()))
        return 0;
    pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_QNO_CH_HWAN_2_3_07", 1, 0);
    return CBasicQuest::OnEvent09(pPlayer, nEvent, nKind, pItem);
}
