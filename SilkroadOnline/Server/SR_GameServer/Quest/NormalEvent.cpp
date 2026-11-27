#include "SR_GameServer/Quest/NormalEvent.h"

#include <stdlib.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataObj.h"            // RefObjCommon
#include "ServerCommon/RefDataQuest.h"          // CReferenceData::FindEventReward
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/GameExtern.h"              // GameReferenceData_FindObj
#include "SR_GameServer/GameServerExtern.h"        // g_pGameReferenceData
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/QuestGameServer.h"
#include "SR_GameServer/Quest/QuestScriptUtil.h"   // sQuestMenuContext
#include "BSLib/thread/ScriptState.h"             // g_EventScriptState
#include <string>

#include <math.h>
#include "EngineCommon/EngineMath.h"                // RegionID::Normalize
#include "SR_GameServer/GObj.h"
#include <string.h>
#include "SR_GameServer/SiegeFortressMgr.h"
#include "NavMesh_new/RegionID.h"

namespace
{

// What a std::vector leaves in eax after an operation that ended at its end pointer.
template <class V>
inline int VectorEndPtr(V& vec)
{
    return (int)(INT_PTR)vec.end()._Myptr;
}

// 0x559C70 (ReturnConst_0_6, folded: xor eax, eax / ret): LuaHisilkroadUpdate and LuaChkRevItem.
int LuaReturnZero(lua_State* L)
{
    return 0;
}

struct sScriptFunction
{
    lua_CFunction   fn;
    const char*     pszName;
};

// The registration order of sub_933210.
const sScriptFunction s_aEventScriptFunction[] =
{
    { SetEventOne,                   "SetEventOne" },
    { SetEventTwo,                   "SetEventTwo" },
    { InsertPayItemCodeName,         "InsertPayItemCodeName" },
    { InsertPayItemRatio,            "InsertPayItemRatio" },
    { InsertMenuStringList,          "InsertMenuStringList" },
    { LuaInquirSameItem,             "LuaInquirSameItem" },
    { LuaShowMenu,                   "LuaShowMenu" },
    { LuaSetCurPage,                 "LuaSetCurPage" },
    { LuaFindEmptySlotNum,           "LuaFindEmptySlotNum" },
    { LuaAddItem_EXT,                "LuaAddItem_EXT" },
    { LuaDelItem_EXT,                "LuaDelItem_EXT" },
    { LuaDeleteObject,               "LuaDeleteObject" },
    { LuaGetEventID,                 "LuaGetEventID" },
    { LuaGetDropItemCount,           "LuaGetDropItemCount" },
    { LuaTerminateMenu,              "LuaTerminateMenu" },
    { LuaRanged_rand_f,              "LuaRanged_rand_f" },
    { LuaGetPayItemRatio,            "LuaGetPayItemRatio" },
    { LuaGetPayItemCount,            "LuaGetPayItemCount" },
    { LuaNpcHandlerNum,              "LuaNpcHandlerNum" },
    { LuaSpawnObject,                "LuaSpawnObject" },
    { LuaRangedRand,                 "LuaRangedRand" },
    { LuaRangedRandMinMax,           "LuaRangedRandMinMax" },
    { LuaSetEventMultiNpc,           "LuaSetEventMultiNpc" },
    { LuaNpcMethodCanAchieveEvent,   "LuaNpcMethodCanAchieveEvent" },
    { LuaCompareGold,                "LuaCompareGold" },
    { LuaOffGold,                    "LuaOffGold" },
    { LuaInsertNpc,                  "LuaInsertNpc" },
    { LuaInsertDropItem,             "LuaInsertDropItem" },
    { LuaGetPlayerLevel,             "LuaGetPlayerLevel" },
    { LuaGetCurPage,                 "LuaGetCurPage" },
    { LuaOtherEventFlag,             "LuaOtherEventFlag" },
    { LuaNpcSpownCount,              "LuaNpcSpownCount" },
    { LuaInsertEvent,                "LuaInsertEvent" },
    { LuaInsertFunctionStringList,   "LuaInsertFunctionStringList" },
    { LuabChkHiSilkEvent,            "LuabChkHiSilkEvent" },
    { LuaGetCountEmptyInventory,     "LuaGetCountEmptyInventory" },
    { LuaGetEventMenuResponse,       "LuaGetEventMenuResponse" },
    { LuaGetItemSize,                "LuaGetItemSize" },
    { LuaSetNpcTalkMenu,             "LuaSetNpcTalkMenu" },
    { LuaDeleteNpc,                  "LuaDeleteNpc" },
    { LuaSetEventTimer,              "LuaSetEventTimer" },
    { LuaReturnZero,                 "LuaHisilkroadUpdate" },
    { LuabChkHiSilkEvent,            "LuaChkCurTimeEventItem" },
    { LuaReturnZero,                 "LuaChkRevItem" },
    { LuaDisPlayEnableTalkMenuItem,  "LuaDisPlayEnableTalkMenuItem" },
    { LuabChkHiSilkEvent,            "LuabEnableTalkMenu" },
    { LuaGiveEventPoint_EXP_Gold,    "LuaGiveEventPoint_EXP_Gold" },
    { LuaEventInQuireSameItem,       "LuaEventInQuireSameItem" },
    { LuaShowEventRewardWindow,      "LuaShowEventRewardWindow" },
    { LuabSetPayEvent,               "LuabSetPayEvent" },
    { LuaEngageBuffSkill,            "LuaEngageBuffSkill" },
    { LuaIsActiveBuff,               "LuaIsActiveBuff" },
    { LuaRanged_rand_n,              "LuaRanged_rand_n" },
    { LuaShowMenuCommon,             "LuaShowMenuCommon" },
    { LuaGetPlayerGender,            "LuaGetPlayerGender" },
};

}  // namespace

