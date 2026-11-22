#include "SR_GameServer/GStorage.h"

#include <new>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/InstanceCOS.h"
#include "SR_GameServer/GStorageOP.h"

#include <string.h>
#include <strsafe.h>
#include "ServerFramework/LogQueue.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/InstanceItem.h"
#include "SR_GameServer/PCClientConfig.h"
#include "SR_GameServer/Transaction.h"

// sub_485E50 (object in esi; GObj.cpp, declared in OpenMarket.h): CGame::RemoveObject.
void Game_RemoveObject(CGObj* pObj);

static const char s_szStorageFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GStorage.cpp";

static const char* const GSTORAGE_FILE =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GStorage.cpp";

// ---------------------------------------------------------------------------------------------
// CGStorage: the calls into the operation object (GStorage.cpp).

// The operation object of the storage type; an unknown type is logged with the owner's name
// (the caller asserts).
static CGStorageOP* GStorage_FindOP(CGStorage* pStorage, const char* pszFunc, int nLine)
{
    CGStorageOP* pOP = GStorageOP_GetByType(GStorage_GetType(pStorage));
    if (!pOP)
    {
        CGObj* pOwner = GStorage_GetOwner(pStorage);
        LogPrintf(0x2000001, "## %s %s %d ## CharName[%s] / StorageType[%d]", GSTORAGE_FILE,
                  pszFunc, nLine, pOwner ? pOwner->GetCharName() : "(*unknown*)",
                  GStorage_GetType(pStorage));
    }
    return pOP;
}

// The common start of the calls: the owner is asserted (return vNoOwner), an unknown storage
// type is logged and asserted (return vNoOP). Void functions pass nothing for both.
#define GSTORAGE_DISPATCH(pszFunc, nLine, vNoOwner, vNoOP)                                  \
    if (!GStorage_GetOwner(pStorage))                                                       \
    {                                                                                       \
        BSAssertFail();                                                                     \
        return vNoOwner;                                                                    \
    }                                                                                       \
    CGStorageOP* pOP = GStorage_FindOP(pStorage, pszFunc, nLine);                           \
    if (!pOP)                                                                               \
    {                                                                                       \
        BSAssertFail();                                                                     \
        return vNoOP;                                                                       \
    }

// The owner and the items of a storage with an unknown type (sub_4B8AD0 / sub_4B8C30).
static void GStorage_DumpToFatalLog(CGStorage* pStorage, int nFirst, int nEnd)
{
    char szText[0x200];
    memset(szText, 0, sizeof(szText));
    CGObj* pOwner = GStorage_GetOwner(pStorage);
    StringCchPrintfA(szText, 0x200, "PC CharName : %s",
                     pOwner ? pOwner->GetCharName() : "(*unknown*)");
    FatalLog_AppendLine(szText);
    for (int i = nFirst; i < nEnd; ++i)
    {
        CGItem* pItem = GStorage_GetItem(pStorage, i);
        if (!pItem)
            continue;
        char szItem[0x200];
        memset(szItem, 0, sizeof(szItem));
        StringCchPrintfA(szItem, 0x200, "PC Inventory : [slot:%d] %s, %d", i,
                         GObj_Cast(pItem)->GetCodeName(), GItem_GetRecord(pItem)->Data);
        FatalLog_AppendLine(szItem);
    }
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
            if (!pItem->GetStockCount())
            {
                LogPrintf(0x2000000,
                          "Stockable Item count is 0!! [StorageType: %d, Slot: %d, CodeName: %s]",
                          m_nType, nSlot, pObj->GetCodeName());
                pItem->SetStockCount(1);
            }
            else if (pItem->GetStockCount() > GItem_GetMaxStack(pItem))
            {
                LogPrintf(0x2000000,
                          "Stoackable Item count is exceeded maximum count! [StorageType: %d, "
                          "Slot: %d, Count: %d, CodeName: %s]",
                          m_nType, nSlot, pItem->GetStockCount(), pObj->GetCodeName());
                pItem->SetStockCount(GItem_GetMaxStack(pItem));
            }
        }
        if (!AttachRentInfo(pRentInfos, pItem))
            return 0;

        it = pItems->erase(it);
        pItem->SetOwner(GObj_Cast(pOwner));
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
        pRecord->BuildUpdate(strQuery, 2);                              // sub_9742D0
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
    if (!pObj->CanDropFlag2())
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
    CGStorageOP* pOP = GStorageOP_GetByType(m_nType);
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
    return pOP->SetItem(this, nSlot, pItem);
}

