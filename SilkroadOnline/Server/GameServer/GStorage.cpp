#include "GameServer/GStorage.h"

#include <new>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "GameServer/GObj.h"
#include "GameServer/GItem.h"
#include "GameServer/GameExtern.h"
#include "GameServer/CharData.h"

// sub_485E50 (object in esi; GObj.cpp, declared in OpenMarket.h): CGame::RemoveObject.
void Game_RemoveObject(CGObj* pObj);
// Provided by GS203: sub_9742D0 (record in ecx; groups, string pushed; GItem.h of GS21).
void DBRecord_BuildUpdateQuery(CDBRecord* pRecord, int nGroups, std::string* pstrQuery);

static const char s_szStorageFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GStorage.cpp";

// The item record of an item (CGObj +0x34).
static inline CInstanceItem* GItem_GetRecord(CGItem* pItem)
{
    return (CInstanceItem*)GObj_Cast(pItem)->m_pRecord;
}

CGStorage::CGStorage()
{
    m_pOwner = NULL;
    m_nType = -1;
    m_nCapacity = 0;
    m_nSize = 0;
}

CGStorage::~CGStorage()
{
    Clear();
}

void CGStorage::Clear()
{
    for (GItemVector::iterator it = m_vecItem.begin(); it != m_vecItem.end(); ++it)
    {
        if (*it)
            Game_RemoveObject(GObj_Cast(*it));
    }
    m_vecItem.clear();
    m_pOwner = NULL;
    m_nType = -1;
    m_nCapacity = 0;
    m_nSize = 0;
}

int CGStorage::Init(int nAvailable, int nCapacity, int nType, CGObjChar* pOwner,
                    CDBRecordList* pItems, void* pInitData, CDBRecordList* pRentInfos,
                    PCDATA_ITEM_ENTRY* pEntry)
{
    if (m_nSize)
        BSAssertFail();
    if (!pItems)
        BSAssertFail();
    if (!pOwner)
        BSAssertFail();
    if (m_nType != -1)
        BSAssertFail();
    m_nType = nType;
    m_pOwner = pOwner;
    m_nCapacity = nCapacity;
    m_nSize = (nAvailable > nCapacity) ? nCapacity : nAvailable;
    if (!nCapacity || !m_nSize)
        return 1;

    CGObj* pOwnerObj = GObj_Cast(pOwner);
    if (pOwnerObj->IsPC() && pItems->size() > (DWORD)m_nSize)
    {
        // BUG(GS-530): pEntry is read here without the NULL test the rest of Init makes.
        int nUsed = pEntry->vecValue.size() ? (int)pEntry->vecValue.size() : -1;
        LogPrintf(0x2000001,
                  "OBJDBID[%I64d] (Item RowCnt:%d / Available size:%d / Used Slot size:%d)",
                  pOwnerObj->GetID64(), (int)pItems->size(), m_nSize, nUsed);
        BSAssertFail();
        m_nSize = 0;
        return 0;
    }

    if (pEntry && (int)pEntry->vecValue.size() != (int)pItems->size())
    {
        BSAssertFail();
        // The low DWORD of the 64-bit ID goes to %d.
        LogPrintf(0x2000001, "Invalid Inventory Information! OBJDBID[%d] Slot[%d] Item[%d]",
                  (int)pOwnerObj->GetID64(), (int)pEntry->vecValue.size(), (int)pItems->size());
    }

    m_vecItem.resize(m_nCapacity);
    for (GItemVector::iterator itSlot = m_vecItem.begin(); itSlot != m_vecItem.end(); ++itSlot)
        *itSlot = NULL;

    int nIndex = 0;
    CDBRecordList::iterator it = pItems->begin();
    while (it != pItems->end())
    {
        int nSlot = pEntry ? (int)pEntry->vecValue[nIndex] : nIndex;
        CDBRecord* pRecord = *it;
        if (pOwnerObj->IsPC() && m_nCapacity <= nSlot)
        {
            LogPrintf(0x2000001, "[%s] have items over their Inventory Size",
                      pOwnerObj->GetCharName());
            return 0;
        }

        GOBJ_POSITION pos;
        DWORD dwPlace = *(DWORD*)GObj_Cast(m_pOwner)->GetWorldID(&pos);
        CGItem* pItem = (CGItem*)GObjFactory_CreateNPC(dwPlace, pRecord, NULL, pInitData, 1);
        if (!pItem)
            return 0;

        CGObj* pObj = GObj_Cast(pItem);
        if (pObj->IsExpendables() && !pObj->IsGold())
        {
            if (!GItem_GetCount(pItem))
            {
                LogPrintf(0x2000000,
                          "Stockable Item count is 0!! [StorageType: %d, Slot: %d, CodeName: %s]",
                          m_nType, nSlot, pObj->GetCodeName());
                GItem_SetCount(pItem, 1);
            }
            else if (GItem_GetCount(pItem) > GItem_GetMaxStack(pItem))
            {
                LogPrintf(0x2000000,
                          "Stoackable Item count is exceeded maximum count! [StorageType: %d, "
                          "Slot: %d, Count: %d, CodeName: %s]",
                          m_nType, nSlot, GItem_GetCount(pItem), pObj->GetCodeName());
                GItem_SetCount(pItem, GItem_GetMaxStack(pItem));
            }
        }
        if (!AttachRentInfo(pRentInfos, pItem))
            return 0;

        it = pItems->erase(it);
        GItem_SetOwnerChar(pItem, pOwner);
        m_vecItem.at(nSlot) = pItem;
        ++nIndex;
    }
    if (pEntry)
        pEntry->vecValue.clear();
    return 1;
}

