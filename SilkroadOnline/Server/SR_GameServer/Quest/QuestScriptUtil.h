#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataQuest.h"          // CReferenceData::FindQuestReward
#include "ServerCommon/ReferenceData.h"         // RefQuestReward, RefQuestRewardItemsRow
#include "SR_GameServer/GameExtern.h"           // GameReferenceData_FindObjByCodeName
#include "SR_GameServer/GameServerExtern.h"     // g_pGameReferenceData
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GObjChar.h"               // GOBJ_PARTY_INFO
#include "SR_GameServer/GObjPC.h"                 // GAMEWORLD_CREATE_REQUEST, CGObjPC
#include "SR_GameServer/QuestGameServer.h"    // Quest::CGameServer::LogChar
#include "SR_GameServer/Quest/BasicQuest.h"     // CBasicQuest (UpdateKindContents, GiveSlotReward)
#include "SR_GameServer/Quest/NormalEvent.h"    // g_pEventGameServer
#include "SR_GameServer/Quest/QEV_WINTER_EVENT_2009.h"  // sQuestReward

// QuestScriptUtil.h: shapes the C++ quest objects of the quest scripts repeat (CQNO_WC_SOLDIER_SO_1,
// CQNO_WC_PRIEST3_1, CQSP_ALL_POTION_*). Each quest .obj of the binary has its own copy of these
// bodies (no shared function); they are inline helpers here, not functions of the binary.

// The menu context of a player (IGObj::GetMenuContext; packed, the DWORDs at +1 / +5).
#pragma pack(push, 1)
struct sQuestMenuContext
{
    BYTE    m_by00;                 // +0
    DWORD   m_dwPage;               // +1 the page of the talk the quest shows
    DWORD   m_dwResponse;           // +5 the answer of the player (5: accept / next)
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(sQuestMenuContext, m_dwResponse) == 5);

// The volatile quest data of a player (IGObj::GetVolatileQuestData) the quests keep their player
// event handlers in (IGObj::RegisterEventHandler(1, quest ID, event)); a quest uses the entries of
// the events it waits for.
struct sQuestPlayerHandlers
{
    DWORD   m_dwEvent04;            // +00 event 4 (a monster killed)
    DWORD   m_dwEvent09;            // +04 event 9 (an item picked up)
    DWORD   m_dwEvent14;            // +08 event 14 (the second timer)
    DWORD   m_dwEvent15;            // +0C event 15 (an item used)
    DWORD   m_dwEvent21;            // +10 event 21 (the contents refreshed)
};

C_ASSERT(sizeof(sQuestPlayerHandlers) == 0x14);