CGItem* CGStorage::PopItem(int nSlot)
{
    CGStorageOP* pOP = GetOP("CGStorage::PopItem", 656);
    if (!pOP)
        return NULL;
    return pOP->PopItem(this, nSlot);
}

BOOL CGStorage::MoveItem(int nFrom, int nTo)
{
    CGStorageOP* pOP = GetOP("CGStorage::MoveItem", 690);
    if (!pOP)
        return FALSE;
    return pOP->MoveItem(this, nFrom, nTo);
}

CGItem* CGStorage::GetItem(int nSlot)
{
    CGStorageOP* pOP = GetOP("CGStorage::GetItem", 724);
    if (!pOP)
        return NULL;
    return pOP->GetItem(this, nSlot);
}

CGItem* CGStorage::SplitItemTo(int nFrom, int nTo, int nCount)
{
    CGStorageOP* pOP = GetOP("CGStorage::SplitItemTo", 758);
    if (!pOP)
        return NULL;
    return pOP->SplitItemTo(this, nFrom, nTo, nCount);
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

// sub_4B80F0
BOOL GStorage_SwapItem(CGStorage* pStorage, int nSlot1, int nSlot2)
{
    GSTORAGE_DISPATCH("CGStorage::SwapItem", 792, 0, 0);
    return pOP->SwapItem(pStorage, nSlot1, nSlot2);
}

// sub_4B8170
void GStorage_RemoveItem(CGStorage* pStorage, int nSlot)
{
    GSTORAGE_DISPATCH("CGStorage::RemoveItem", 826, , );
    pOP->RemoveItem(pStorage, nSlot);
}

// sub_4B81E0
void GStorage_RemoveItemByUpdate(CGStorage* pStorage, STORAGE_UPDATE* pUpdate, int nIndex)
{
    GSTORAGE_DISPATCH("CGStorage::RemoveItem", 860, , );
    pOP->RemoveItemByUpdate(pStorage, pUpdate, nIndex);
}

// sub_4B8260
BYTE GStorage_FindFirstEmptySlot(CGStorage* pStorage, int nFirst)
{
    GSTORAGE_DISPATCH("CGStorage::FindFirstEmptySlot", 894, 0, 0xFF);
    return pOP->FindFirstEmptySlot(pStorage, nFirst);
}

// sub_4B82E0
BYTE GStorage_FindTotalEmptySlot(CGStorage* pStorage, int nFirst)
{
    GSTORAGE_DISPATCH("CGStorage::FindTotalEmptySlot", 928, 0, 0);
    return pOP->FindTotalEmptySlot(pStorage, nFirst);
}

// sub_4B8350
CGItem* GStorage_FindSameItem(CGStorage* pStorage, CGItem* pItem, int nFirst, BYTE* pbySlot)
{
    GSTORAGE_DISPATCH("CGStorage::FindSameItem", 962, NULL, NULL);
    return pOP->FindSameItem(pStorage, 1, pItem, nFirst, pbySlot);
}

// sub_4B83D0
CGItem* GStorage_FindItemHasSameTID(CGStorage* pStorage, BOOL bInDB, int nFirst, int nEnd,
                                    WORD wTypeID, BYTE* pbySlot)
{
    GSTORAGE_DISPATCH("CGStorage::FindItemHasSameTID", 996, NULL, NULL);
    return pOP->FindItemHasSameTID(pStorage, bInDB, nFirst, nEnd, wTypeID, pbySlot);
}

// sub_4B8460
CGItem* GStorage_FindItemHasSameRefObj(CGStorage* pStorage, int nFirst, int nEnd,
                                       RefObjCommon* pRefObj, BYTE* pbySlot)
{
    GSTORAGE_DISPATCH("CGStorage::FindItemHasSameRefObj", 1030, NULL, NULL);
    return pOP->FindItemHasSameRefObj(pStorage, 1, nFirst, nEnd, pRefObj, pbySlot);
}

// sub_4B84F0
BYTE GStorage_FindItemSlotFrom(CGStorage* pStorage, CGItem* pItem, int nFirst)
{
    GSTORAGE_DISPATCH("CGStorage::FindItemSlot", 1064, 0, 0xFF);
    return pOP->FindItemSlotFrom(pStorage, pItem, nFirst);
}

// sub_4B8570
BYTE GStorage_FindItemSlot(CGStorage* pStorage, CGItem* pItem)
{
    GSTORAGE_DISPATCH("CGStorage::FindItemSlot", 1099, 0, 0xFF);
    return pOP->FindItemSlot(pStorage, pItem);
}

// sub_4B85F0
CGItem* GStorage_FindItemByDBID(CGStorage* pStorage, __int64 nID64)
{
    GSTORAGE_DISPATCH("CGStorage::FindItemByDBID", 1135, NULL, NULL);
    return pOP->FindItemByDBID(pStorage, nID64);
}

// sub_4B8670
int GStorage_CountCanBeMerged(CGStorage* pStorage, int nSlot, CGItem* pItem)
{
    GSTORAGE_DISPATCH("CGStorage::CountCanBeMerged", 1255, 0, 0);
    return pOP->CountCanBeMerged(pStorage, nSlot, pItem);
}

// sub_4B86F0
int GStorage_CountItemsHasSameRefObj(CGStorage* pStorage, BOOL bInDB, int nFirst, int nEnd,
                                     RefObjCommon* pRefObj)
{
    GSTORAGE_DISPATCH("CGStorage::CountItemsHasSameRefObj", 1289, 0, 0);
    return pOP->CountItemsHasSameRefObj(pStorage, bInDB, nFirst, nEnd, pRefObj);
}

// sub_4B8770
int GStorage_CountItem(CGStorage* pStorage, int nFirst, int nEnd, int nOccupied)
{
    GSTORAGE_DISPATCH("CGStorage::CountItem", 1360, 0, 0);
    return pOP->CountItem(pStorage, nFirst, nEnd, nOccupied);
}

// sub_4B87F0: the storage's own CountItem, not slot 23 of the operation.
int GStorage_CountEmptySlot(CGStorage* pStorage, int nFirst, int nEnd)
{
    GSTORAGE_DISPATCH("CGStorage::CountEmptySlot", 1394, 0, 0);
    return GStorage_CountItem(pStorage, nFirst, nEnd, 0);
}

// sub_4B8870
CGItem* GStorage_GetFirstItem(CGStorage* pStorage, int nEnd, BYTE* pbySlot)
{
    GSTORAGE_DISPATCH("CGStorage::GetFirstItem", 1424, NULL, NULL);
    return pOP->GetFirstItem(pStorage, 0, nEnd, pbySlot);
}

// sub_4B88F0
BYTE GStorage_RandomSelectNonEmptySlotForDeathPenalty(CGStorage* pStorage, DWORD dwArg)
{
    GSTORAGE_DISPATCH("CGStorage::RandomSelectNonEmptySlotForDeathPenalty", 1458, 0, 0xFF);
    return pOP->RandomSelectNonEmptySlotForDeathPenalty(pStorage, dwArg);
}

// sub_4B8970
BOOL GStorage_ItemExists(CGStorage* pStorage, int nFirst)
{
    GSTORAGE_DISPATCH("CGStorage::ItemExists", 1492, 0, 0xFF);
    return pOP->ItemExists(pStorage, nFirst);
}

// sub_4B89F0
BOOL GStorage_CanStoreThisItem(CGStorage* pStorage, CGItem* pItem)
{
    GSTORAGE_DISPATCH("CGStorage::CanStoreThisItem", 1526, 0, 0);
    return pOP->CanStoreThisItem(pStorage, pItem);
}

// sub_4B8A60
void GStorage_MakeAllItemOfflined(CGStorage* pStorage)
{
    GSTORAGE_DISPATCH("CGStorage::MakeAllItemOfflined", 1560, , );
    pOP->MakeAllItemOfflined(pStorage);
}

// sub_4B8AD0
void GStorage_WriteToStream(CGStorage* pStorage, CByteStream* pStream, int nMode)
{
    if (!GStorage_GetOwner(pStorage))
    {
        BSAssertFail();
        return;
    }
    CGStorageOP* pOP = GStorageOP_GetByType(GStorage_GetType(pStorage));
    if (!pOP)
    {
        GStorage_DumpToFatalLog(pStorage, 0, GStorage_GetSlotCount(pStorage));
    }
    // BUG(GS-551): after the dump the call goes through the NULL operation object.
    pOP->WriteToStream(pStorage, pStream, nMode);
}

// sub_4B8C30
void GStorage_WriteRangeToPCData(CGStorage* pStorage, int nFirst, int nEnd)
{
    if (!GStorage_GetOwner(pStorage))
    {
        BSAssertFail();
        return;
    }
    CGStorageOP* pOP = GStorageOP_GetByType(GStorage_GetType(pStorage));
    if (!pOP)
    {
        GStorage_DumpToFatalLog(pStorage, nFirst, nEnd);
    }
    // BUG(GS-551): after the dump the call goes through the NULL operation object.
    pOP->WriteRangeToStream(pStorage, nFirst, nEnd, &g_PCDataStream, 1);
}

// sub_4B8D90
void GStorage_RefreshEquipParamEntryForPC(CGStorage* pStorage, DWORD dwArg)
{
    GSTORAGE_DISPATCH("CGStorage::RefreshEquipParamEntryForPC", 1675, , );
    pOP->RefreshEquipParamEntryForPC(pStorage, dwArg);
}

// sub_4B8E00
void GStorage_RefreshEngagedCOSItem(CGStorage* pStorage, std::vector<CharData>* pvecData)
{
    GSTORAGE_DISPATCH("CGStorage::RefreshEngagedCOSItem", 1709, , );
    pOP->RefreshEngagedCOSItem(pStorage, pvecData);
}

// sub_4B8E70
BOOL GStorage_CheckEquipsetIntegrity(CGStorage* pStorage)
{
    GSTORAGE_DISPATCH("CGStorage::CheckEquipsetIntegrity", 1743, 0, 0);
    return pOP->CheckEquipsetIntegrity(pStorage);
}

// sub_4B8EE0
BOOL GStorage_CheckAvatarsetIntegrity(CGStorage* pStorage)
{
    GSTORAGE_DISPATCH("CGStorage::CheckAvatarsetIntegrity", 1777, 0, 0);
    return pOP->CheckAvatarsetIntegrity(pStorage);
}

// sub_4B8F50
void GStorage_ProtectItemsFromPenaltyDrop(CGStorage* pStorage, int nProtect)
{
    GSTORAGE_DISPATCH("CGStorage::ProtectItemsFromPenaltyDrop", 1811, , );
    pOP->ProtectItemsFromPenaltyDrop(pStorage, nProtect);
}

// sub_4B8FC0
BOOL GStorage_InsertItemWithCreatedItemInDataBase(CGStorage* pStorage, DWORD dwArg,
                                                  __int64 nID64, __int64 nSerial,
                                                  int nRefItemID, BYTE bySlot, int nData)
{
    GSTORAGE_DISPATCH("CGStorage::InsertItemWithCreatedItemInDataBase", 1847, 0, 0);
    return pOP->InsertItemWithCreatedItemInDataBase(pStorage, dwArg, nID64, nSerial, nRefItemID,
                                                    bySlot, nData, 0, 0, 0, 0, NULL);
}

// sub_4B9060
void GStorage_CheckRentalItemValidity(CGStorage* pStorage)
{
    GSTORAGE_DISPATCH("CGStorage::CheckRentalItemValidity", 1882, , );
    pOP->CheckRentalItemValidity(pStorage);
}

// sub_4B90D0
void GStorage_ApplySetItemOptLevel2ThisGroup(CGStorage* pStorage, DWORD dwArg1, DWORD dwArg2)
{
    GSTORAGE_DISPATCH("CGStorage::ApplySetItemOptLevel2ThisGroup", 1918, , );
    pOP->ApplySetItemOptLevel2ThisGroup(pStorage, dwArg1, dwArg2);
}

// sub_4B9150
BOOL GStorage_PushItem(CGStorage* pStorage, DWORD dwArg1, DWORD dwArg2)
{
    GSTORAGE_DISPATCH("CGStorage::PushItem", 1954, 0, 0);
    return pOP->PushItem(pStorage, dwArg1, dwArg2);
}

// sub_4B91D0
CGItem* GStorage_PopItemByUpdate(CGStorage* pStorage, int nSlot)
{
    GSTORAGE_DISPATCH("CGStorage::PopItem", 1988, NULL, NULL);
    return pOP->PopItemByUpdate(pStorage, nSlot);
}

// sub_4B9240
BOOL GStorage_AttachLinkedStorageToItem(CGStorage* pStorage, DWORD dwArg)
{
    GSTORAGE_DISPATCH("CGStorage::AttachLinkedStorageToItem", 2022, 0, 0);
    return pOP->AttachLinkedStorageToItem(pStorage, dwArg);
}

// sub_4B92B0
BOOL GStorage_CanPushItem(CGStorage* pStorage, DWORD dwArg)
{
    GSTORAGE_DISPATCH("CGStorage::CanPushItem", 2056, 0, 0);
    return pOP->CanPushItem(pStorage, dwArg);
}

// sub_4B9320
BYTE GStorage_GetLatestAvailableSlot(CGStorage* pStorage)
{
    GSTORAGE_DISPATCH("CGStorage::GetLatestAvailableSlot", 2090, 0, 0xFF);
    return pOP->GetLatestAvailableSlot(pStorage);
}

// sub_4B93A0
void GStorage_UpdateRentItemInEquipSlot(CGStorage* pStorage)
{
    GSTORAGE_DISPATCH("CGStorage::UpdateRentItemInEquipSlot", 2121, , );
    pOP->UpdateRentItemInEquipSlot(pStorage);
}
