#include "SR_GameServer/Quest/QTUTORIAL2_CH_3.h"
#include "SR_GameServer/Quest/QuestTemplates.h"

#include <string.h>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GameServerExtern.h"        // Util_StrCmpNoCase
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/MissionBase.h"
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer
#include "SR_GameServer/Quest/QEV_WINTER_EVENT_2009.h"  // sQuestReward
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // sQuestMenuContext

namespace
{
const char* const s_pszNecklace = "ITEM_CH_NECKLACE_01_A";
const char* const s_pszContents = "SN_CON_QTUTORIAL2_CH_3";

inline sBasicQuestData* TutorialQuestData(IGObj* pPlayer, DWORD dwQuestID)
{
    return (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(dwQuestID);
}

inline sBasicQuestHandlers* TutorialHandlers(IGObj* pPlayer, DWORD dwQuestID)
{
    return (sBasicQuestHandlers*)(DWORD_PTR)pPlayer->GetVolatileQuestData(dwQuestID);
}

// IGObj::ShowMenu (kind 4) with one or two answers and the NPC handler.
inline int ShowTutorialMenu(IGObj* pPlayer, DWORD dwQuestID, const char* pszText,
                            const char* const* ppszAnswer, int nAnswerCount, DWORD dwHandler)
{
    return pPlayer->ShowMenu(dwQuestID, 4, (DWORD)(DWORD_PTR)pszText,
                             (DWORD)(DWORD_PTR)ppszAnswer, (DWORD)nAnswerCount, dwHandler, 0, 0);
}

// The item code name of reward slot nSlot, entry nIndex (sQuestReward +0x6B: 10 slots of 20
// code names).
inline const char* RewardSlotItem(const sQuestReward* pReward, int nSlot, int nIndex)
{
    return (const char*)(DWORD_PTR)pReward->m_aadwSlotItem[nSlot][nIndex];
}
}  // namespace

// sub_87F200
BOOL CQTUTORIAL2_CH_3::GiveHelmet(DWORD* pdwResult, IGObj* pPlayer)
{
    BYTE byArmor = pPlayer->GetCurArmorType(0);
    const char* pszHelmet = NULL;
    if (pPlayer->GetGender())
    {
        if (pPlayer->GetGender() == 1)
        {
            if (byArmor == 1)
                pszHelmet = "ITEM_CH_M_CLOTHES_01_HA_A";
            else if (byArmor == 2)
                pszHelmet = "ITEM_CH_M_LIGHT_01_HA_A";
            else
                pszHelmet = "ITEM_CH_M_HEAVY_01_HA_A";
        }
    }
    else if (byArmor == 1)
    {
        pszHelmet = "ITEM_CH_W_CLOTHES_02_HA_A";
    }
    else if (byArmor == 2)
    {
        pszHelmet = "ITEM_CH_W_LIGHT_01_HA_A";
    }
    else
    {
        pszHelmet = "ITEM_CH_W_HEAVY_01_HA_A";
    }
    if (pszHelmet)
        pPlayer->AddItem_EXT(0, pszHelmet, 1, pdwResult, 0, 0, 0, 0, 0, 1, 0, 0);
    return (WORD)*pdwResult == 1;
}

// vf67: without a reward 1. The slot items are given only in the pay step 1 (a WORD result
// other than 1 ends the slot with 0); kind 1 gives entry 0 of the slot, kind 2 the entry of
// the equipped weapon type.
int CQTUTORIAL2_CH_3::GiveReward(IGObj* pPlayer, IGObj* pNPC)
{
    sBasicQuestData* pData = TutorialQuestData(pPlayer, m_dwID);
    DWORD dwResult = 0;
    sQuestReward* pReward = GetReward(pPlayer);
    if (!pReward)
        return 1;
    for (int nSlot = 0; nSlot < 10; ++nSlot)
    {
        int nCount = (int)pReward->m_adw38B[nSlot];
        if (nCount <= 0 || pData->m_byPayStep != 1)
            continue;
        DWORD dwKind = pReward->m_adw3B3[nSlot];
        if (dwKind == 1)
        {
            pPlayer->AddItem_EXT(0, RewardSlotItem(pReward, nSlot, 0), nCount, &dwResult, 0, 0, 0, 0,
                                 0, 1, 0, 0);
        }
        else if (dwKind == 2)
        {
            BYTE abWeapon[4];
            int nIndex = 0;
            pPlayer->GetEquipedWeaponType((DWORD)(DWORD_PTR)abWeapon, (DWORD)(DWORD_PTR)&nIndex);
            pPlayer->AddItem_EXT(0, RewardSlotItem(pReward, nSlot, nIndex), nCount, &dwResult, 0, 0,
                                 0, 0, 0, 1, 0, 0);
        }
        else
        {
            continue;
        }
        if ((WORD)dwResult != 1)
            return 0;
    }
    if (!GiveHelmet(&dwResult, pPlayer))
        return 0;
    pData->m_byPayStep = 2;
    if (pReward->m_nExp > 0 || pReward->m_nSPExp > 0)
        pPlayer->OffsetExpPoint((int)pNPC->GetGameID(), (DWORD)pReward->m_nExp, pReward->m_nExp >> 31,
                                pReward->m_nSPExp, pReward->m_nSPExp >> 31, 0);
    pData->m_byPayStep = 3;
    int nGold = pReward->m_nGold;
    if (nGold > 0)
    {
        if (nGold >= 10000000)
            nGold = 10000000;
        pReward->m_nGold = nGold;
        pPlayer->OffsetGold((__int64)nGold, 1, 1, 1);
    }
    pData->m_byPayStep = 4;
    if (pReward->m_by3DB)
        pPlayer->ExpandInventory2(pReward->m_by3DB);
    pData->m_byPayStep = 8;
    pPlayer->BackupData(128, 0);
    g_pEventGameServer->LogChar(pPlayer, 204, m_dwID, 0, 0);
    return 1;
}

// sub_87F2C0: the dry run of the slot items (AddItem_EXT with the test flag 1; every slot with
// a count counts one stack, a failing one ends with 0), then the free slots against the
// stacks plus the helmet.
int CQTUTORIAL2_CH_3::CanPayQuest(IGObj* pPlayer)
{
    pPlayer->GetQuestData(m_dwID);
    DWORD dwResult = 0;
    int nStacks = 0;
    sQuestReward* pReward = GetReward(pPlayer);
    if (!pReward)
        return 0;
    for (int nSlot = 0; nSlot < 10; ++nSlot)
    {
        int nCount = (int)pReward->m_adw38B[nSlot];
        if (nCount <= 0)
            continue;
        DWORD dwKind = pReward->m_adw3B3[nSlot];
        if (dwKind == 1)
        {
            pPlayer->AddItem_EXT(0, RewardSlotItem(pReward, nSlot, 0), nCount, &dwResult, 0, 0, 1, 0,
                                 0, 1, 0, 0);
        }
        else if (dwKind == 2)
        {
            BYTE abWeapon[4];
            int nIndex = 0;
            pPlayer->GetEquipedWeaponType((DWORD)(DWORD_PTR)abWeapon, (DWORD)(DWORD_PTR)&nIndex);
            pPlayer->AddItem_EXT(0, RewardSlotItem(pReward, nSlot, nIndex), nCount, &dwResult, 0, 0,
                                 1, 0, 0, 1, 0, 0);
        }
        else
        {
            ++nStacks;
            continue;
        }
        if ((WORD)dwResult != 1)
            return 0;
        ++nStacks;
    }
    return pPlayer->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)&dwResult) >= nStacks + 1;
}

