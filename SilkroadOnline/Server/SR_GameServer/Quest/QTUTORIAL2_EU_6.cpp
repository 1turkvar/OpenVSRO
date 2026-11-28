#include "SR_GameServer/Quest/QTUTORIAL2_EU_6.h"

#include "SR_GameServer/Quest/QuestTemplates.h"

#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QEV_WINTER_EVENT_2009.h"  // sQuestReward
#include "SR_GameServer/Quest/QTUTORIAL2_CH_5.h"   // QTutorial2_GiveWeapon
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // sQuestMenuContext, GiveSlotReward

// QTUTORIAL2_EU_6.cpp: the quest objects of this .obj and CQTUTORIAL2_CH_6's slots (chunk 125).

// sub_888ED0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_CH_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_CH_6, g_QTUTORIAL2_CH_6, "QTUTORIAL2_CH_6")

namespace
{
const char* const s_pszCH6Contents = "SN_CON_QTUTORIAL2_CH_6_1";

inline sBasicQuestData* CH6QuestData(IGObj* pPlayer, DWORD dwQuestID)
{
    return (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(dwQuestID);
}

inline sBasicQuestHandlers* CH6Handlers(IGObj* pPlayer, DWORD dwQuestID)
{
    return (sBasicQuestHandlers*)(DWORD_PTR)pPlayer->GetVolatileQuestData(dwQuestID);
}

// IGObj::ShowMenu (kind 4) with the answers and the NPC handler.
inline int ShowCH6Menu(IGObj* pPlayer, DWORD dwQuestID, const char* pszText,
                       const char* const* ppszAnswer, int nAnswerCount, DWORD dwHandler)
{
    return pPlayer->ShowMenu(dwQuestID, 4, (DWORD)(DWORD_PTR)pszText,
                             (DWORD)(DWORD_PTR)ppszAnswer, (DWORD)nAnswerCount, dwHandler, 0, 0);
}
}  // namespace

// vf55 (0x888F40). The stores in the binary's order.
int CQTUTORIAL2_CH_6::SetupConfig()
{
    m_pCondition->m_dwFlags |= 2;
    m_by2D = 1;
    m_vecPreQuest.push_back(std::string("QTUTORIAL2_CH_5"));
    m_pCondition->m_dwFlags |= 0x100;
    m_pCondition->m_byCountry = 0;
    m_pCondition->m_dwFlags |= 1;
    m_pCondition->m_dwPartyLevel = 1;
    m_pCondition->m_nMinLevel = 1;
    m_bRetryAfterDrop = 1;
    m_pNPCList->m_dwFlags |= 1;
    m_pNPCList->m_nCount = 1;
    m_pNPCList->m_apszNPC[0] = "NPC_CH_SOLDIER_SO1";
    m_vecNPC2.push_back(std::string("NPC_CH_SOLDIER_SO1"));
    m_dw484 = 1;
    sQuestMission6* pMission = new sQuestMission6;
    pMission->m_dwQuest = (DWORD)(DWORD_PTR)g_pEventGameServer;
    pMission->m_dw11 = 1;
    pMission->m_dw04 = m_dwID;
    pMission->m_by08 = 0;
    pMission->m_dw09 = QUEST_MISSION_DIALOG;
    pMission->m_dw0D = (DWORD)(DWORD_PTR)s_pszCH6Contents;
    pMission->m_dw15 = (DWORD)(DWORD_PTR)"NPC_CH_SOLDIER_SO1";
    pMission->m_by6A = 1;
    pMission->m_adw1E[0] = (DWORD)(DWORD_PTR)"SN_TALK_QTUTORIAL2_CH_3_04";
    pMission->m_adw1E[1] = (DWORD)(DWORD_PTR)"SN_TALK_QTUTORIAL2_CH_6_09";
    m_vecMission.push_back(pMission);
    m_dwTalkMenuTitle = (DWORD)(DWORD_PTR)"SN_NPC_CH_SOLDIER_SO1_QS";
    m_pszTalkProgress = "SN_TALK_QTUTORIAL2_CH_6_01";
    m_pszTalkAccept = "SN_TALK_QTUTORIAL2_CH_6_02";
    m_pszTalkNoReward = "SN_TALK_QTUTORIAL2_CH_6_03";
    m_pszTalkCannot = "SN_TALK_QTUTORIAL2_CH_6_10";
    m_pszTalkFail = "SN_TALK_QTUTORIAL2_CH_6_11";
    m_pszTalkReward = "SN_TALK_QTUTORIAL2_CH_6_04";
    m_byRewardIndexCount = 0;
    sQuestReward* pReward = new sQuestReward;
    pReward->m_nExp = 1100;
    SetRewardKey(pReward);
    m_mapReward.insert(RewardMap::value_type(m_byRewardKey, pReward));
    return 1;
}

// sub_8893E0
BOOL CQTUTORIAL2_CH_6::GiveArmor(DWORD* pdwResult, IGObj* pPlayer)
{
    BYTE byArmor = pPlayer->GetCurArmorType(0);
    const char* pszFirst = NULL;
    const char* pszSecond = NULL;
    if (pPlayer->GetGender())
    {
        if (pPlayer->GetGender() == 1)
        {
            if (byArmor == 1)
            {
                pszFirst = "ITEM_CH_M_CLOTHES_01_AA_C";
                pszSecond = "ITEM_CH_M_CLOTHES_01_FA_B";
            }
            else if (byArmor == 2)
            {
                pszFirst = "ITEM_CH_M_LIGHT_01_AA_C";
                pszSecond = "ITEM_CH_M_LIGHT_01_FA_B";
            }
            else
            {
                pszFirst = "ITEM_CH_M_HEAVY_01_AA_C";
                pszSecond = "ITEM_CH_M_HEAVY_01_FA_B";
            }
        }
    }
    else if (byArmor == 1)
    {
        pszFirst = "ITEM_CH_W_CLOTHES_01_AA_C";
        pszSecond = "ITEM_CH_W_CLOTHES_01_FA_B";
    }
    else if (byArmor == 2)
    {
        pszFirst = "ITEM_CH_W_LIGHT_01_AA_C";
        pszSecond = "ITEM_CH_W_LIGHT_01_FA_B";
    }
    else
    {
        pszFirst = "ITEM_CH_W_HEAVY_01_AA_C";
        pszSecond = "ITEM_CH_W_HEAVY_01_FA_B";
    }
    if (pszFirst)
    {
        // Both results go to the same DWORD; only the second one is checked.
        pPlayer->AddItem_EXT(0, pszFirst, 1, pdwResult, 0, 0, 0, 0, 0, 1, 0, 0);
        pPlayer->AddItem_EXT(0, pszSecond, 1, pdwResult, 0, 0, 0, 0, 0, 1, 0, 0);
    }
    return (WORD)*pdwResult == 1;
}

// vf67 (0x8891D0)
int CQTUTORIAL2_CH_6::GiveReward(IGObj* pPlayer, IGObj* pNPC)
{
    return QuestScript::GiveSlotReward(this, pPlayer, pNPC, &CQTUTORIAL2_CH_6::GiveArmor);
}

// sub_889590 (slot 62; also CQTUTORIAL2_EU_6's)
int CQTUTORIAL2_CH_6::CloseQuest(IGObj* pPlayer)
{
    sBasicQuestHandlers* pHandlers = CH6Handlers(pPlayer, m_dwID);
    pPlayer->UnregisterEventHandler(pHandlers->m_dwEvent40);
    return CBasicQuest::CloseQuest(pPlayer);
}

// vf58 (0x8895D0)
int CQTUTORIAL2_CH_6::ResumeQuest(IGObj* pPlayer)
{
    sBasicQuestHandlers* pHandlers = CH6Handlers(pPlayer, m_dwID);
    pHandlers->m_dwEvent40 = (DWORD)(DWORD_PTR)pPlayer->RegisterEventHandler(1, m_dwID, 40);
    int nResult = CBasicQuest::ResumeQuest(pPlayer);
    if (HasReward(pPlayer))
        pPlayer->UpdateQuestContentsString(m_dwID, 1, (DWORD)(DWORD_PTR)s_pszCH6Contents, 1, 1, 0, 0,
                                           0, 2);
    return nResult;
}

// sub_889650 (slot 61; also CQTUTORIAL2_EU_6's)
int CQTUTORIAL2_CH_6::StartQuest(IGObj* pPlayer)
{
    sBasicQuestHandlers* pHandlers = CH6Handlers(pPlayer, m_dwID);
    pHandlers->m_dwEvent40 = (DWORD)(DWORD_PTR)pPlayer->RegisterEventHandler(1, m_dwID, 40);
    return CBasicQuest::StartQuest(pPlayer);
}

// vf51 (0x889690; event 40: the player = pPlayer). 0 without quest data.
int CQTUTORIAL2_CH_6::OnEvent40(IGObj* pPlayer, int nEvent, int nKind, IGObj* pOther)
{
    DWORD dwRefObjID = g_pEventGameServer->GetRefObjIDByCodeName(m_pNPCList->m_apszNPC[0]);
    CGObjChar* pNPC = g_pEventGameServer->FindObject(dwRefObjID);
    sBasicQuestData* pData = CH6QuestData(pPlayer, m_dwID);
    if (!pData)
        return 0;
    pData->m_byMissionMask = 1;
    pData->m_w0A = 1;
    pData->m_byRewardKey = 1;
    pPlayer->SaveQuestNow(m_dwID);
    pPlayer->UpdateQuestContentsString(m_dwID, 1, (DWORD)(DWORD_PTR)s_pszCH6Contents, 1, 1, 0, 0,
                                       0, 0);
    return UpdateSpots(pPlayer, (IGObj*)pNPC);
}

// vf22 (0x889730; pNPC, event, the answer kind, player). As CQTUTORIAL2_CH_2::OnEvent01 without
// the mission talk (slot 85) and with other conditions on the accept (a free slot, an equipped
// weapon) and the reward page (armour worn). A quest that is not ready or a kind other than
// 0 .. 2 returns the binary's leftover eax (0 here). The binary keeps the quest data and the
// paid flag in the argument slot of the player, and the weapon type outputs in the slots of the
// kind and the player.
int CQTUTORIAL2_CH_6::OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer)
{
    if (!m_bReady)
        return 0;
    int nNPC = 0;
    for (; nNPC < m_pNPCList->m_nCount; ++nNPC)
    {
        const char* pszName = m_pNPCList->m_apszNPC[nNPC];
        const char* pszCode = pNPC->GetCodeName();
        if (CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszCode, lstrlenA(pszCode),
                           pszName, lstrlenA(pszName)) == CSTR_EQUAL)
            break;
    }
    if (m_pNPCList->m_nCount <= 0)
        nNPC = 0;
    DWORD dwHandler = m_adwNPCHandler01[nNPC];
    sQuestMenuContext* pMenu = QuestScript::GetMenuContext(pPlayer);
    sBasicQuestData* pData = CH6QuestData(pPlayer, m_dwID);
    if (nKind == 1)
        return UpdateSpots(pPlayer, pNPC);
    if (nKind == 2)
    {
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
                return ShowCH6Menu(pPlayer, m_dwID, m_pszTalkNoReward, &m_apszAnswer[0], 1, dwHandler);
            DWORD dwSlot = 0;
            if (pPlayer->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)&dwSlot) < 1)
                return ShowCH6Menu(pPlayer, m_dwID, "SN_TALK_QTUTORIAL2_CH_6_07", &m_apszAnswer[0], 1,
                                   dwHandler);
            DWORD dwWeapon = 0;
            DWORD dwWeaponIndex = 0;
            pPlayer->GetEquipedWeaponType((DWORD)(DWORD_PTR)&dwWeapon,
                                          (DWORD)(DWORD_PTR)&dwWeaponIndex);
            if (!dwWeaponIndex)
                return ShowCH6Menu(pPlayer, m_dwID, "SN_TALK_QTUTORIAL2_CH_6_09", &m_apszAnswer[0], 1,
                                   dwHandler);
            QTutorial2_GiveWeapon(pPlayer);
            if (pPlayer->PrepareQuestData(m_dwID, 0, 0) != 1)
                return 0;
            StartQuest(pPlayer);
            return ShowCH6Menu(pPlayer, m_dwID, m_pszTalkAccept, &m_apszAnswer[0], 1, dwHandler);
        }
        BOOL bPaid = FALSE;
        DWORD dwPage = pMenu->m_dwPage;
        if (dwPage == 0)
        {
            pPlayer->TerminateMenu();
            UpdateSpots(pPlayer, pNPC);
        }
        else if (dwPage == 2)
        {
            if (m_pszChatDeliver)
                pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)m_pszChatDeliver, 1, 0);
            pPlayer->TerminateMenu();
            UpdateSpots(pPlayer, pNPC);
        }
        else if (dwPage == 3)
        {
            sBasicQuestData* pPayData = CH6QuestData(pPlayer, m_dwID);
            if (pPayData)
            {
                pPayData->m_byPayStep = 1;
                pPlayer->SaveQuestNow(m_dwID);
                if (PayQuest(pPlayer, pNPC, 1))
                    bPaid = TRUE;
                else
                    g_pEventGameServer->Log(0x2000000, "fail pay quest : %s[%d] -> %s",
                                            m_strCodeName.c_str(), m_dwID, pPlayer->GetCharName());
            }
            else
            {
                // BUG(GS-2464): the code name is formatted with %d (as GS-2463).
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
    if (nKind != 0)
        return 0;
    if (pPlayer->GetQuestStatus(m_dwID) == 4)
    {
        sQuestCondition* pCond = m_pCondition;
        if (pCond->m_nRepeatMax > 0 && !pCond->m_nRepeatLeft)
        {
            pMenu->m_dwPage = 2;
            return ShowCH6Menu(pPlayer, m_dwID, m_pszTalkRepeat, &m_apszAnswer[0], 1, dwHandler);
        }
        if (m_by2E == 1 && !CheckParty(pPlayer))
        {
            pMenu->m_dwPage = 2;
            return ShowCH6Menu(pPlayer, m_dwID, m_pszTalkParty, &m_apszAnswer[0], 1, dwHandler);
        }
        pMenu->m_dwPage = 1;
        if (m_pCondition->m_by1D == 1 && pPlayer->GetQuestAchievementCount(m_dwID))
            return ShowCH6Menu(pPlayer, m_dwID, m_pszTalkStarted, &m_apszAnswer[1], 2, dwHandler);
        return ShowCH6Menu(pPlayer, m_dwID, m_pszTalkProgress, &m_apszAnswer[1], 2, dwHandler);
    }
    if (QuestScript::IsInProgress(pPlayer, m_dwID))
    {
        if (!HasReward(pPlayer))
        {
            pMenu->m_dwPage = 0;
            return ShowCH6Menu(pPlayer, m_dwID, m_pszTalkCannot, &m_apszAnswer[0], 1, dwHandler);
        }
        pData->m_byPayStep = 1;
        pPlayer->SaveQuestNow(m_dwID);
        if (!CanPayQuest(pPlayer))
        {
            pMenu->m_dwPage = 0;
            return ShowCH6Menu(pPlayer, m_dwID, m_pszTalkFail, &m_apszAnswer[0], 1, dwHandler);
        }
        if (!pPlayer->GetCurArmorType(0))
        {
            pMenu->m_dwPage = 0;
            return ShowCH6Menu(pPlayer, m_dwID, "SN_TALK_QTUTORIAL2_CH_6_08", &m_apszAnswer[0], 1,
                               dwHandler);
        }
        int nResult = ShowCH6Menu(pPlayer, m_dwID, m_pszTalkReward, &m_apszAnswer[5], 1, dwHandler);
        pMenu->m_dwPage = 3;
        return nResult;
    }
    if (pPlayer->GetQuestStatus(m_dwID) != 2)
        return 0;
    pMenu->m_dwPage = 3;
    return ShowCH6Menu(pPlayer, m_dwID, m_pszTalkReward, &m_apszAnswer[5], 1, dwHandler);
}

// sub_88A490 (slot 66; also CQTUTORIAL2_EU_6's)
int CQTUTORIAL2_CH_6::CanPayQuest(IGObj* pPlayer)
{
    return QuestScript::CanPaySlotReward(this, pPlayer, 2);
}

// sub_88A5C0 (slot 63; also CQTUTORIAL2_EU_6's)
int CQTUTORIAL2_CH_6::DropQuest(IGObj* pPlayer, int nArg)
{
    sBasicQuestHandlers* pHandlers = CH6Handlers(pPlayer, m_dwID);
    if (m_bReady)
        pPlayer->UnregisterEventHandler(pHandlers->m_dwEvent40);
    return CBasicQuest::DropQuest(pPlayer, nArg);
}

// sub_889DC0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_EU_6", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_EU_6, g_QTUTORIAL2_EU_6, "QTUTORIAL2_EU_6")