CQuestScriptData* g_pQuestScriptData = NULL;    // 0xC826F4

CQuestScriptData* g_pEventScriptData = NULL;    // 0xC82780

// sub_92CD90. The members are constructed in order (the request, the zeroed position and
// values, the block, the two lists, the "Event" string, the vector); then everything from +0x30
// up to the lists is zero-filled.
CQuestScriptData::CQuestScriptData()
    : m_dw780(0), m_dw784(0), m_w788(0), m_strKind("Event")
{
    m_vPos.z = 0.0f;
    m_vPos.y = 0.0f;
    m_vPos.x = 0.0f;
    memset(m_ab030, 0, 0x778);
    // BUG(GS-2010): the block is zero-filled after its string, vectors and map were constructed:
    // their pointers become NULL (the map's head node and any string buffer leak) and the map
    // is left without a head node.
    memset(&m_Block, 0, 0x2FE0);
}

Quest::CGameServer* g_pEventGameServer = NULL;  // 0xC8277C

// 0xD6D580: the text of the unhandled event message.
char g_szQuestDebugText[0x400];

// ---------------------------------------------------------------------------------------------
// sEventRewardItem / sEventReward

// sub_92DB00
sEventRewardItem::sEventRewardItem()
{
    m_fRatio = 0.0f;
    m_dwRefItemID = 0;
    m_dwCount = 0;
    m_bSelected = 0;
    m_strRentCodeName.clear();
}

// sub_92DB70
sEventReward::sEventReward()
{
    Clear();
}

// sub_92DBD0
sEventReward::~sEventReward()
{
    // BUG(GS-2011): the items are only freed when the map is empty, so the items of a loaded
    // reward are never freed.
    if (m_mapItem.empty())
    {
        for (ItemMap::iterator it = m_mapItem.begin(); it != m_mapItem.end(); ++it)
        {
            sEventRewardItem* pItem = it->second;
            if (pItem)
                delete pItem;
        }
    }
    m_mapItem.clear();
}

// sub_92DCC0
void sEventReward::Clear()
{
    m_nGold = 0;
    m_nExp = 0;
    m_nSPExp = 0;
    m_nSkillPoint = 0;
    m_byHwanLevel = 0;
    m_byInventoryExpand = 0;
    m_byItemCount = 0;
    m_byType = 0;
    m_mapItem.clear();
}

// ---------------------------------------------------------------------------------------------
// CEventScriptHost

// sub_9307A0
CEventScriptHost::CEventScriptHost()
{
    g_EventScriptState.Open();
    EventScript_RegisterFunctions();
    // BUG(GS-2030): the data of the previous event is not freed.
    g_pEventScriptData = NULL;
    g_pEventScriptData = new CQuestScriptData;
}

// ---------------------------------------------------------------------------------------------
// CNormalEvent

