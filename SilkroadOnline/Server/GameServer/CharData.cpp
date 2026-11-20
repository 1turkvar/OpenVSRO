#include "GameServer/CharData.h"

#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"

namespace
{

// The records of a non-empty list go back to the table of the slot (when there is one), the list
// is emptied (the inlined block of every list of CharData / PCData).
void ReleaseRecords(CDBRecordList& list, unsigned int nTable)
{
    if (list.size() == 0)
        return;
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(nTable);
    if (pTable)
        CDBObjectList_DetachAndClear(&list, pTable);
    list.clear();
}

inline BOOL Record_IsKindOf(CDBRecord* pRecord, CRuntimeClass* pClass)
{
    return pRecord->GetRuntimeClass()->IsDerivedFrom(pClass);
}

} // namespace

// sub_426690: the members in their order, then the three counters.
CharData::CharData()
{
    m_pRecord = NULL;
    m_dw4C = 0;
    m_dwSummonerGameID = 0;
}

// CharData::dtor (0x426570): the call of slot 2 is direct, as in any destructor.
CharData::~CharData()
{
    CharData::Release();
}

// CharData::vf01 (0x426440)
void CharData::Clear()
{
    m_pRecord = NULL;
    m_vecInventorySlot.clear();
    m_listItem.clear();
    m_vecAvatarSlot.clear();
    m_listAvatarItem.clear();
    m_dw4C = 0;
    m_dwSummonerGameID = 0;
    m_listTimedJob.clear();
    m_listBindingOption.clear();
    m_listRentItemInfo.clear();
}

// CharData::vf03 (0x424810)
BOOL CharData::IsEmpty()
{
    return m_pRecord == NULL && m_vecInventorySlot.empty() && m_listItem.empty() && m_listBindingOption.empty();
}

// CharData::vf02 (0x430EB0)
void CharData::Release()
{
    if (!g_pShardDB)
        return;
    if (m_pRecord)
    {
        // The records of the fortress objects are not given back, only let go.
        CDBTable* pTable = NULL;
        BOOL bFree = TRUE;
        if (Record_IsKindOf(m_pRecord, CInstancePC::ThisClass()))
            pTable = GetSingleton_CShardDB()->GetTable(1);
        else if (Record_IsKindOf(m_pRecord, CInstanceSiegeFortressStruct::ThisClass()) ||
                 Record_IsKindOf(m_pRecord, CInstanceSiegeFortressObject::ThisClass()))
            bFree = FALSE;
        else
            pTable = GetSingleton_CShardDB()->GetTable(7);
        if (bFree && pTable)
            pTable->FreeRecord(m_pRecord);
        m_pRecord = NULL;
    }
    if (m_listTimedJob.size())
    {
        CDBTable* pTable = m_listTimedJob.front()->GetOwner();
        if (pTable)
            CDBObjectList_DetachAndClear(&m_listTimedJob, pTable);
        m_listTimedJob.clear();
    }
    m_vecInventorySlot.erase(m_vecInventorySlot.begin(), m_vecInventorySlot.end());
    ReleaseRecords(m_listItem, 4);
    ReleaseRecords(m_listBindingOption, 0x33);
    ReleaseRecords(m_listRentItemInfo, 0x34);
    m_vecAvatarSlot.erase(m_vecAvatarSlot.begin(), m_vecAvatarSlot.end());
    m_listAvatarItem.clear();
    m_dw4C = 0;
    m_dwSummonerGameID = 0;
}

// ---------------------------------------------------------------------------------------------
// PCData

PCData::PCData()
{
    m_dwGoldLow = 0;
    m_dwGoldHigh = 0;
    m_pChestInfo = NULL;
}

// The vector's destructor (sub_44AEE0) gives its records back first (CharDataVector_Release);
// it runs after the map and the lists +C4 / +E4 are destroyed, which has no other effect.
PCData::~PCData()
{
    PCData::Release();
    CharDataVector_Release(&m_vecCharData);
}

void PCData::Clear()
{
    CharData::Clear();
    m_listSkill.clear();
    m_listSkillMastery.clear();
    m_listQuest.clear();
    m_listGameWorldData.clear();
    m_vecCharData.clear();
    m_dwGoldLow = 0;
    m_dwGoldHigh = 0;
    m_pChestInfo = NULL;
    m_mapItemEntry.clear();
    m_listCollectionBook.clear();
}

BOOL PCData::IsEmpty()
{
    return m_pRecord == NULL && m_vecInventorySlot.empty() && m_listItem.empty() &&
           m_listBindingOption.empty() && m_listSkill.empty() && m_listSkillMastery.empty() &&
           m_dwGoldLow == 0 && m_dwGoldHigh == 0;
}

// PCData::vf02 (0x431080)
void PCData::Release()
{
    if (!g_pShardDB)
        return;
    CharData::Release();
    ReleaseRecords(m_listSkill, 5);
    ReleaseRecords(m_listSkillMastery, 6);
    ReleaseRecords(m_listQuest, 0x0A);
    ReleaseRecords(m_listStaticAvatar, 0x13);
    ReleaseRecords(m_listClientConfig, 0x21);
    CharDataVector_Release(&m_vecCharData);
    m_dwGoldLow = 0;
    m_dwGoldHigh = 0;
    if (m_pChestInfo)
    {
        CDBTable* pTable = GetSingleton_CShardDB()->GetTable(0x2F);
        if (pTable)
            pTable->FreeRecord(m_pChestInfo);
        m_pChestInfo = NULL;
    }
    if (m_mapItemEntry.size())
    {
        // The entries stay in the map; only their containers are emptied.
        for (ItemEntryMap::iterator it = m_mapItemEntry.begin(); it != m_mapItemEntry.end();
             ++it)
        {
            PCDATA_ITEM_ENTRY& entry = it->second;
            entry.vecValue.erase(entry.vecValue.begin(), entry.vecValue.end());
            ReleaseRecords(entry.listItem, 4);
        }
    }
}

// sub_431340
void MemoList_Release(CDBRecordList* pList)
{
    ReleaseRecords(*pList, 0x15);
}

// sub_4313B0
void BlockedWhispererList_Release(CDBRecordList* pList)
{
    ReleaseRecords(*pList, 0x24);
}

// sub_431420
void CharDataVector_Release(std::vector<CharData>* pVector)
{
    if (pVector->size() == 0)
        return;
    CDBTable* pCOSTable = GetSingleton_CShardDB()->GetTable(7);
    CDBTable* pItemTable = GetSingleton_CShardDB()->GetTable(4);
    if (!pCOSTable || !pItemTable)
        return;
    for (std::vector<CharData>::iterator it = pVector->begin(); it != pVector->end(); ++it)
        it->Release();
    pVector->erase(pVector->begin(), pVector->end());
}

// sub_4316F0
BOOL PCData_ApplyItemEntry(PCData* pData, CGItem* pItem)
{
    __int64 nKey = GItem_GetID64(pItem);
    PCData::ItemEntryMap::iterator it = pData->m_mapItemEntry.find(nKey);
    if (it == pData->m_mapItemEntry.end())
        return TRUE;
    if (!PCDataItemEntry_Apply(pItem, &it->second))
        return FALSE;
    pData->m_mapItemEntry.erase(it);
    return TRUE;
}