// sub_87F3F0
int CQTUTORIAL2_CH_3::CloseQuest(IGObj* pPlayer)
{
    sBasicQuestHandlers* pHandlers = TutorialHandlers(pPlayer, m_dwID);
    pPlayer->UnregisterEventHandler(pHandlers->m_dwEvent12);
    return CBasicQuest::CloseQuest(pPlayer);
}

// vf58
int CQTUTORIAL2_CH_3::ResumeQuest(IGObj* pPlayer)
{
    sBasicQuestHandlers* pHandlers = TutorialHandlers(pPlayer, m_dwID);
    pHandlers->m_dwEvent12 = (DWORD)(DWORD_PTR)pPlayer->RegisterEventHandler(1, m_dwID, 12);
    int nResult = CBasicQuest::ResumeQuest(pPlayer);
    if (HasReward(pPlayer))
        pPlayer->UpdateQuestContentsString(m_dwID, 1, (DWORD)(DWORD_PTR)s_pszContents, 1, 1, 0, 0, 0,
                                           2);
    return nResult;
}

// sub_87F4B0
int CQTUTORIAL2_CH_3::StartQuest(IGObj* pPlayer)
{
    sBasicQuestHandlers* pHandlers = TutorialHandlers(pPlayer, m_dwID);
    pHandlers->m_dwEvent12 = (DWORD)(DWORD_PTR)pPlayer->RegisterEventHandler(1, m_dwID, 12);
    return CBasicQuest::StartQuest(pPlayer);
}