namespace QuestScript
{

// The quest data of the player (IGObj::GetQuestData), NULL without one.
template <typename T>
inline T* GetQuestData(IGObj* pObj, DWORD dwQuestID)
{
    return (T*)(DWORD_PTR)pObj->GetQuestData(dwQuestID);
}

inline sQuestPlayerHandlers* GetPlayerHandlers(IGObj* pObj, DWORD dwQuestID)
{
    return (sQuestPlayerHandlers*)(DWORD_PTR)pObj->GetVolatileQuestData(dwQuestID);
}

inline sQuestMenuContext* GetMenuContext(IGObj* pObj)
{
    return (sQuestMenuContext*)(DWORD_PTR)pObj->GetMenuContext();
}

// IGObj::ShowMenu with the text and its answers (kind 4; the handler of the NPC's event 1).
inline int ShowMenu(IGObj* pObj, DWORD dwQuestID, const char* pszText, const char** ppszAnswer,
                    int nAnswerCount, DWORD dwHandler)
{
    return pObj->ShowMenu(dwQuestID, 4, (DWORD)(DWORD_PTR)pszText,
                          (DWORD)(DWORD_PTR)ppszAnswer, (DWORD)nAnswerCount, dwHandler, 0, 0);
}

// IGObj::InquireSameItem of the code name: nMode 0 the slot of a stack, 1 the count of that
// stack, 2 the count of every stack; dwArg4 0 or -1 (the scripts pass both).
inline int InquireItem(IGObj* pObj, const char* pszCodeName, DWORD dwMode, DWORD dwArg4)
{
    return pObj->InquireSameItem(0, (DWORD)(DWORD_PTR)pszCodeName, dwMode, dwArg4, 1);
}

// IGObj::DelItem_EXT of the slot (the last argument as the caller passes it); the WORD result.
inline WORD DeleteItem(IGObj* pObj, int nSlot, int nCount, DWORD dwArg6)
{
    DWORD dwResult = 0;
    pObj->DelItem_EXT(0, (DWORD)nSlot, (DWORD)nCount, (DWORD)(DWORD_PTR)&dwResult, 0, dwArg6);
    return (WORD)dwResult;
}

// The quest is in progress (status 1, 7 or 8).
inline BOOL IsInProgress(IGObj* pObj, DWORD dwQuestID)
{
    return pObj->GetQuestStatus(dwQuestID) == 1 || pObj->GetQuestStatus(dwQuestID) == 7 ||
           pObj->GetQuestStatus(dwQuestID) == 8;
}

// The NPC ID of every code name sent to the player (IGObj::UpdateQuestNpcID). The hash map
// lookup of GameReferenceData_FindObjByCodeName is inlined in the binary; a missing code name
// (or a NULL object) asserts and ends the loop.
inline void SendNpcIDs(IGObj* pObj, DWORD dwQuestID, const std::vector<std::string>& vecName)
{
    for (std::vector<std::string>::const_iterator it = vecName.begin(); it != vecName.end(); ++it)
    {
        if (!g_pGameReferenceData)
            BSAssertFail();
        const BYTE* pRefObj = GameReferenceData_FindObjByCodeName(g_pGameReferenceData, *it);
        if (!pRefObj)
        {
            BSAssertFail();
            return;
        }
        pObj->UpdateQuestNpcID(dwQuestID, *(const DWORD*)(pRefObj + 0x08));    // the object's ID
    }
}

// The reward block filled from the _RefQuestReward row (the head of every LoadReward).
inline void CopyQuestReward(sQuestReward* pReward, const RefQuestReward* pRow)
{
    pReward->m_nGold = (int)pRow->dw08;
    pReward->m_nExp = (int)pRow->dw0C;
    pReward->m_nSPExp = (int)pRow->dw10;
    pReward->m_by3DB = pRow->b39;
    pReward->m_byType = pRow->b04;
    pReward->m_byItemCount = pRow->b05;
    pReward->m_dwSkillPoint = pRow->dw14;
    pReward->m_n30 = pRow->n18;
    pReward->m_strQuestCodeName.assign(pRow->QuestCodeName, 0, std::string::npos);
    pReward->m_by50 = pRow->b38;
}

// A reward group item from a _RefQuestRewardItems row.
inline sQuestRewardGroupItem* NewRewardGroupItem(const RefQuestRewardItemsRow* pRow)
{
    sQuestRewardGroupItem* pItem = new sQuestRewardGroupItem;
    pItem->m_str00.assign(pRow->str0C, 0, std::string::npos);
    pItem->m_dw1C = pRow->dw28;
    pItem->m_dw20 = pRow->dw2C;
    pItem->m_dwItemObjID = pRow->ItemObjID;
    pItem->m_strRentCodeName.assign(pRow->str30, 0, std::string::npos);
    return pItem;
}

// The reward block from _RefQuestReward and every row of _RefQuestRewardItems into the groups 1
// .. 5 of the block (the reward loaders of the CQSP_ALL_POTION_* quests, 0x88C4A0 / 0x88FD70).
// The group of a key is looked up with find (0x5A2090, named STL_tree_LowerBound_3 in the
// database); a missing group is made new. A row whose name (str0C) and dw28 an item of the group
// already has is skipped. Group 0 is skipped; a group above 5 ends the load with 0
// (the reward block stays as filled so far). The row (TRUE) or 0 without a _RefQuestReward row.
inline int LoadRewardGroups(DWORD dwQuestID, sQuestReward* pReward)
{
    if (!g_pGameReferenceData)
        BSAssertFail();
    RefQuestReward* pRow = ((CReferenceData*)g_pGameReferenceData)->FindQuestReward(dwQuestID);
    if (!pRow)
        return 0;
    CopyQuestReward(pReward, pRow);
    if (!g_pGameReferenceData)
        BSAssertFail();
    CReferenceData::RefQuestRewardItemGroupMap* pGroups =
        ((CReferenceData*)g_pGameReferenceData)->FindQuestRewardItems(dwQuestID);
    if (!pGroups)
        return 1;
    typedef std::vector<sQuestRewardGroupItem*> GroupVector;
    for (CReferenceData::RefQuestRewardItemGroupMap::iterator itGroup = pGroups->begin();
         itGroup != pGroups->end(); ++itGroup)
    {
        BYTE byGroup = itGroup->first;
        CReferenceData::RefQuestRewardItemList* pList = itGroup->second;
        if (!byGroup)
            continue;
        if (byGroup > 5)
            return 0;
        sQuestReward::GroupMap::iterator it = pReward->m_mapGroup.find(byGroup);
        if (it == pReward->m_mapGroup.end())
        {
            GroupVector* pVec = new GroupVector;
            for (CReferenceData::RefQuestRewardItemList::iterator itRow = pList->begin();
                 itRow != pList->end(); ++itRow)
            {
                pVec->push_back(NewRewardGroupItem(itRow->second));
            }
            pReward->m_mapGroup.insert(sQuestReward::GroupMap::value_type(byGroup, pVec));
            continue;
        }
        GroupVector* pVec = it->second;
        for (CReferenceData::RefQuestRewardItemList::iterator itRow = pList->begin();
             itRow != pList->end(); ++itRow)
        {
            const RefQuestRewardItemsRow* pItemRow = itRow->second;
            BOOL bFound = FALSE;
            for (GroupVector::iterator itItem = pVec->begin(); itItem != pVec->end(); ++itItem)
            {
                if ((*itItem)->m_str00 == pItemRow->str0C && (*itItem)->m_dw1C == pItemRow->dw28)
                {
                    bFound = TRUE;
                    break;
                }
            }
            if (!bFound)
                pVec->push_back(NewRewardGroupItem(pItemRow));
        }
    }
    return 1;
}

// Every stack of the item code name deleted from the player (the drop of the CQSP_ALL_POTION_*
// quests): TRUE; FALSE (asserted) when a deletion fails.
inline BOOL DeleteAllItems(IGObj* pObj, const char* pszCodeName)
{
    for (int nTotal = InquireItem(pObj, pszCodeName, 2, (DWORD)-1); nTotal > 0; )
    {
        int nCount = InquireItem(pObj, pszCodeName, 1, (DWORD)-1);
        if (!nCount)
            break;
        int nSlot = InquireItem(pObj, pszCodeName, 0, (DWORD)-1);
        if (DeleteItem(pObj, nSlot, nCount, 0) != 1)
        {
            BSAssertFail();
            return FALSE;
        }
        nTotal -= nCount;
    }
    return TRUE;
}

// sub_8C8620 (C127): the slot 3 (OnAccepted) of CQNO_EU_EASTEU_1, CQNO_CA_WAREHOUSE_1 / 3,
// CQNO_EU_EASTEU_19, CQNO_EU_IVY_2 and CQNO_TQ_ORNAMENT_3 (one body in the binary, identical
// code folding; each class's slot 3 forwards here): a running quest (1 / 7 / 8) clears the
// data +4 (the time bar), saves and resumes (slot 58). eax: the third status read when not
// running, 0 without quest data, else slot 58's.
inline int ResumeWithoutTimeBar(CBasicQuest* pQuest, IGObj* pPlayer)
{
    if (pPlayer->GetQuestStatus(pQuest->m_dwID) != 1 && pPlayer->GetQuestStatus(pQuest->m_dwID) != 7)
    {
        BYTE byStatus = pPlayer->GetQuestStatus(pQuest->m_dwID);
        if (byStatus != 8)
            return byStatus;    // eax: the status (the high bytes are the callee's)
    }
    sBasicQuestData* pData = GetQuestData<sBasicQuestData>(pPlayer, pQuest->m_dwID);
    if (!pData)
        return 0;
    pData->m_byRemainTime = 0;
    pPlayer->SaveQuestNow(pQuest->m_dwID);
    return pQuest->ResumeQuest(pPlayer);
}

// Every stack of the item deleted from the player by the stack counts (slot 103 of
// CQNO_EU_EASTEU_1 / CQNO_CA_WAREHOUSE_1 / 3, group Q037; one copy per quest in the binary,
// C127): while InquireSameItem 1 gives a count, the slot of a stack (0) loses that count
// (DelItem_EXT). TRUE when no stack is left, FALSE when a deletion fails.
inline BOOL DeleteStacksByCount(IGObj* pObj, const char* pszCodeName)
{
    int nCount = InquireItem(pObj, pszCodeName, 1, (DWORD)-1);
    while (nCount)
    {
        int nSlot = InquireItem(pObj, pszCodeName, 0, (DWORD)-1);
        if (DeleteItem(pObj, nSlot, nCount, 0) != 1)
            return FALSE;
        nCount = InquireItem(pObj, pszCodeName, 1, (DWORD)-1);
    }
    return TRUE;
}

// The contents strings of the quest's missions of one kind (the handler loop of the kill quests
// CQNO_RM_MEETROC_6, CQNO_RM_FLYSHIP1_3, ...: m_vecMissionHandler gives the count, m_vecMission.at
// the mission; inlined in each slot): UpdateQuestContentsString(quest, argument 2, the mission's
// contents, 1, its bit of wMask done, 0, 0, argument 8, dwArg9). Argument 2 is the mission's
// m_by08 (bByIndex: the loop index); argument 8 is nArg8, or for -1 "the bit not done". The
// binary passes the BYTE values in registers whose high bytes hold other values (the callee
// reads the low byte); the rewrite passes the plain values.
inline void UpdateKindContents(IGObj* pPlayer, CBasicQuest* pQuest, DWORD dwKind, WORD wMask,
                               BOOL bByIndex, int nArg8, DWORD dwArg9)
{
    for (size_t i = 0; i < pQuest->m_vecMissionHandler.size(); ++i)
    {
        sQuestMissionHead* pMission = pQuest->m_vecMission.at(i);
        if (pMission->m_dw09 != dwKind)
            continue;
        BOOL bDone = (wMask & (1 << pMission->m_by08)) != 0;
        DWORD dwArg8 = nArg8 < 0 ? (DWORD)!bDone : (DWORD)nArg8;
        pPlayer->UpdateQuestContentsString(pQuest->m_dwID, bByIndex ? (DWORD)i : pMission->m_by08,
                                           pMission->m_dw0D, 1, (DWORD)bDone, 0, 0, dwArg8, dwArg9);
    }
}

// The reward of the tutorial quests with reward slots (slot 67 of CQTUTORIAL2_CH_3 / CH_6 and the
// copies of group Q016: one body each in the binary, only the extra items differ): without a
// reward 1. The slot items are given only in the pay step 1 (a WORD result other than 1 ends with
// 0); kind 1 gives entry 0 of the slot, kind 2 the entry of the equipped weapon type. Then the
// extra items (pfnGiveExtra; FALSE ends with 0), the pay steps 2 (exp / SP with the NPC's game
// ID), 3 (gold, at most 10000000), 4 (the inventory expansion) and 8, the backup and log 204.
typedef BOOL (*PFN_GIVE_EXTRA_ITEMS)(DWORD* pdwResult, IGObj* pPlayer);

inline int GiveSlotReward(CBasicQuest* pQuest, IGObj* pPlayer, IGObj* pNPC,
                          PFN_GIVE_EXTRA_ITEMS pfnGiveExtra)
{
    sBasicQuestData* pData = (sBasicQuestData*)(DWORD_PTR)pPlayer->GetQuestData(pQuest->m_dwID);
    DWORD dwResult = 0;
    sQuestReward* pReward = pQuest->GetReward(pPlayer);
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
            pPlayer->AddItem_EXT(0, (const char*)(DWORD_PTR)pReward->m_aadwSlotItem[nSlot][0], nCount,
                                 &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
        }
        else if (dwKind == 2)
        {
            BYTE abWeapon[4];
            int nIndex = 0;
            pPlayer->GetEquipedWeaponType((DWORD)(DWORD_PTR)abWeapon, (DWORD)(DWORD_PTR)&nIndex);
            pPlayer->AddItem_EXT(0, (const char*)(DWORD_PTR)pReward->m_aadwSlotItem[nSlot][nIndex],
                                 nCount, &dwResult, 0, 0, 0, 0, 0, 1, 0, 0);
        }
        else
        {
            continue;
        }
        if ((WORD)dwResult != 1)
            return 0;
    }
    if (!pfnGiveExtra(&dwResult, pPlayer))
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
    g_pEventGameServer->LogChar(pPlayer, 204, pQuest->m_dwID, 0, 0);
    return 1;
}

