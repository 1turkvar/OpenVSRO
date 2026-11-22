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

namespace
{

template <class T>
inline T& BasicQuest_Member(CBasicQuest* pQuest, DWORD dwOffset)
{
    return *(T*)((BYTE*)pQuest + dwOffset);
}

inline void* BasicQuest_Slot(CBasicQuest* pQuest, int nSlot)
{
    return (*(void***)pQuest)[nSlot];
}

typedef int (__thiscall* PFN_SLOT_1)(CBasicQuest*, DWORD);

typedef int (__thiscall* PFN_SLOT_2)(CBasicQuest*, DWORD, DWORD);

}  // namespace

// sub_91B900 (checked iterators: find, then the value of the node).
CReferenceData::RefQuestRewardItemGroupMap* CReferenceData::FindQuestRewardItems(DWORD dwQuestID)
{
    RefQuestRewardItemsMap::iterator it = m_mapQuestRewardItems.find(dwQuestID);
    if (it == m_mapQuestRewardItems.end())
        return NULL;
    return it->second;
}

// Obj::SetField_0x56C (0x927A40)
CBasicQuest* BasicQuest_Set56C(CBasicQuest* pQuest, BYTE byValue)
{
    BasicQuest_Member<BYTE>(pQuest, 0x56C) = byValue;
    return pQuest;
}

// Obj::SetField_0x484 (0x927A50)
CBasicQuest* BasicQuest_Set484(CBasicQuest* pQuest, DWORD dwValue)
{
    BasicQuest_Member<DWORD>(pQuest, 0x484) = dwValue;
    return pQuest;
}

// Obj::GetField_0x48C (0x9286D0)
DWORD BasicQuest_Get48C(CBasicQuest* pQuest)
{
    return BasicQuest_Member<DWORD>(pQuest, 0x48C);
}

// sub_9286E0
void BasicQuest_Sub9286E0(DWORD dwValue, CBasicQuest* pQuest)
{
    ((PFN_SLOT_1)BasicQuest_Slot(pQuest, 57))(pQuest, dwValue);
    std::map<BYTE, DWORD>& values = BasicQuest_Member<std::map<BYTE, DWORD> >(pQuest, 0x3FC);
    values.insert(std::map<BYTE, DWORD>::value_type(BasicQuest_Member<BYTE>(pQuest, 0x495),
                                                    dwValue));
}

// sub_928720
int BasicQuest_CallSlot93(CBasicQuest* pQuest, DWORD dwValue)
{
    return ((PFN_SLOT_2)BasicQuest_Slot(pQuest, 93))(pQuest, dwValue, 1);
}

// sub_928730
BASIC_QUEST_570* BasicQuest_Get570(BASIC_QUEST_570* pOut, CBasicQuest* pQuest)
{
    *pOut = BasicQuest_Member<BASIC_QUEST_570>(pQuest, 0x570);
    return pOut;
}

// sub_928740
CBasicQuest* BasicQuest_Set570(CBasicQuest* pQuest, WORD wValue)
{
    BASIC_QUEST_570& value = BasicQuest_Member<BASIC_QUEST_570>(pQuest, 0x570);
    value.wValue = wValue;
    value.wSet = 1;
    return pQuest;
}

// sub_928760: the arguments go to the slot in the other order.
int BasicQuest_CallSlot70(CBasicQuest* pQuest, DWORD dwFirst, DWORD dwSecond)
{
    return ((PFN_SLOT_2)BasicQuest_Slot(pQuest, 70))(pQuest, dwSecond, dwFirst);
}

// sub_928780
int BasicQuest_CallSlot59(CBasicQuest* pQuest, DWORD dwValue)
{
    return ((PFN_SLOT_1)BasicQuest_Slot(pQuest, 59))(pQuest, dwValue);
}

// sub_928790
int BasicQuest_CallSlot63(CBasicQuest* pQuest, DWORD dwValue)
{
    return ((PFN_SLOT_2)BasicQuest_Slot(pQuest, 63))(pQuest, dwValue, 0);
}

// Obj::GetField_0x308 (0x9287A0)
DWORD BasicQuest_Get308(CBasicQuest* pQuest)
{
    return BasicQuest_Member<DWORD>(pQuest, 0x308);
}

// Obj::GetField_0x300 (0x9287B0)
DWORD BasicQuest_Get300(CBasicQuest* pQuest)
{
    return BasicQuest_Member<DWORD>(pQuest, 0x300);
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