// vf52 (event 12: player = pObj, the item = pOther). eax without the necklace: CompareStringA
// - 2; without quest data: 0.
int CQTUTORIAL2_CH_3::OnEvent12(IGObj* pPlayer, int nEvent, int nKind, IGObj* pItem)
{
    const char* pszCode = pItem->GetCodeName();
    int nResult = CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszCode,
                                 lstrlenA(pszCode), s_pszNecklace, lstrlenA(s_pszNecklace)) -
                  CSTR_EQUAL;
    if (nResult)
        return nResult;
    sBasicQuestData* pData = TutorialQuestData(pPlayer, m_dwID);
    if (!pData)
        return 0;
    DWORD dwRefObjID = g_pEventGameServer->GetRefObjIDByCodeName("NPC_CH_SOLDIER_SO1");
    CGObjChar* pSoldier = g_pEventGameServer->FindObject(dwRefObjID);
    pData->m_byMissionMask = 1;
    pData->m_w0A = 1;
    pData->m_byRewardKey = 1;
    pPlayer->SaveQuestNow(m_dwID);
    pPlayer->UpdateQuestContentsString(m_dwID, 1, (DWORD)(DWORD_PTR)s_pszContents, 1, 1, 0, 0, 0, 0);
    return UpdateSpots(pPlayer, pSoldier);
}