// The pay check of the same quests (slot 66): the dry run of the slot items (AddItem_EXT with the
// test flag 1; every slot with a count counts one stack, a failing one ends with 0), then the
// free slots against the stacks plus nExtraItems (the extra items of slot 67).
inline int CanPaySlotReward(CBasicQuest* pQuest, IGObj* pPlayer, int nExtraItems)
{
    pPlayer->GetQuestData(pQuest->m_dwID);
    DWORD dwResult = 0;
    int nStacks = 0;
    sQuestReward* pReward = pQuest->GetReward(pPlayer);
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
            pPlayer->AddItem_EXT(0, (const char*)(DWORD_PTR)pReward->m_aadwSlotItem[nSlot][0], nCount,
                                 &dwResult, 0, 0, 1, 0, 0, 1, 0, 0);
        }
        else if (dwKind == 2)
        {
            BYTE abWeapon[4];
            int nIndex = 0;
            pPlayer->GetEquipedWeaponType((DWORD)(DWORD_PTR)abWeapon, (DWORD)(DWORD_PTR)&nIndex);
            pPlayer->AddItem_EXT(0, (const char*)(DWORD_PTR)pReward->m_aadwSlotItem[nSlot][nIndex],
                                 nCount, &dwResult, 0, 0, 1, 0, 0, 1, 0, 0);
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
    return pPlayer->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)&dwResult) >= nStacks + nExtraItems;
}