BOOL CGStorage::AttachRentInfo(CDBRecordList* pRentInfos, CGItem* pItem)
{
    __int64 nID64 = GObj_Cast(pItem)->GetID64();
    if (!pRentInfos)
        return TRUE;
    for (CDBRecordList::iterator it = pRentInfos->begin(); it != pRentInfos->end(); ++it)
    {
        CInstanceRentItemInfo* pRentInfo = (CInstanceRentItemInfo*)*it;
        if (!pRentInfo || nID64 != pRentInfo->nItemDBID)
            continue;
        if (!GItem_AttachRentInfo(pItem, pRentInfo))
        {
            BSAssertFail();
            return FALSE;
        }
        pRentInfos->erase(it);
        return TRUE;
    }
    return TRUE;
}

BOOL GStorage_CheckType(BYTE byType, BYTE byKind)
{
    switch (byType)
    {
    case 0:
    case 1:
    case 16:
        return byKind != 2;
    case 9:
    case 20:
        return TRUE;
    default:
        return FALSE;
    }
}

void CGStorage::CollectUpdateQueries(StringList* pQueries)
{
    if (m_nType == 1 || !m_pOwner || m_nType == -1)
        return;
    for (int i = 0; i < m_nSize; ++i)
    {
        CGItem* pItem = m_vecItem.at(i);
        if (!pItem)
            continue;
        CInstanceItem* pRecord = GItem_GetRecord(pItem);
        if (!pRecord->ID64)
            continue;
        pRecord->m_qwDirty &= ~(unsigned __int64)1;
        pRecord->m_qwDirty &= ~(unsigned __int64)2;
        std::string strQuery;
        DBRecord_BuildUpdateQuery(pRecord, 2, &strQuery);
        if (strQuery.size())
            pQueries->push_back(strQuery);
    }
}

BOOL CGStorage::IsMovableItem(CGItem* pItem)
{
    if (!pItem)
        return FALSE;
    CInstanceItem* pRecord = GItem_GetRecord(pItem);
    if (!pRecord->ID64)
        return FALSE;
    // CGItem +0x15C (slot 322)
    if (*(DWORD*)((BYTE*)pItem + 0x15C) == 1)
        return FALSE;
    CGObj* pObj = GObj_Cast(pItem);
    if (pObj->IsQuest_n_EventItem() == 1)
        return FALSE;
    if (pObj->IsCashItem() == 1)
        return FALSE;
    if (!pObj->vf286())
        return FALSE;
    if (pObj->IsContainerItem() == 1)
        return FALSE;
    const RefObjCommon* pRef = pRecord->m_pRefObj;
    if (RefObj_IsEquipOfCountry(pRef, 2) == 1)
        return FALSE;
    if (RefObj_IsEquipOfCountry(pRef, 6) == 1)
        return FALSE;
    return TRUE;
}