// vf22 (pNPC, event, the answer kind, player): CBasicQuest::OnEvent01's pages without the
// script function. Differences: a talk the missions keep (slot 85 returned 0) still refreshes
// the spots; the accept gives the necklace (a dry run first: without a free slot the
// "SN_TALK_QTUTORIAL2_CH_3_06" menu); the page paths refresh the spots without NPC (the
// binary passes its pay flag, 0 there) and again with the NPC; the offer has no real-time
// check; a running quest with a reward pays at an NPC other than the first one.
int CQTUTORIAL2_CH_3::OnEvent01(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer)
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
    sQuestMenuContext* pMenu = (sQuestMenuContext*)(DWORD_PTR)pPlayer->GetMenuContext();
    sBasicQuestData* pData = TutorialQuestData(pPlayer, m_dwID);
    if (!OnMissionTalk(pNPC, nEvent, nKind, pPlayer))
        return UpdateSpots(pPlayer, pNPC);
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
                return ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkNoReward, &m_apszAnswer[0], 1,
                                        dwHandler);
            DWORD dwSlot = 0;
            BYTE byFree = pPlayer->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)&dwSlot);
            DWORD dwResult = 0;
            pPlayer->AddItem_EXT(0, s_pszNecklace, 1, &dwResult, 0, 0, 1, 0, 0, 1, 0, 0);
            if (byFree < 1)
                return ShowTutorialMenu(pPlayer, m_dwID, "SN_TALK_QTUTORIAL2_CH_3_06",
                                        &m_apszAnswer[0], 1, dwHandler);
            pPlayer->AddItem_EXT(0, s_pszNecklace, 1, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
            if (pPlayer->PrepareQuestData(m_dwID, 0, 0) != 1)
                return 0;
            StartQuest(pPlayer);
            return ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkAccept, &m_apszAnswer[0], 1, dwHandler);
        }
        BOOL bPaid = FALSE;
        DWORD dwPage = pMenu->m_dwPage;
        if (dwPage == 3)
        {
            sBasicQuestData* pPayData = TutorialQuestData(pPlayer, m_dwID);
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
        else if (dwPage == 0 || dwPage == 2)
        {
            if (dwPage == 2 && m_pszChatDeliver)
                pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)m_pszChatDeliver, 1, 0);
            pPlayer->TerminateMenu();
            UpdateSpots(pPlayer, (IGObj*)(DWORD_PTR)bPaid);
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
            return ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkRepeat, &m_apszAnswer[0], 1, dwHandler);
        }
        if (m_by2E == 1 && !CheckParty(pPlayer))
        {
            pMenu->m_dwPage = 2;
            return ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkParty, &m_apszAnswer[0], 1, dwHandler);
        }
        pMenu->m_dwPage = 1;
        if (m_pCondition->m_by1D == 1 && pPlayer->GetQuestAchievementCount(m_dwID))
            return ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkStarted, &m_apszAnswer[1], 2, dwHandler);
        return ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkProgress, &m_apszAnswer[1], 2, dwHandler);
    }
    if (pPlayer->GetQuestStatus(m_dwID) == 1 || pPlayer->GetQuestStatus(m_dwID) == 7 ||
        pPlayer->GetQuestStatus(m_dwID) == 8)
    {
        if (HasReward(pPlayer) && Util_StrCmpNoCase(pNPC->GetCodeName(), m_pNPCList->m_apszNPC[0]))
        {
            pData->m_byPayStep = 1;
            pPlayer->SaveQuestNow(m_dwID);
            if (CanPayQuest(pPlayer))
            {
                ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkReward, &m_apszAnswer[5], 1, dwHandler);
                pMenu->m_dwPage = 3;
                return 0;
            }
            pMenu->m_dwPage = 0;
            return ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkFail, &m_apszAnswer[0], 1, dwHandler);
        }
        pMenu->m_dwPage = 0;
        return ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkCannot, &m_apszAnswer[0], 1, dwHandler);
    }
    if (pPlayer->GetQuestStatus(m_dwID) != 2)
        return 0;
    pMenu->m_dwPage = 3;
    return ShowTutorialMenu(pPlayer, m_dwID, m_pszTalkReward, &m_apszAnswer[5], 1, dwHandler);
}