// vf02. The handlers are reached by tail jumps: their result is the result.
int CNormalEvent::RaiseEvent(DWORD dwArg1, DWORD dwEvent, DWORD dwKind, DWORD dwPlayer)
{
    IGObj* pObj = (IGObj*)(DWORD_PTR)dwArg1;
    IGObj* pPlayer = (IGObj*)(DWORD_PTR)dwPlayer;
    int nKind = (int)dwKind;
    switch (dwEvent)
    {
    case 1:
        return OnEvent01(pObj, 1, nKind, pPlayer);
    case 4:
        return OnEvent04(pObj, 4, nKind, pPlayer);
    case 6:
        return OnEvent06(pObj, 6, nKind, pPlayer);
    case 9:
        return OnEvent09(pObj, 9, nKind, pPlayer);
    case 11:
        return OnEvent11(pObj, 11, nKind, pPlayer);
    case 15:
        return OnEvent15(pObj, 15, nKind, pPlayer);
    case 20:
        return OnEvent20(pObj, 20, nKind, pPlayer);
    case 21:
        return OnEvent21(pObj, 21, nKind, pPlayer);
    case 28:
        return OnEvent28(pObj, 28, nKind, pPlayer);
    case 60:
        return OnEvent60(pObj, 60, nKind, pPlayer);
    default:
        BSAssertFail();
        StringCchPrintfA(g_szQuestDebugText, 0x400, "UNHANDLED QUEST EVENT!! EVENTID[%d]",
                         dwEvent);
        OutputDebugStringA(g_szQuestDebugText);
        // eax is what OutputDebugStringA left.
        return 0;
    }
}

// vf03: the player's volatile data of the event gets the handlers of the events 4, 9, 15, 21
// (DWORDs 0 .. 3) and 28 (DWORD 5). Returns the last handler.
int CNormalEvent::OnAccepted(CGObjPC* pPC)
{
    IGObj* pObj = pPC;
    DWORD* pData = (DWORD*)(DWORD_PTR)pObj->GetVolatileEventData(m_dwID);
    pData[0] = (DWORD)(DWORD_PTR)pObj->RegisterEventHandler(1, m_dwID, 4);
    pData[1] = (DWORD)(DWORD_PTR)pObj->RegisterEventHandler(1, m_dwID, 9);
    pData[2] = (DWORD)(DWORD_PTR)pObj->RegisterEventHandler(1, m_dwID, 15);
    pData[3] = (DWORD)(DWORD_PTR)pObj->RegisterEventHandler(1, m_dwID, 21);
    int nResult = (int)(DWORD_PTR)pObj->RegisterEventHandler(1, m_dwID, 28);
    pData[5] = (DWORD)nResult;
    return nResult;
}

// vf04: every NPC drops its three handlers, the NPC list is emptied. eax: 0 after emptying a
// filled list, the end pointer of an empty one.
int CNormalEvent::Slot04()
{
    g_pEventGameServer->Log(0, "Quest Uninitialize: %s[%d]", m_strCodeName.c_str(), m_dwID);
    int nIndex = 0;
    for (std::vector<CGObjChar*>::iterator it = m_vecNPC.begin(); it != m_vecNPC.end();
         ++it, ++nIndex)
    {
        IGObj* pNPC = *it;
        pNPC->UnregisterEventHandler(m_aadwNPCHandler[nIndex][0]);
        pNPC->UnregisterEventHandler(m_aadwNPCHandler[nIndex][1]);
        pNPC->UnregisterEventHandler(m_aadwNPCHandler[nIndex][2]);
    }
    int nResult = m_vecNPC.empty() ? VectorEndPtr(m_vecNPC) : 0;
    m_vecNPC.clear();
    return nResult;
}

// vf16
int CNormalEvent::Slot16(DWORD dwValue, DWORD dwObj)
{
    int nIndex = FindNPCIndex(dwObj);
    m_aadwNPCHandler[nIndex][0] = dwValue;
    return nIndex * 32;
}

// vf17: the event set up after its script: the flags, the config of the derived event, the pay
// items checked, the NPCs, the cumulative ratios and the first drop item.
int CNormalEvent::Slot17()
{
    m_nDropItemCount = 1;
    m_byEvent = 1;
    m_nAutoQuest = 1;
    m_byGlobalEvent = 1;
    if (!SetupConfig())
    {
        BSAssertFail();
        g_pEventGameServer->Log(0x2000001, "Quest SetupConfig fail : %d", m_dwID);
        return 0;
    }
    for (int i = 0; i < m_nPayItemCount; ++i)
    {
        if (!g_pEventGameServer->IsRefObjCodeName(m_apszPayItem[i]))
        {
            BSAssertFail();
            g_pEventGameServer->Log(0x2000001, "false codename[ ITEM] in Quest : %s[%d] -> %s",
                                    m_strCodeName.c_str(), m_dwID, m_apszPayItem[i]);
            return 0;
        }
        if (m_vecPayItemCount.size() != 0 && m_vecPayItemCount[i] == -1)
        {
            BSAssertFail();
            g_pEventGameServer->Log(0x2000001,
                                    "Check each pay item count in Quest : %s[%d]. Item[%s] -> "
                                    "Count[%d]",
                                    m_strCodeName.c_str(), m_dwID, m_apszPayItem[i],
                                    m_vecPayItemCount[i]);
            return 0;
        }
    }
    SetupNPCs();
    BuildCumulativeRatios();
    if (m_apszDropItem[0] && !CheckItemCodeName(m_apszDropItem[0]))
    {
        BSAssertFail();
        return 0;
    }
    return 1;
}

