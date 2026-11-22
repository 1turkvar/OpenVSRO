#include "SR_GameServer/Quest/BasicQuest.h"

#include <map>

#include "SR_GameServer/GObjNPCNPC.h"
#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataMisc.h"
#include "ServerCommon/RefDataShop.h"
#include "ServerCommon/RefDataTeleport.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/MapFind.h"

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