// sub_880500. The game server is the mission head's +00 (CompareText through it); the menus of
// the open / reward pages go out with quest ID 0, the "not yet" page with the mission's quest.
int CQTUTORIAL2_CH_3::TalkDialogMission(IGObj* pPlayer, sQuestMission6* pMission,
                                        CQTUTORIAL2_CH_3* pQuest, CMissionBase* pHandler,
                                        IGObj* pNPC, int nKind)
{
    Quest::CGameServer* pServer = (Quest::CGameServer*)(DWORD_PTR)pMission->m_dwQuest;
    sBasicQuestData* pData = TutorialQuestData(pPlayer, pMission->m_dw04);
    if (!pData)
        return 0;
    if (pMission->m_adw6F[3])
    {
        BOOL bFound = FALSE;
        for (int i = 0; i < 10; ++i)
        {
            const char* pszName = (const char*)(DWORD_PTR)pMission->m_adw6F[4 + i];
            if (pszName && !pServer->CompareText(pNPC->GetCodeName(), pszName))
                bFound = TRUE;
        }
        if (!bFound)
            return 0;
    }
    else if (pServer->CompareText(pNPC->GetCodeName(), (const char*)(DWORD_PTR)pMission->m_dw15))
    {
        return 0;
    }
    sQuestMenuContext* pMenu = (sQuestMenuContext*)(DWORD_PTR)pPlayer->GetMenuContext();
    if (nKind == 0)
    {
        if (!((BYTE)(1 << pMission->m_by08) & pData->m_byMissionMask) || pData->m_w0A != 1)
        {
            pMenu->m_dwPage = 9;
            const char* pszOK = "SN_TALK_COMMON_OK";
            pPlayer->ShowMenu(pMission->m_dw04, 4, pMission->m_adw1E[1], (DWORD)(DWORD_PTR)&pszOK, 1,
                              pMission->m_dw19, 0, 0);
            return 0;
        }
        pMenu->m_dwPage = 10;
        const char* pszReward = "SN_TALK_COMMON_REWARD";
        const char* const* ppszAnswer;
        if (pMission->m_by1D)
        {
            pMenu->m_dwPage = 40;
            pMenu->m_by00 = 1;
            ppszAnswer = (const char* const*)&pMission->m_adw1E[10];
        }
        else
        {
            pMenu->m_dwPage = 9;
            if (!pQuest->CanPayQuest(pPlayer))
            {
                pPlayer->ShowMenu(0, 4, (DWORD)(DWORD_PTR)pQuest->m_pszTalkFail,
                                  (DWORD)(DWORD_PTR)pQuest->m_apszAnswer, 1, pMission->m_dw19, 0, 0);
                return 0;
            }
            if (!pPlayer->GetCurArmorType(0))
            {
                pPlayer->ShowMenu(0, 4, (DWORD)(DWORD_PTR)"SN_TALK_QTUTORIAL2_CH_4_10",
                                  (DWORD)(DWORD_PTR)pQuest->m_apszAnswer, 1, pMission->m_dw19, 0, 0);
                return 0;
            }
            pMenu->m_dwPage = 10;
            ppszAnswer = &pszReward;
        }
        pPlayer->ShowMenu(0, 4, pMission->m_adw1E[0], (DWORD)(DWORD_PTR)ppszAnswer, 1,
                          pMission->m_dw19, 0, 0);
        return 0;
    }
    if (nKind != 2)
        return 0;
    DWORD dwPage = pMenu->m_dwPage;
    if (dwPage == 40)
    {
        BYTE byPage = pMenu->m_by00;
        BYTE byCount = pMission->m_by1D;
        if (byPage == byCount)
        {
            pMenu->m_dwPage = 10;
            const char* pszOK = "SN_TALK_COMMON_OK";
            pPlayer->ShowMenu(0, 4, pMission->m_adw1E[byPage + 1], (DWORD)(DWORD_PTR)&pszOK, 1,
                              pMission->m_dw19, 0, 0);
            return 0;
        }
        if (byPage >= byCount)
        {
            BSAssertFail();
            return 0;
        }
        pMenu->m_by00 = byPage + 1;
        pMenu->m_dwPage = 40;
        pPlayer->ShowMenu(0, 4, pMission->m_adw1E[byPage + 1],
                          (DWORD)(DWORD_PTR)&pMission->m_adw1E[10 + byPage], 1, pMission->m_dw19, 0, 0);
        return 0;
    }
    if (dwPage == 10)
    {
        pMenu->m_dwPage = 20;
        if (pMission->m_dw6B)
        {
            pData->m_bStarted = 2;
            pData->m_byMissionMask &= (BYTE)~(1 << pMission->m_by08);
            pPlayer->SaveQuestNow(pMission->m_dw04);
            pHandler->UpdateContents(pMission, pPlayer, 0, 0, 0);
        }
        return 1;
    }
    pMenu->m_dwPage = 21;
    return 0;
}