// vf25: for every drop item (the first code name) the player has, one pay item (picked by
// PickPayItemIndex; index 0 gives 10 of the first) is added and one drop item taken.
int CNormalEvent::GiveEventItems(IGObj* pObj)
{
    DWORD dwResult = 0;
    int nCount = pObj->InquireSameItem(0, (DWORD)(DWORD_PTR)m_apszDropItem[0], 2, (DWORD)-1, 1);
    if (nCount <= 0)
        return 1;
    int i = 0;
    for (;;)
    {
        BYTE byIndex = (BYTE)PickPayItemIndex(pObj);
        if (byIndex)
            pObj->AddItem_EXT(0, m_apszPayItem[byIndex], 1, &dwResult, 1, 0, 0, 0, 0, 1, 0, 0);
        else
            pObj->AddItem_EXT(0, m_apszPayItem[0], 10, &dwResult, 1, 0, 0, 0, 0, 1, 0, 0);
        if ((WORD)dwResult != 1)
            return 0;
        BYTE bySlot = (BYTE)pObj->InquireSameItem(0, (DWORD)(DWORD_PTR)m_apszDropItem[0], 0, 0,
                                                  1);
        // The slot is written into the low byte of the argument slot that held the player: the
        // upper three bytes of the DWORD passed are the player pointer's.
        DWORD dwSlot = ((DWORD)(DWORD_PTR)pObj & 0xFFFFFF00) | bySlot;
        pObj->DelItem_EXT(0, dwSlot, 1, (DWORD)(DWORD_PTR)&dwResult, 0, 0);
        if ((WORD)dwResult != 1)
        {
            BSAssertFail();
            g_pEventGameServer->Log(0x1000000,
                                    " don`t have EventItem! CharName[%s] QuestID[%d] code[%d]",
                                    pObj->GetCharName(), m_dwID, (WORD)dwResult);
            return 0;
        }
        if (++i >= nCount)
            return 1;
    }
}

// vf26: the reward of the event to the player: the items (every one, or the selected ones of
// the types 1 / 2), experience and SP experience (with the source's game ID), gold (at most
// 10,000,000, written back), inventory expansion, skill points, the Hwan level; then a backup
// and the log line 204.
int CNormalEvent::GiveReward(IGObj* pObj, IGObj* pSource)
{
    DWORD dwResult = 0;
    if (m_Reward.m_byType == 2)
        PickRandomReward();
    if (!HasRewardSlots(pObj))
        return 0;
    for (sEventReward::ItemMap::iterator it = m_Reward.m_mapItem.begin();
         it != m_Reward.m_mapItem.end(); ++it)
    {
        sEventRewardItem* pItem = it->second;
        if (!pItem)
            return 0;
        if ((BYTE)(m_Reward.m_byType - 1) > 1 || pItem->m_bSelected)
        {
            if (!g_pGameReferenceData)
                BSAssertFail();
            const RefObjCommon* pRef = (const RefObjCommon*)GameReferenceData_FindObj(
                g_pGameReferenceData, pItem->m_dwRefItemID);
            if (!pRef)
                return 0;
            const char* pszCodeName = pRef->CodeName128.c_str();
            const char* pszRent = pItem->m_strRentCodeName.c_str();
            if (!g_pGameReferenceData)
                BSAssertFail();
            if (GameReferenceData_FindB0CByName(pszRent, g_pGameReferenceData))
            {
                pObj->AddItem_EXT(0, pszCodeName, pItem->m_dwCount, &dwResult, 1, 0, 0, 0, 0, 1,
                                  0, (int)(INT_PTR)pItem->m_strRentCodeName.c_str());
            }
            else
            {
                pObj->AddItem_EXT(0, pszCodeName, pItem->m_dwCount, &dwResult, 1, 0, 0, 0, 0, 1,
                                  0, 0);
            }
            if ((WORD)dwResult != 1)
                return 0;
        }
    }
    ClearRewardSelection();
    int nExp = m_Reward.m_nExp;
    if (nExp > 0 || m_Reward.m_nSPExp > 0)
    {
        int nSPExp = m_Reward.m_nSPExp;
        pObj->OffsetExpPoint((int)pSource->GetGameID(), (DWORD)nExp, nExp >> 31, nSPExp,
                             nSPExp >> 31, 0);
    }
    int nGold = m_Reward.m_nGold;
    if (nGold > 0)
    {
        if (nGold >= 10000000)
            nGold = 10000000;
        m_Reward.m_nGold = nGold;
        pObj->OffsetGold((__int64)nGold, 1, 1, 1);
    }
    if (m_Reward.m_byInventoryExpand)
        pObj->ExpandInventory2(m_Reward.m_byInventoryExpand);
    if (m_Reward.m_nSkillPoint > 0)
        pObj->OffsetSkillPoint(m_Reward.m_nSkillPoint, 1);
    if (m_Reward.m_byHwanLevel)
        pObj->UpdateHwanLevel(m_Reward.m_byHwanLevel);
    pObj->BackupData(128, 0);
    g_pEventGameServer->LogChar(pObj, 204, m_dwID, 0, 0);
    return 1;
}