// The instance world of a party quest created (slot 103 of the instance quests
// CQNO_RM_OLDWOMAN_6, CQNO_EU_IVY_3 (group Q042), CQNO_TQ_STONEBOARD_4, ...; one copy per quest
// in the binary, C127): the request for the quest's world (m_570, world / layer) with the
// leader's JID and the fixed parameters (kind 6, 0, 2, 1, dwDuration ms, 60000 ms empty time,
// 26). The leader must be able to start the quest (GetStartState 0; 5 sends pszFullText) and be
// in a party, else 0. Every member of the party found by JID that can start the quest and has
// done it before or holds pszItem, and is in the leader's game world, is marked started
// (m_bStarted, saved), added to the request and to the quest's value list of the party
// (AddListValue with the party DWORD +0x0D). bDataFirst (OLDWOMAN_6 / STONEBOARD_4): the
// member's quest data is asked first and a member without one is skipped; else it is asked
// after the world test and a member without one is added unmarked. Then
// Quest::CGameServer::CreateInstanceWorld (its result is not read): 1.
inline BOOL CreatePartyInstance(CBasicQuest* pQuest, IGObj* pLeader, DWORD dwDuration,
                                const char* pszFullText, const char* pszItem, BOOL bDataFirst)
{
    GAMEWORLD_CREATE_REQUEST request;
    request.wWorldID = pQuest->m_570.wValue;
    request.wLayer = pQuest->m_570.wSet;
    request.Param.m_dw0 = pLeader->GetJID();
    request.Param.m_b4 = 6;
    request.Param.m_dw8 = 0;
    request.Param.m_b12 = 2;
    request.Param.m_b13 = 1;
    request.Param.m_dwDuration = dwDuration;
    request.Param.m_dwEmptyRemainTime = 60000;
    request.Param.m_b24 = 26;
    int nState = pQuest->GetStartState(pLeader, 1);
    if (nState)
    {
        if (nState == 5)
            pLeader->SendQuestEventMessage((DWORD)(DWORD_PTR)pszFullText, 1, 0);
        return 0;
    }
    GOBJ_PARTY_INFO info;
    if (!pLeader->GetPartyInfo((DWORD)(DWORD_PTR)&info))
        return 0;
    DWORD dwParty = *(const DWORD*)info.ab0D;
    for (std::vector<DWORD>::iterator it = info.vecMemberJID.begin();
         it != info.vecMemberJID.end(); ++it)
    {
        IGObj* pMember = g_pEventGameServer->FindPCByJID(*it);
        if (!pMember)
            continue;
        sBasicQuestData* pData = NULL;
        if (bDataFirst)
        {
            pData = GetQuestData<sBasicQuestData>(pMember, pQuest->m_dwID);
            if (!pData)
                continue;
        }
        int nMember = pQuest->GetStartState(pMember, 1);
        if (nMember == 5)
        {
            pMember->SendQuestEventMessage((DWORD)(DWORD_PTR)pszFullText, 1, 0);
            continue;
        }
        if (nMember)
            continue;
        if (!pMember->GetQuestAchievementCount(pQuest->m_dwID) &&
            !InquireItem(pMember, pszItem, 2, (DWORD)-1))
            continue;
        GOBJ_POSITION posMember;
        GOBJ_POSITION posLeader;
        WORD wMemberWorld = pMember->GetWorldID(&posMember)->wGameWorldID;
        if (pLeader->GetWorldID(&posLeader)->wGameWorldID != wMemberWorld)
            continue;
        if (!bDataFirst)
            pData = GetQuestData<sBasicQuestData>(pMember, pQuest->m_dwID);
        if (pData)
        {
            pData->m_bStarted = 1;
            pMember->SaveQuestNow(pQuest->m_dwID);
        }
        request.Param.m_vecParam.push_back(*it);
        pQuest->AddListValue(dwParty, *it);
    }
    g_pEventGameServer->CreateInstanceWorld((const DWORD*)&request);
    return 1;
}

}  // namespace QuestScript