// vf85 (pNPC, event, kind, player). 0 when the NPC is not one of the quest's or a mission took
// the talk; 1 when no dialog mission of the NPC exists.
int CQTUTORIAL2_CH_3::OnMissionTalk(IGObj* pNPC, int nEvent, int nKind, IGObj* pPlayer)
{
    sQuestMenuContext* pMenu = (sQuestMenuContext*)(DWORD_PTR)pPlayer->GetMenuContext();
    sBasicQuestData* pData = TutorialQuestData(pPlayer, m_dwID);
    if (m_pNPCList->m_nCount <= 0)
        return 0;
    int nNPC = 0;
    for (;;)
    {
        const char* pszName = m_pNPCList->m_apszNPC[nNPC];
        const char* pszCode = pNPC->GetCodeName();
        if (CompareStringA(0x400, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszCode, lstrlenA(pszCode),
                           pszName, lstrlenA(pszName)) == CSTR_EQUAL)
            break;
        if (++nNPC >= m_pNPCList->m_nCount)
            return 0;
    }
    unsigned int nMission = 0;
    for (std::vector<CMissionBase*>::iterator it = m_vecMissionHandler.begin();
         it != m_vecMissionHandler.end(); ++it, ++nMission)
    {
        if (m_vecMission.at(nMission)->m_dw09 != QUEST_MISSION_DIALOG)
            continue;
        CMissionBase* pHandler = *it;
        sQuestMission6* pMission = (sQuestMission6*)m_vecMission.at(nMission);
        if (g_pEventGameServer->CompareText((const char*)(DWORD_PTR)pMission->m_dw15,
                                            pNPC->GetCodeName()))
            continue;
        DWORD dwQuestID = pMission->m_dw04;
        pMission->m_dw19 = m_adwNPCHandler01[pMission->m_by08 + 1];
        if (pPlayer->GetQuestStatus(dwQuestID) == 4 ||
            !TalkDialogMission(pPlayer, pMission, this, pHandler, pNPC, nKind))
        {
            if (pPlayer->GetQuestAchievementCountByName((DWORD)(DWORD_PTR)"QTUTORIAL2_CH_3") == 1 &&
                pPlayer->GetQuestStatusByName((DWORD)(DWORD_PTR)"QTUTORIAL2_CH_4") == 4 && nKind != 1)
            {
                if (pPlayer->GetRecvQuestCount() >= 0x21)
                {
                    pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_COMMON_MAXQUEST", 1, 0);
                }
                else
                {
                    DWORD dwQuest4 = g_pEventGameServer->GetQuestIDByCodeName("QTUTORIAL2_CH_4");
                    BOOL bNotPage9 = pMenu->m_dwPage != 9;
                    DWORD dwSlot = 0;
                    if (pPlayer->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)&dwSlot) >= 2)
                    {
                        // the binary writes the HP result into the slot of its menu pointer
                        DWORD dwResult = 0;
                        pPlayer->AddItem_EXT(0, "ITEM_ETC_HP_POTION_01", 20, &dwResult, 0, 0, 0, 0, 0,
                                             1, 0, 0);
                        pPlayer->AddItem_EXT(0, "ITEM_ETC_MP_POTION_01", 20, &dwSlot, 0, 0, 0, 0, 0, 1,
                                             0, 0);
                        if (pPlayer->PrepareQuestData(dwQuest4, 0, 0) == 1)
                            pPlayer->RaiseEvent(dwQuest4, 5, 0, (DWORD)(DWORD_PTR)pPlayer);
                        ShowTutorialMenu(pPlayer, m_dwID, "SN_TALK_QTUTORIAL2_CH_4_02",
                                         &m_apszAnswer[0], 1, m_adwNPCHandler01[nNPC]);
                    }
                    else
                    {
                        ShowTutorialMenu(pPlayer, m_dwID, "SN_TALK_QTUTORIAL2_CH_4_08",
                                         &m_apszAnswer[0], 1, m_adwNPCHandler01[nNPC]);
                        pMenu->m_dwPage = 9;
                    }
                    if (bNotPage9)
                        return 0;
                }
            }
            else
            {
                DWORD dwPage = pMenu->m_dwPage;
                if (dwPage == 10 || dwPage == 9 || dwPage == 40)
                    return 0;
            }
            pPlayer->TerminateMenu();
            UpdateSpots(pPlayer, pNPC);
            return 0;
        }
        if (pMission->m_by6A == 1)
        {
            pData->m_byPayStep = 1;
            pPlayer->SaveQuestNow(m_dwID);
            if (PayQuest(pPlayer, pNPC, 1))
            {
                const char* pszAccept = "SN_TALK_COMMON_ACCEPT";
                pPlayer->SendQuestEventMessage((DWORD)(DWORD_PTR)"SN_TALK_COMMON_END", 1, 0);
                pPlayer->ShowMenu(0, 4, (DWORD)(DWORD_PTR)"SN_TALK_QTUTORIAL2_CH_4_01",
                                  (DWORD)(DWORD_PTR)&pszAccept, 1, pMission->m_dw19, 0, 0);
                return 0;
            }
            g_pEventGameServer->Log(0x2000000, "fail pay quest : %s[%d] -> %s", m_strCodeName.c_str(),
                                    m_dwID, pPlayer->GetCharName());
            return 0;
        }
        pData->m_bStarted = 1;
        pPlayer->SaveQuestNow(m_dwID);
        pPlayer->TerminateMenu();
        UpdateSpots(pPlayer, pNPC);
        CheckComplete(pPlayer, 0, 1, NULL, 0);
        return 0;
    }
    return 1;
}