// vf28: every NPC of the code name gets the handlers of the events 1, 11 and 60, the
// interaction 2, the talk menu title and the talk menu item. Returns the count of the search
// when it is not positive, else the end pointer of the NPC list.
int CNormalEvent::SetupNPCs()
{
    if (!m_pszNPCCodeName)
        return 0;
    int nResult = g_pEventGameServer->FindNPCsByCodeName(m_pszNPCCodeName, &m_vecNPC);
    if (nResult <= 0)
        return nResult;
    DWORD* pHandler = m_aadwNPCHandler[0];
    for (std::vector<CGObjChar*>::iterator it = m_vecNPC.begin(); it != m_vecNPC.end(); ++it)
    {
        IGObj* pNPC = *it;
        if (pNPC)
        {
            pHandler[0] = (DWORD)(DWORD_PTR)pNPC->RegisterEventHandler(1, m_dwID, 1);
            pHandler[1] = (DWORD)(DWORD_PTR)pNPC->RegisterEventHandler(1, m_dwID, 11);
            pHandler[2] = (DWORD)(DWORD_PTR)pNPC->RegisterEventHandler(1, m_dwID, 60);
            pNPC->AddAvailableInteraction(2);
            pNPC->SetTalkMenuTitle(m_dwTalkMenuTitle);
            pNPC->RegisterTalkMenuItem(m_dwTalkMenuItem, pHandler[0], 0);
        }
        pHandler += 8;
    }
    return VectorEndPtr(m_vecNPC);
}

// vf31: the reward of the event ID from the reference data (_RefEventReward and its items).
// 0 without the reward or its items, or for an item that is there already (logged).
int CNormalEvent::LoadReward(DWORD dwEventID)
{
    if (!g_pGameReferenceData)
        BSAssertFail();
    RefEventRewardRow* pRow =
        ((CReferenceData*)g_pGameReferenceData)->FindEventReward(dwEventID);
    if (!pRow)
        return 0;
    BOOL bNoRef = g_pGameReferenceData == NULL;
    m_Reward.m_nGold = (int)pRow->dw08;
    m_Reward.m_nExp = (int)pRow->dw0C;
    m_Reward.m_nSPExp = (int)pRow->dw10;
    m_Reward.m_byType = pRow->b04;
    m_Reward.m_nSkillPoint = (int)pRow->dw14;
    m_Reward.m_byHwanLevel = pRow->b18;
    m_Reward.m_byInventoryExpand = pRow->b19;
    m_Reward.m_byItemCount = pRow->b05;
    if (bNoRef)
        BSAssertFail();
    CReferenceData::RefEventRewardItemList* pList =
        GameRefData_FindEventRewardItems(g_pGameReferenceData, dwEventID);
    if (!pList)
        return 0;
    for (CReferenceData::RefEventRewardItemList::iterator it = pList->begin();
         it != pList->end(); ++it)
    {
        RefEventRewardItemsRow* pItemRow = it->second;
        DWORD dwRefItemID = pItemRow->ItemObjID;
        if (m_Reward.m_mapItem.find(dwRefItemID) != m_Reward.m_mapItem.end())
        {
            g_pEventGameServer->Log(0x2000001,
                                    "Overlapped Event Reward RefItemID : EventID(%d), "
                                    "RefItemID(%d)",
                                    dwEventID, dwRefItemID);
            return 0;
        }
        sEventRewardItem* pItem = new sEventRewardItem;
        pItem->m_dwRefItemID = pItemRow->ItemObjID;
        pItem->m_dwCount = pItemRow->dw08;
        pItem->m_fRatio = pItemRow->f0C;
        pItem->m_bSelected = 0;
        pItem->m_strRentCodeName.assign(pItemRow->str10, 0, std::string::npos);
        m_Reward.m_mapItem.insert(sEventReward::ItemMap::value_type(dwRefItemID, pItem));
    }
    return 1;
}

