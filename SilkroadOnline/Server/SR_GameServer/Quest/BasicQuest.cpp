#include "SR_GameServer/Quest/BasicQuest.h"

#include <map>
#include <string.h>

#include "SR_GameServer/GameExtern.h"              // GameReferenceData_FindObjByCodeName
#include "SR_GameServer/GameServerExtern.h"        // g_pGameReferenceData

#include "SR_GameServer/GObjNPCNPC.h"
#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataMisc.h"
#include "ServerCommon/RefDataShop.h"
#include "ServerCommon/RefDataTeleport.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/MapFind.h"
#include "SR_GameServer/QuestGameServer.h"         // Quest::CGameServer
#include "SR_GameServer/Quest/NormalEvent.h"       // g_pEventGameServer

RefObjQuestIDMap g_mapRefObjQuestIDs;

// 0xD24E84 (QuestBase.h).
RefObjQuestIDMap g_mapRefObjEventIDs;

// CBasicQuest::vf79 (0x926B20).
int CQuestBase::RegisterAtRefObj(const char* pszCodeName)
{
    std::string strCodeName(pszCodeName, strlen(pszCodeName));
    if (!g_pGameReferenceData)
        BSAssertFail();
    const BYTE* pRefObj = GameReferenceData_FindObjByCodeName(g_pGameReferenceData, strCodeName);
    if (!pRefObj)
    {
        BSAssertFail();
        return 0;
    }
    const DWORD& dwRefObjID = *(const DWORD*)(pRefObj + 0x08);
    RefObjQuestIDMap::iterator it = g_mapRefObjQuestIDs.find(dwRefObjID);
    if (it == g_mapRefObjQuestIDs.end())
    {
        std::vector<DWORD>* pVec = new std::vector<DWORD>;
        pVec->push_back(m_dwID);
        g_mapRefObjQuestIDs.insert(RefObjQuestIDMap::value_type(dwRefObjID, pVec));
        return 1;
    }
    g_mapRefObjQuestIDs[dwRefObjID]->push_back(m_dwID);
    return 1;
}

// sub_91B900 (checked iterators: find, then the value of the node).
CReferenceData::RefQuestRewardItemGroupMap* CReferenceData::FindQuestRewardItems(DWORD dwQuestID)
{
    RefQuestRewardItemsMap::iterator it = m_mapQuestRewardItems.find(dwQuestID);
    if (it == m_mapQuestRewardItems.end())
        return NULL;
    return it->second;
}

// Obj::SetField_0x56C (0x927A40)
CBasicQuest* CBasicQuest::Set56C(BYTE byValue)
{
    m_by56C = byValue;
    return this;
}

// Obj::SetField_0x484 (0x927A50)
CBasicQuest* CBasicQuest::Set484(DWORD dwValue)
{
    m_dw484 = dwValue;
    return this;
}

// Obj::GetField_0x48C (0x9286D0)
DWORD CBasicQuest::Get48C() const
{
    return m_dw48C;
}

// sub_9286E0
void CBasicQuest::Sub9286E0(DWORD dwValue)
{
    ((PFN_SLOT_1)GetSlot(57))(this, dwValue);
    m_mapValue.insert(std::map<BYTE, DWORD>::value_type(m_by495, dwValue));
}

// sub_928720
int CBasicQuest::CallSlot93(DWORD dwValue)
{
    return ((PFN_SLOT_2)GetSlot(93))(this, dwValue, 1);
}

// sub_928730
BASIC_QUEST_570* CBasicQuest::Get570(BASIC_QUEST_570* pOut)
{
    *pOut = m_570;
    return pOut;
}

// sub_928740
CBasicQuest* CBasicQuest::Set570(WORD wValue)
{
    m_570.wValue = wValue;
    m_570.wSet = 1;
    return this;
}

// sub_928760: the arguments go to the slot in the other order.
int CBasicQuest::CallSlot70(DWORD dwFirst, DWORD dwSecond)
{
    return ((PFN_SLOT_2)GetSlot(70))(this, dwSecond, dwFirst);
}

// sub_928780
int CBasicQuest::CallSlot59(DWORD dwValue)
{
    return ((PFN_SLOT_1)GetSlot(59))(this, dwValue);
}

// sub_928790
int CBasicQuest::CallSlot63(DWORD dwValue)
{
    return ((PFN_SLOT_2)GetSlot(63))(this, dwValue, 0);
}

// Obj::GetField_0x308 (0x9287A0)
DWORD CBasicQuest::Get308() const
{
    return m_dw308;
}

// Obj::GetField_0x300 (0x9287B0)
DWORD CBasicQuest::Get300() const
{
    return m_dw300;
}

// sub_91B9E0. +31 stays as it is.
sQuestMission12::sQuestMission12()
{
    m_by1B = 3;
    m_by1C = 3;
    m_dw15 = 0;
    m_by19 = 0;
    m_by1A = 0;
    m_byCount = 0;
    *(DWORD*)&m_ab1E[0] = 0;
    *(WORD*)&m_ab1E[4] = 0;
    m_by24 = 2;
    m_by35 = 0;
    m_dw36 = 1;
}

// sub_AD0840.
sQuestWorldLayer g_aBaekryoung17WorldLayer[BAEKRYOUNG17_WORLD_LAYER_COUNT];

// ---------------------------------------------------------------------------------------------
// Chunk 59

// 0xD6750C
std::vector<CBasicQuest*> g_vecBasicQuest;

// sub_9186A0
int BasicQuest_GetCount()
{
    return (int)g_vecBasicQuest.size();
}

// sub_9154E0: the code names as C strings (the short-string buffer below 16 characters).
bool QuestEntry_LessByLevel(const sQuestCodeNameEntry* pA, DWORD /*dwUnused*/,
                            const sQuestCodeNameEntry* pB)
{
    BYTE byLevelA = (BYTE)g_pEventGameServer->GetQuestLevelByCodeName(pA->m_strCodeName.c_str());
    BYTE byLevelB = (BYTE)g_pEventGameServer->GetQuestLevelByCodeName(pB->m_strCodeName.c_str());
    return byLevelA < byLevelB;
}

// sub_915530: the result WORD of slot 140 starts at 0.
int QuestScript_RemoveItems(DWORD dwItem, IGObj* pObj)
{
    DWORD dwResult = 0;
    int nResult = pObj->InquireSameItem(0, dwItem, 1, (DWORD)-1, 1);
    for (int nCount = nResult; nResult; nCount = nResult)
    {
        int nSlot = pObj->InquireSameItem(0, dwItem, 0, (DWORD)-1, 1);
        nResult = pObj->DelItem_EXT(0, (DWORD)nSlot, (DWORD)nCount, (DWORD)(DWORD_PTR)&dwResult,
                                    0, 0);
        if ((WORD)dwResult != 1)
            break;
        nResult = pObj->InquireSameItem(0, dwItem, 1, (DWORD)-1, 1);
    }
    return nResult;
}