BOOL CGStorage::SetSize(BYTE bySize)
{
    int nSize = bySize;
    BOOL bResize = (m_nCapacity <= nSize);
    if (m_nCapacity < nSize)
        m_nCapacity = nSize;
    m_nSize = nSize;
    if (bResize)
        m_vecItem.resize(nSize);
    return TRUE;
}

void CGStorage::Clear2()
{
    for (GItemVector::iterator it = m_vecItem.begin(); it != m_vecItem.end(); ++it)
    {
        if (*it)
            Game_RemoveObject(GObj_Cast(*it));
    }
    m_vecItem.clear();
    m_pOwner = NULL;
    m_nCapacity = 0;
    m_nSize = 0;
    m_nType = -1;
}

CGStorageOP* CGStorage::GetOP(const char* pszFunction, int nLine)
{
    if (!m_pOwner)
    {
        BSAssertFail();
        return NULL;
    }
    CGStorageOP* pOP = GStorageOP_Get(m_nType);
    if (!pOP)
    {
        const char* pszName = m_pOwner ? GObj_Cast(m_pOwner)->GetCharName() : "(*unknown*)";
        LogPrintf(0x2000001, "## %s %s %d ## CharName[%s] / StorageType[%d]", s_szStorageFile,
                  pszFunction, nLine, pszName, m_nType);
        BSAssertFail();
        return NULL;
    }
    return pOP;
}

BOOL CGStorage::SetItem(int nSlot, CGItem* pItem)
{
    CGStorageOP* pOP = GetOP("CGStorage::SetItem", 622);
    if (!pOP)
        return FALSE;
    return GStorageOP_SetItem(pOP, this, nSlot, pItem);
}

CGItem* CGStorage::PopItem(int nSlot)
{
    CGStorageOP* pOP = GetOP("CGStorage::PopItem", 656);
    if (!pOP)
        return NULL;
    return GStorageOP_PopItem(pOP, this, nSlot);
}

BOOL CGStorage::MoveItem(int nFrom, int nTo)
{
    CGStorageOP* pOP = GetOP("CGStorage::MoveItem", 690);
    if (!pOP)
        return FALSE;
    return GStorageOP_MoveItem(pOP, this, nFrom, nTo);
}

CGItem* CGStorage::GetItem(int nSlot)
{
    CGStorageOP* pOP = GetOP("CGStorage::GetItem", 724);
    if (!pOP)
        return NULL;
    return GStorageOP_GetItem(pOP, this, nSlot);
}

BOOL CGStorage::SplitItemTo(int nFrom, int nTo, int nCount)
{
    CGStorageOP* pOP = GetOP("CGStorage::SplitItemTo", 758);
    if (!pOP)
        return FALSE;
    return GStorageOP_SplitItemTo(pOP, this, nFrom, nTo, nCount);
}

// ---------------------------------------------------------------------------------------------
// The entry points of the other parts

void GStorage_Construct(CGStorage* pStorage)
{
    new (pStorage) CGStorage;
}

void GStorage_Destruct(CGStorage* pStorage)
{
    pStorage->~CGStorage();
}

void GStorage_Clear(CGStorage* pStorage)
{
    pStorage->Clear();
}

// The row limit is both the available size and the capacity (eax / ecx of sub_4A30E0).
int GStorage_LoadItems(int nRowLimit, CGStorage* pStorage, int nType, DWORD dwOwner,
                       CDBRecordList* pItems, int nArg5, int nArg6, PCDATA_ITEM_ENTRY* pEntry)
{
    return pStorage->Init(nRowLimit, nRowLimit, nType, (CGObjChar*)dwOwner, pItems,
                          (void*)nArg5, (CDBRecordList*)nArg6, pEntry);
}

CGItem* GStorage_GetItem(CGStorage* pStorage, int nSlot)
{
    return pStorage->GetItem(nSlot);
}

CGItem* GStorage_PopItem(CGStorage* pStorage, int nSlot)
{
    return pStorage->PopItem(nSlot);
}

BOOL GStorage_PutItem(CGStorage* pStorage, int nSlot, CGItem* pItem)
{
    return pStorage->SetItem(nSlot, pItem);
}

void Inventory_PutItem(CPCInventory* pInventory, BYTE bySlot, CGItem* pItem)
{
    ((CGStorage*)pInventory)->SetItem(bySlot, pItem);
}