// vf32: one item selected by a random percentage over the summed ratios. 0 when none is
// reached or for a NULL item.
int CNormalEvent::PickRandomReward()
{
    float fRand = (float)((double)rand() / 32767.0);
    float fLimit = (float)(fRand * 100.0 + 0.0);
    float fSum = 0.0f;
    for (sEventReward::ItemMap::iterator it = m_Reward.m_mapItem.begin();
         it != m_Reward.m_mapItem.end(); ++it)
    {
        sEventRewardItem* pItem = it->second;
        if (!pItem)
            return 0;
        fSum = pItem->m_fRatio + fSum;
        if (fSum >= fLimit)
        {
            pItem->m_bSelected = 1;
            return 1;
        }
    }
    return 0;
}

// vf33: the player has an empty slot (slot 138's BYTE) for every item of type 0, for every
// selected item of the types 1 / 2. Other types: 0.
int CNormalEvent::HasRewardSlots(IGObj* pObj)
{
    BYTE abSlot[4];
    BYTE byType = m_Reward.m_byType;
    if (byType)
    {
        if ((BYTE)(byType - 1) <= 1)
        {
            BYTE bySelected = 0;
            for (sEventReward::ItemMap::iterator it = m_Reward.m_mapItem.begin();
                 it != m_Reward.m_mapItem.end(); ++it)
            {
                if (it->second->m_bSelected == 1)
                    ++bySelected;
            }
            if (pObj->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)abSlot) >= bySelected)
                return 1;
        }
    }
    else
    {
        int nCount = (int)m_Reward.m_mapItem.size();
        if ((int)pObj->FindEmptySlotNum(0, (DWORD)(DWORD_PTR)abSlot) >= nCount)
            return 1;
    }
    return 0;
}

// vf35: no item selected. Returns the address of the item map.
int CNormalEvent::ClearRewardSelection()
{
    for (sEventReward::ItemMap::iterator it = m_Reward.m_mapItem.begin();
         it != m_Reward.m_mapItem.end(); ++it)
    {
        it->second->m_bSelected = 0;
    }
    return (int)(INT_PTR)&m_Reward.m_mapItem;
}

// vf36 (tail jumps)
int CNormalEvent::OnEvent01(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    if (m_nEvent01Mode == 1)
        return OnEvent29(pObj, nEvent, nKind, pPlayer);
    return OnEvent30(pObj, nEvent, nKind, pPlayer);
}

// vf37: unless the level grade of the object against the player is 4, the player gets the
// handler of event 6.
int CNormalEvent::OnEvent04(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    BYTE byPlayerLevel = pPlayer->GetLevel();
    BYTE byObjLevel = pObj->GetLevel();
    int nGrade = g_pEventGameServer->GetLevelGrade(byObjLevel, byPlayerLevel);
    if (nGrade != 4)
        return (int)(DWORD_PTR)pPlayer->RegisterEventHandler(1, m_dwID, 6);
    return nGrade;
}

// vf38: a killed monster (asserted) drops a random drop item for the player by its ratio (8
// times for a party support monster).
int CNormalEvent::OnEvent06(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    if (!m_apszDropItem[0])
        return 0;       // eax not set here (RaiseEvent's jump target)
    float fRate = 1.0f;
    if (!pObj->IsMonster())
        return BSAssertFail();
    if (pObj->IsPartySupportMonster() == 1)
        fRate = 8.0f;
    int nIndex = rand() % m_nDropItemCount;
    float fRatio = m_afDropRatio[nIndex] * fRate;
    if (!g_pEventGameServer->CheckPercent(fRatio))
        return 0;
    return pObj->ForceDropItem((DWORD)(DWORD_PTR)m_apszDropItem[nIndex], 1, pPlayer->GetGameID(),
                               0, 0, 0, 0, 0);
}