// sub_87ECC0 (the dynamic initializer; template Q001): CBasicQuest::ctor with "QTUTORIAL2_CH_3", then
// the vftable of the class.
BASIC_QUEST_OBJECT(CQTUTORIAL2_CH_3, g_QTUTORIAL2_CH_3, "QTUTORIAL2_CH_3")

// sub_87F5D0 (C125; slot 70 of CQTUTORIAL2_CH_2 / CH_3 / EU_2 / EU_3): CBasicQuest::UpdateSpots
// with other in-progress marks: at the first NPC the progress mark (2), at the second one the
// reward mark (3) with a reward, else 2; no marks at the other NPCs. eax: the last call's (a
// running quest without NPC: GetQuestStatus's, here the status; the status 4 path without NPC
// or at the first NPC: that NPC).
int CBasicQuest::UpdateTutorialSpots(IGObj* pPlayer, IGObj* pNPC)
{
    if (!m_bReady)
        return 0;
    if (pPlayer->GetQuestStatus(m_dwID) == 4)
    {
        int nGrade = g_pEventGameServer->GetLevelGrade(pPlayer->GetLevel(),
                                                       (BYTE)m_pCondition->m_dwPartyLevel);
        if (!CanStart(pPlayer, pNPC, 1) || nGrade == 4)
            return pPlayer->UnregisterSpotByQuest(m_dwID);
        IGObj* pFirst = m_apNPC[0];
        if (pFirst && pFirst == pNPC)
        {
            DWORD dwKind = (int)pPlayer->GetLevel() >= (int)m_pCondition->m_dwPartyLevel ? 1 : 4;
            return pPlayer->RegisterSpot_Object(m_dwID, pFirst->GetGameID(), 1, dwKind, 1);
        }
        if (!pNPC || pFirst == pNPC)
            return (int)(DWORD_PTR)pFirst;
        if (!HasReward(pPlayer))
            return 0;
        return pPlayer->RegisterSpot_Object(m_dwID, pNPC->GetGameID(), 1, 3, 1);
    }
    BYTE byStatus = pPlayer->GetQuestStatus(m_dwID);
    if (byStatus != 1)
    {
        byStatus = pPlayer->GetQuestStatus(m_dwID);
        if (byStatus != 7)
            byStatus = pPlayer->GetQuestStatus(m_dwID);
    }
    if (byStatus == 1 || byStatus == 7 || byStatus == 8)
    {
        if (!pNPC)
            return byStatus;
        BOOL bReward = HasReward(pPlayer);
        if (!g_pEventGameServer->CompareText(pNPC->GetCodeName(), m_pNPCList->m_apszNPC[0]))
            return pPlayer->RegisterSpot_Object(m_dwID, pNPC->GetGameID(), 1, 2, 1);
        int nResult = g_pEventGameServer->CompareText(pNPC->GetCodeName(), m_pNPCList->m_apszNPC[1]);
        if (nResult)
            return nResult;
        return pPlayer->RegisterSpot_Object(m_dwID, pNPC->GetGameID(), 1, bReward ? 3 : 2, 1);
    }
    if (pPlayer->GetQuestStatus(m_dwID) == 6 && !m_bRetryAfterDrop)
    {
        pPlayer->UpdateQuestStatus(m_dwID, 4, 1, 1);
        pPlayer->SaveQuestNow(m_dwID);
        int nGrade = g_pEventGameServer->GetLevelGrade(pPlayer->GetLevel(),
                                                       (BYTE)m_pCondition->m_dwPartyLevel);
        if (CanStart(pPlayer, pNPC, 1) && nGrade != 4 && m_apNPC[0])
        {
            IGObj* pFirst = m_apNPC[0];
            DWORD dwKind = (int)pPlayer->GetLevel() >= (int)m_pCondition->m_dwPartyLevel ? 1 : 4;
            return pPlayer->RegisterSpot_Object(m_dwID, pFirst->GetGameID(), 1, dwKind, 1);
        }
    }
    return pPlayer->UnregisterSpotByQuest(m_dwID);
}