// vf45: the reward item of the kind (the RefItemID the player chose) is selected for type 1.
// Returns the item, or the map's head node when there is no such item.
int CNormalEvent::OnEvent60(IGObj* pObj, int nEvent, int nKind, IGObj* pPlayer)
{
    sEventReward::ItemMap::iterator it = m_Reward.m_mapItem.find((DWORD)nKind);
    if (it == m_Reward.m_mapItem.end())
        return (int)(INT_PTR)it._Mynode();
    sEventRewardItem* pItem = it->second;
    if (pItem && m_Reward.m_byType == 1)
        pItem->m_bSelected = 1;
    return (int)(INT_PTR)pItem;
}

// sub_92F6D0
int CNormalEvent::FindNPCIndex(DWORD dwNPC)
{
    int nIndex = 0;
    for (std::vector<CGObjChar*>::iterator it = m_vecNPC.begin(); it != m_vecNPC.end();
         ++it, ++nIndex)
    {
        if ((DWORD)(DWORD_PTR)*it == dwNPC)
            break;
    }
    return nIndex;
}

// sub_92F500
float* CNormalEvent::BuildCumulativeRatios()
{
    float* pLast = m_afCumRatio;
    m_afCumRatio[0] = m_afRatio[0];
    for (int i = 1; i < m_nRatioCount; ++i)
    {
        m_afCumRatio[i] = m_afRatio[i] + m_afCumRatio[i - 1];
        pLast = &m_afCumRatio[i];
    }
    return pLast;
}

// sub_92F540: a random percentage. Event 10001: the first of the 12 cumulative ratios above it
// (12 when none), plus 4 from index 8 on for a player of gender 0. Events 10006 / 10007 /
// 10011 / 10012: the first cumulative ratio above it (0 when none). Others: the first index
// where the summed ratios reach it (0 when none).
int CNormalEvent::PickPayItemIndex(IGObj* pPlayer)
{
    float fRand = (float)((double)rand() / 32767.0);
    float fLimit = (float)(fRand * 100.0 + 0.0);
    int i;
    switch (m_dwID)
    {
    case 10001:
        for (i = 0; i < 12; ++i)
        {
            if (m_afCumRatio[i] > fLimit)
                break;
        }
        if (i >= 8 && !pPlayer->GetGender())
            return i + 4;
        return i;
    case 10006:
    case 10007:
    case 10011:
    case 10012:
        for (i = 0; i < m_nRatioCount; ++i)
        {
            if (m_afCumRatio[i] > fLimit)
                return i;
        }
        return 0;
    default:
        {
            float fSum = 0.0f;
            for (i = 0; i < m_nRatioCount; ++i)
            {
                fSum = fSum + m_afRatio[i];
                if (fSum >= fLimit)
                    return i;
            }
            return 0;
        }
    }
}

// sub_92FD10
BOOL CNormalEvent::GiveRewardOk(IGObj* pSource, IGObj* pObj)
{
    return GiveReward(pObj, pSource) == 1;
}

// ---------------------------------------------------------------------------------------------

// sub_930750
CReferenceData::RefEventRewardItemList* GameRefData_FindEventRewardItems(
    CGameReferenceData* pRef, DWORD dwEventID)
{
    CReferenceData::RefEventRewardItemsMap& map =
        ((CReferenceData*)pRef)->m_mapEventRewardItems;
    CReferenceData::RefEventRewardItemsMap::iterator it = map.find(dwEventID);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_931BE0
int LuaTerminateMenu(lua_State* L)
{
    g_pEventScriptData->m_pPlayer->TerminateMenu();
    return 0;
}

// sub_9322A0
int LuaDeleteObject(lua_State* L)
{
    IGObj* pObj = g_pEventScriptData->m_pObject;
    pObj->SetLifeState(3, 255, 0.0f);
    pObj->UnregisterEventHandler(0);
    return 0;
}

// sub_9322E0
int LuaNpcSpownCount(lua_State* L)
{
    ++g_pEventScriptData->m_nNpcSpawnCount;
    return 0;
}

// sub_9330D0
CQuestScriptData* EventScriptData_ResetListCounts()
{
    CQuestScriptData* pData = g_pEventScriptData;
    pData->m_ListA.m_nCount = 0;
    pData->m_ListB.m_nCount = 0;
    return pData;
}

// sub_9330F0 (x87: the intermediate values are kept as floats where the original stores them).
void EventScript_RandomizeSpawnPos(Vector3* pPos, float fRange, WORD* pRegion, float fMinDist)
{
    if (fRange <= 0.000001f)
        return;
    if (!(1.0f < fRange))
        fRange = 1.0f;
    float fThird = (float)(fRange / 3.0);
    double dBase = fThird;
    int nRoll = rand() % 101;
    if (nRoll < 70)
        dBase = dBase + dBase;
    else if (nRoll >= 90)
        dBase = 0.0;
    float fDist = (float)dBase;
    float fRand = (float)((double)rand() / 32767.0);
    fRand = fRand * fThird;
    fDist = fRand + fDist;
    if (fMinDist > fDist)
        fDist = fMinDist;
    float fAngleRand = (float)((double)rand() / 32767.0);
    float fAngle = (float)(fAngleRand * 6.283185482025146 + 0.0);
    pPos->x = (float)(cos((double)fAngle) * fDist + pPos->x);
    pPos->z = (float)(sin((double)fAngle) * fDist + pPos->z);
    RegionID::Normalize(pPos, pRegion);
}

// sub_933210
bool EventScript_RegisterFunctions()
{
    bool bResult = false;
    for (size_t i = 0; i < _countof(s_aEventScriptFunction); ++i)
    {
        bResult = g_EventScriptState.Register(s_aEventScriptFunction[i].fn,
                                              s_aEventScriptFunction[i].pszName);
    }
    return bResult;
}

// ---------------------------------------------------------------------------------------------
// Chunk 60

// sub_930820. BUG(GS-2391): the find handle is never closed (see QuestScript_LoadFiles).
int EventScript_LoadFiles()
{
    std::string strPath;
    strPath.assign("./Script/VIETNAM/", 0x11);
    strPath.append("*.sct", 5);
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(strPath.c_str(), &findData);
    if (hFind != INVALID_HANDLE_VALUE)
    {
        strPath.assign("./Script/VIETNAM/", 0x11);
        strPath.append(findData.cFileName, strlen(findData.cFileName));
        if (!g_EventScriptState.DoFile(strPath.c_str()))
        {
            BSAssertFail();
            return 0;
        }
        while (FindNextFileA(hFind, &findData))
        {
            strPath.assign("./Script/VIETNAM/", 0x11);
            strPath.append(findData.cFileName, strlen(findData.cFileName));
            if (!g_EventScriptState.DoFile(strPath.c_str()))
            {
                BSAssertFail();
                return 0;
            }
        }
    }
    return 1;
}

// vf27 (0x92E9A0): the same code as CBasicQuest::vf79 (0x926B20).
int CNormalEvent::CheckItemCodeName(const char* pszCodeName)
{
    return RegisterAtRefObj(pszCodeName);
}

// ---------------------------------------------------------------------------------------------
// QT2 templates Q019 / Q020 / Q021: the event script copies of the quest script functions
// LuaSetAchievedSkillPont, LuaGetQuestCurPage / LuaGetMenuResponse and LuaGetJobState
// (QuestBase.cpp). They read the event script data (g_pEventScriptData, its own player +0x770)
// and the event script state.

// sub_932260 "LuaOtherEventFlag" (template Q019): the number argument 1 (default 0.0, as int)
// into the event script data +0x7A0. 0 results.
int LuaOtherEventFlag(lua_State* L)
{
    g_pEventScriptData->m_nOtherEventFlag = (int)g_EventScriptState.OptNumber(1, 0.0);
    return 0;
}

// sub_930D50 "LuaGetCurPage" (template Q020): the page of the player's menu context (signed).
// 1 result.
int LuaGetCurPage(lua_State* L)
{
    sQuestMenuContext* pContext =
        (sQuestMenuContext*)(DWORD_PTR)g_pEventScriptData->m_pPlayer->GetMenuContext();
    g_EventScriptState.PushNumber((double)(int)pContext->m_dwPage);
    return 1;
}

// sub_931830 "LuaGetEventMenuResponse" (template Q020): the answer of the player's menu context
// (signed). 1 result.
int LuaGetEventMenuResponse(lua_State* L)
{
    sQuestMenuContext* pContext =
        (sQuestMenuContext*)(DWORD_PTR)g_pEventScriptData->m_pPlayer->GetMenuContext();
    g_EventScriptState.PushNumber((double)(int)pContext->m_dwResponse);
    return 1;
}

// sub_931130 "LuaGetPlayerLevel" (template Q021): the player's level (slot 73). 1 result.
int LuaGetPlayerLevel(lua_State* L)
{
    int nLevel = g_pEventScriptData->m_pPlayer->GetLevel();
    g_EventScriptState.PushNumber((double)nLevel);
    return 1;
}

// sub_931490 "LuaGetPlayerGender" (template Q021): the player's gender (slot 147). 1 result.
int LuaGetPlayerGender(lua_State* L)
{
    int nGender = g_pEventScriptData->m_pPlayer->GetGender();
    g_EventScriptState.PushNumber((double)nGender);
    return 1;
}
