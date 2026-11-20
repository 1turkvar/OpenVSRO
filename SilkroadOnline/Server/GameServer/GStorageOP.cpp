#include "GameServer/GStorageOP.h"

#include <string.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"
#include "ServerFramework/LogQueue.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"
#include "GameServer/CharData.h"
#include "GameServer/BuyBackList.h"
#include "GameServer/ClientConfig.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameItem.h"
#include "GameServer/LogBuilder.h"
#include "GameServer/StorageUpdate.h"

// Provided by GS19 (GObj.cpp sub_485E50, object in esi): CGame::RemoveObject.
void Game_RemoveObject(CGObj* pObj);

static const char* const GSTORAGE_FILE =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GStorage.cpp";
static const char* const GSTORAGEOP_FILE =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\GStorageOP.cpp";

// The record of an item.
static inline CInstanceItem* GStorageOP_GetRecord(CGItem* pItem)
{
    return (CInstanceItem*)GObj_Cast(pItem)->m_pRecord;
}

// The slots that only a derived operation supports.
static void GStorageOP_LogIllegal(const char* pszFunc, int nLine)
{
    LogPrintf(0x2000001, "## Illegal Function Entered!## %s, %s, %d ", GSTORAGEOP_FILE, pszFunc,
              nLine);
    BSAssertFail();
}

CChunkAllocatorST<CGStorageOP> CGStorageOP::s_Pool(NULL, 0, 500, "CGStorageOP");

// CGStorageOP::vf01 (0x4B9BE0)
BOOL CGStorageOP::SetItem(CGStorage* pStorage, int nSlot, CGItem* pItem)
{
    if (!pItem || nSlot < 0 || nSlot >= GStorage_GetSlotCount(pStorage) ||
        GetItem(pStorage, nSlot))
        return 0;
    CGObj* pOwner = GStorage_GetOwner(pStorage);
    if (!pOwner)
        BSAssertFail();
    GItem_Slot321(pItem, pOwner);
    GStorage_GetSlots(pStorage).at(nSlot) = pItem;
    return 1;
}

// CGStorageOP::vf03 (0x4B9B50)
CGItem* CGStorageOP::PopItem(CGStorage* pStorage, int nSlot)
{
    if (nSlot < 0 || nSlot >= GStorage_GetSlotCount(pStorage))
        return NULL;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    CGItem* pItem = vecSlots.at(nSlot);
    vecSlots.at(nSlot) = NULL;
    return pItem;
}

// CGStorageOP::vf04 (0x4B9AC0)
BOOL CGStorageOP::MoveItem(CGStorage* pStorage, int nFrom, int nTo)
{
    int nCount = GStorage_GetSlotCount(pStorage);
    if (nFrom < 0 || nFrom >= nCount || nTo < 0 || nTo >= nCount)
        return 0;
    CGItem* pFrom = GetItem(pStorage, nFrom);
    CGItem* pTo = GetItem(pStorage, nTo);
    if (!pFrom || pTo)
        return 0;
    CGItem* pItem = PopItem(pStorage, nFrom);
    GStorage_GetSlots(pStorage).at(nTo) = pItem;
    return 1;
}

// CGStorageOP::vf05 (0x4B9BA0)
CGItem* CGStorageOP::GetItem(CGStorage* pStorage, int nSlot)
{
    if (nSlot < 0 || nSlot >= GStorage_GetSlotCount(pStorage))
        return NULL;
    return GStorage_GetSlots(pStorage).at(nSlot);
}

// CGStorageOP::vf06 (0x4B9C60)
CGItem* CGStorageOP::SplitItemTo(CGStorage* pStorage, int nFrom, int nTo, int nCount)
{
    int nSlots = GStorage_GetSlotCount(pStorage);
    if (nFrom < 0 || nFrom >= nSlots || nTo < 0 || nTo >= nSlots)
        return NULL;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    CGItem* pItem = vecSlots.at(nFrom);
    if (!pItem)
        return NULL;
    if (vecSlots.at(nTo) || !GObj_Cast(pItem)->IsExpendables())
        return NULL;
    if (nCount >= GItem_GetStackCount(pItem))
    {
        BSAssertFail();
        return NULL;
    }
    CGItem* pNew = GItem_Slot312(pItem, nCount);
    if (!pNew)
        return NULL;
    GObj_Cast(pNew)->SetID64(0);
    GItem_Slot321(pNew, GStorage_GetOwner(pStorage));
    vecSlots.at(nTo) = pNew;
    return pNew;
}

// CGStorageOP::vf07 (0x4B9DB0)
BOOL CGStorageOP::SwapItem(CGStorage* pStorage, int nSlot1, int nSlot2)
{
    int nCount = GStorage_GetSlotCount(pStorage);
    if (nSlot1 < 0 || nSlot1 >= nCount || nSlot2 < 0 || nSlot2 >= nCount)
        return 0;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    CGItem* pItem1 = vecSlots.at(nSlot1);
    CGItem* pItem2 = vecSlots.at(nSlot2);
    if (!pItem1 || !pItem2)
        return 0;
    vecSlots.at(nSlot1) = pItem2;
    vecSlots.at(nSlot2) = pItem1;
    return 1;
}

// CGStorageOP::vf08 (0x4B9E40)
void CGStorageOP::RemoveItemByUpdate(CGStorage* pStorage, STORAGE_UPDATE* pUpdate, int nIndex)
{
    BYTE* pbyUpdate = (BYTE*)pUpdate;
    CGObj* pOwner = GStorage_GetOwner(pStorage);
    if ((pOwner->IsPC() || pOwner->IsCOS()) &&
        StorageUpdate_IsLogged(pUpdate->m_byOperation, pUpdate->m_by01))
    {
        pUpdate->m_nItemSerial = 0;
        int nSlot = pbyUpdate[3 + nIndex];
        if (nSlot >= 0 && nSlot < GStorage_GetSlotCount(pStorage))
        {
            CGItem* pItem = GetItem(pStorage, nSlot);
            if (pItem)
                pUpdate->m_nItemSerial = GItem_Slot319(pItem);
        }
        GetSingleton_CLogBuilder()->LogStorageUpdate(pUpdate);
    }
    RemoveItem(pStorage, pbyUpdate[3 + nIndex]);
}

// CGStorageOP::vf09 (0x4B9EF0)
void CGStorageOP::RemoveItem(CGStorage* pStorage, int nSlot)
{
    if (nSlot >= 0 && nSlot < GStorage_GetSlotCount(pStorage))
    {
        CGItem* pItem = PopItem(pStorage, nSlot);
        if (pItem)
            Game_RemoveObject(GObj_Cast(pItem));
    }
}

// CGStorageOP::vf10 (0x4B9F20)
BYTE CGStorageOP::FindFirstEmptySlot(CGStorage* pStorage, int nFirst)
{
    int nType = GStorage_GetType(pStorage);
    if (nType == 0)
    {
        if (nFirst < 13)
            BSAssertFail();
    }
    else if (nType == 5)
    {
        if (nFirst < 0)
            BSAssertFail();
    }
    int nCount = GStorage_GetSlotCount(pStorage);
    if (nFirst > nCount)
        return 0xFF;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nCount; ++i)
    {
        if (!vecSlots.at(i))
            return (BYTE)i;
    }
    return 0xFF;
}

// CGStorageOP::vf11 (0x4B9F80)
BYTE CGStorageOP::FindTotalEmptySlot(CGStorage* pStorage, int nFirst)
{
    BYTE byEmpty = 0;
    if (GStorage_GetType(pStorage) == 0 && nFirst < 13)
        BSAssertFail();
    int nCount = GStorage_GetSlotCount(pStorage);
    if (nFirst > nCount)
        return 0xFF;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nCount; ++i)
    {
        if (!vecSlots.at(i))
            ++byEmpty;
    }
    return byEmpty;
}

// CGStorageOP::vf12 (0x4BA5F0)
CGItem* CGStorageOP::FindSameItem(CGStorage* pStorage, BOOL bInDB, CGItem* pItem, int nFirst,
                                  BYTE* pbySlot)
{
    *pbySlot = 0xFF;
    int nCount = GStorage_GetSlotCount(pStorage);
    if (nFirst < 0 || nFirst >= nCount)
        return NULL;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nCount; ++i)
    {
        CGItem* pSlotItem = vecSlots.at(i);
        if (!pSlotItem)
            continue;
        if (bInDB && GStorageOP_GetRecord(pSlotItem)->ID64 == 0)
            continue;
        if (!pItem)
            continue;
        if (GObj_Cast(pItem)->GetRefObjID() == GObj_Cast(pSlotItem)->GetRefObjID())
        {
            *pbySlot = (BYTE)i;
            return pSlotItem;
        }
    }
    return NULL;
}

// CGStorageOP::vf13 (0x4BA130)
CGItem* CGStorageOP::FindItemHasSameTID(CGStorage* pStorage, BOOL bInDB, int nFirst, int nEnd,
                                        WORD wTypeID, BYTE* pbySlot)
{
    if ((wTypeID & 2) || (wTypeID & 0x1C) != 0x0C)
        BSAssertFail();
    *pbySlot = 0xFF;
    if (nFirst < 0 || nEnd > GStorage_GetSlotCount(pStorage) || nFirst > nEnd)
        return NULL;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nEnd; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (!pItem)
            continue;
        if (bInDB && GStorageOP_GetRecord(pItem)->ID64 == 0)
            continue;
        WORD wTID;
        WORD wItemTID = *GObj_Cast(pItem)->GetTID(&wTID);
        // Only the non-zero fields of wTypeID are compared.
        WORD wField = (wTypeID >> 2) & 7;
        if (wField && ((wItemTID >> 2) & 7) != wField)
            continue;
        wField = (wTypeID >> 5) & 3;
        if (wField && ((wItemTID >> 5) & 3) != wField)
            continue;
        wField = (wTypeID >> 7) & 0xF;
        if (wField && ((wItemTID >> 7) & 0xF) != wField)
            continue;
        wField = wTypeID >> 11;
        if (wField && (wItemTID >> 11) != wField)
            continue;
        *pbySlot = (BYTE)i;
        return pItem;
    }
    *pbySlot = 0xFF;
    return NULL;
}

// CGStorageOP::vf14 (0x4BA380)
CGItem* CGStorageOP::FindItemHasSameRefObj(CGStorage* pStorage, BOOL bInDB, int nFirst,
                                           int nEnd, RefObjCommon* pRefObj, BYTE* pbySlot)
{
    *pbySlot = 0xFF;
    if (!pRefObj)
        return NULL;
    if (nFirst < 0 || nEnd > GStorage_GetSlotCount(pStorage) || nFirst > nEnd)
        return NULL;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nEnd; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (!pItem)
            continue;
        if (bInDB && GStorageOP_GetRecord(pItem)->ID64 == 0)
            continue;
        if (GStorageOP_GetRecord(pItem)->m_pRefObj == pRefObj)
        {
            *pbySlot = (BYTE)i;
            return pItem;
        }
    }
    return NULL;
}

// CGStorageOP::vf15 (0x4B9FF0)
BYTE CGStorageOP::FindItemSlot(CGStorage* pStorage, CGItem* pItem)
{
    int nType = GStorage_GetType(pStorage);
    if (nType == 0)
        return FindItemSlotFrom(pStorage, pItem, 13);
    if ((unsigned int)(nType - 2) <= 2)
        return FindItemSlotFrom(pStorage, pItem, 0);
    return 0;
}

// CGStorageOP::vf16 (0x4BA040)
BYTE CGStorageOP::FindItemSlotFrom(CGStorage* pStorage, CGItem* pItem, int nFirst)
{
    int nCount = GStorage_GetSlotCount(pStorage);
    if (nFirst < 0 || nFirst > nCount)
        return 0xFF;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nCount; ++i)
    {
        if (vecSlots.at(i) == pItem)
            return (BYTE)i;
    }
    return 0xFF;
}

// CGStorageOP::vf17 (0x4BA460)
CGItem* CGStorageOP::FindItemByDBIDInRange(CGStorage* pStorage, __int64 nID64, int nFirst,
                                           int nEnd)
{
    int nCount = GStorage_GetSlotCount(pStorage);
    if (nFirst < 0 || nFirst > nCount)
        return NULL;
    // The end is clamped twice (the original repeats the clamp).
    int nLast = nEnd;
    if (nLast < nFirst)
        nLast = nFirst;
    else if (nLast >= nCount)
        nLast = nCount;
    if (nLast < nFirst)
        nLast = nFirst;
    else if (nLast >= nCount)
        nLast = nCount;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    CGItem* pItem = NULL;
    for (int i = nFirst; i < nLast; ++i)
    {
        pItem = vecSlots.at(i);
        if (pItem && GObj_Cast(pItem)->GetID64() == nID64)
            break;
    }
    // BUG(GS-550): without a match the item of the last slot of the range is returned.
    return pItem;
}

// CGStorageOP::vf18 (0x4BA420)
CGItem* CGStorageOP::FindItemByDBID(CGStorage* pStorage, __int64 nID64)
{
    int nType = GStorage_GetType(pStorage);
    int nFirst;
    if (nType == 0)
        nFirst = 13;
    else if ((unsigned int)(nType - 2) <= 2)
        nFirst = 0;
    else
        return NULL;
    return FindItemByDBIDInRange(pStorage, nID64, nFirst, GStorage_GetSlotCount(pStorage));
}

// CGStorageOP::vf19 (0x4B9D40)
int CGStorageOP::CountCanBeMerged(CGStorage* pStorage, int nSlot, CGItem* pItem)
{
    if (nSlot < 0 || nSlot >= GStorage_GetSlotCount(pStorage))
        return 0;
    CGItem* pDest = GStorage_GetSlots(pStorage).at(nSlot);
    if (!pDest || GStorageOP_GetRecord(pDest)->ID64 == 0)
        return 0;
    int nMerge = 0;
    return GItem_GetMergeCount(pDest, pItem, &nMerge) ? nMerge : 0;
}

// CGStorageOP::vf20 (0x4BA270)
int CGStorageOP::CountItemsHasSameRefObj(CGStorage* pStorage, BOOL bInDB, int nFirst, int nEnd,
                                         RefObjCommon* pRefObj)
{
    if (!pRefObj)
        return 0;
    if (nFirst < 0 || nEnd > GStorage_GetSlotCount(pStorage) || nFirst > nEnd)
        return 0;
    int nTotal = 0;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nEnd; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (!pItem)
            continue;
        if (bInDB && GStorageOP_GetRecord(pItem)->ID64 == 0)
            continue;
        if (GStorageOP_GetRecord(pItem)->m_pRefObj == pRefObj)
            nTotal += GItem_GetStackCount(pItem);
    }
    return nTotal;
}

// CGStorageOP::vf21 (0x4BA310)
void CGStorageOP::CountItemsOfSet(CGStorage* pStorage, int nSetID, BYTE* pbyCount)
{
    if (!nSetID)
    {
        BSAssertFail();
        *pbyCount = 0;
        return;
    }
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = 0; i < 13; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (pItem && nSetID == ((RefObjItem*)GStorageOP_GetRecord(pItem)->m_pRefObj)->SetID)
            ++*pbyCount;
    }
}

// CGStorageOP::vf22 (0x4BA500)
int CGStorageOP::CountItem(CGStorage* pStorage, int nFirst, int nEnd, int nOccupied)
{
    if (nEnd == -1)
        nEnd = GStorage_GetSlotCount(pStorage);
    if (nFirst < 0 || nEnd > GStorage_GetSlotCount(pStorage))
        return 0;
    int nTotal = 0;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nEnd; ++i)
    {
        if (vecSlots.at(i) ? nOccupied == 1 : nOccupied == 0)
            ++nTotal;
    }
    return nTotal;
}

// CGStorageOP::vf23 (0x4BA570)
int CGStorageOP::CountEmptySlot(CGStorage* pStorage, int nFirst, int nEnd)
{
    return CountItem(pStorage, nFirst, nEnd, 0);
}

// CGStorageOP::vf24 (0x4BA090)
CGItem* CGStorageOP::GetFirstItem(CGStorage* pStorage, int nFirst, int nEnd, BYTE* pbySlot)
{
    *pbySlot = 0xFF;
    if (nFirst < 0 || nEnd > GStorage_GetSlotCount(pStorage) || nFirst >= nEnd)
        return NULL;
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nEnd; ++i)
    {
        if (vecSlots.at(i))
        {
            *pbySlot = (BYTE)i;
            return vecSlots.at(i);
        }
    }
    return NULL;
}

// CGStorageOP::vf25 (0x4BA100)
BYTE CGStorageOP::RandomSelectNonEmptySlotForDeathPenalty(CGStorage* pStorage, DWORD dwArg)
{
    GStorageOP_LogIllegal("CGStorageOP::RandomSelectNonEmptySlotForDeathPenalty", 330);
    return 0xFF;
}

// CGStorageOP::vf26 (0x4BA590)
BOOL CGStorageOP::ItemExists(CGStorage* pStorage, int nFirst)
{
    if (nFirst < 0)
        nFirst = 0;
    int nCount = GStorage_GetSlotCount(pStorage);
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = nFirst; i < nCount; ++i)
    {
        if (vecSlots.at(i))
            return 1;
    }
    return 0;
}

// CGStorageOP::vf28 (0x4BA6A0)
void CGStorageOP::MakeAllItemOfflined(CGStorage* pStorage)
{
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (std::vector<CGItem*>::iterator it = vecSlots.begin(); it != vecSlots.end(); ++it)
    {
        if (!*it)
            continue;
        CInstanceItem* pRecord = GStorageOP_GetRecord(*it);
        // The ID64 setter (update group below 2: no dirty bit).
        DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->ID64, (__int64)0, 0);
    }
}

// CGStorageOP::vf29 (0x4BA720)
void CGStorageOP::WriteToStream(CGStorage* pStorage, CByteStream* pStream, int nMode)
{
    int nSlots = GStorage_GetSlotCount(pStorage);
    BYTE byItems = 0;
    int nWritten = 0;
    if (nMode == 1)
    {
        nWritten = nSlots;
        byItems = (BYTE)CountItem(pStorage, 0, -1, 1);
    }
    else
    {
        int nType = GStorage_GetType(pStorage);
        if (nType == 0)
        {
            nWritten = 9;
            byItems = (BYTE)CountItem(pStorage, 0, 9, 1);
        }
        else if (nType == 5)
        {
            nWritten = 5;
            byItems = (BYTE)CountItem(pStorage, 0, 5, 1);
        }
        else
        {
            BSAssertFail();
            BSAssertFail();
            WORD wTID;
            WORD wOwnerTID = *GStorage_GetOwner(pStorage)->GetTID(&wTID);
            LogPrintf(0x2000001,
                      "Invalid Storage Type Operation!!! StorageType[%d] OwnerType[%d/%d/%d/%d]",
                      nType, (wOwnerTID >> 2) & 7, (wOwnerTID >> 5) & 3, (wOwnerTID >> 7) & 0xF,
                      wOwnerTID >> 11);
        }
    }
    if (nSlots < byItems)
        BSAssertFail();
    pStream->Write<BYTE>((BYTE)nSlots);
    if (!nSlots)
        return;
    pStream->Write<BYTE>(byItems);
    if (!byItems)
        return;
    for (int i = 0; i < nWritten; ++i)
    {
        CGItem* pItem = GetItem(pStorage, i);
        if (!pItem)
            continue;
        if (nMode == 1)
            pStream->Write<BYTE>((BYTE)i);
        GObj_Cast(pItem)->WriteToStream(pStream, nMode);
    }
}

// CGStorageOP::vf30 (0x4BA880)
void CGStorageOP::WriteRangeToStream(CGStorage* pStorage, int nFirst, int nEnd,
                                     CByteStream* pStream, int nMode)
{
    BYTE byItems = (BYTE)CountItem(pStorage, nFirst, nEnd, 1);
    pStream->Write<BYTE>(byItems);
    if (!byItems)
        return;
    for (int i = nFirst; i < nEnd; ++i)
    {
        CGItem* pItem = GetItem(pStorage, i);
        if (!pItem)
            continue;
        if (nMode == 1)
            pStream->Write<BYTE>((BYTE)i);
        GObj_Cast(pItem)->WriteToStream(pStream, nMode);
    }
}

// CGStorageOP::vf31 (0x4BA910)
void CGStorageOP::RefreshEquipParamEntryForPC(CGStorage* pStorage, DWORD dwArg)
{
    GStorageOP_LogIllegal("CGStorageOP::RefreshEquipParamEntryForPC", 781);
}

// CGStorageOP::vf32 (0x4BA940)
void CGStorageOP::RefreshEngagedCOSItem(CGStorage* pStorage, std::vector<CharData>* pvecData)
{
    int nType = GStorage_GetType(pStorage);
    if ((nType != 0 && nType != 3 && nType != 4) || !GStorage_GetOwner(pStorage))
    {
        BSAssertFail();
        return;
    }
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    unsigned int nSize = vecSlots.size();
    for (unsigned int i = (nType != 0) ? 0 : 13; i < nSize; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (pItem && GObj_Cast(pItem)->IsContainerItem() == 1)
            GItem_Slot304(pItem, pvecData);
    }
    unsigned int nData = pvecData->size();
    for (unsigned int i = 0; i < nData; ++i)
    {
        CharData& data = pvecData->at(i);
        if (data.IsEmpty())
            continue;
        BSAssertFail();
        if (data.m_pRecord)
            LogPrintf(0x2000000, "Not Engaged COS Data is exists!! ID[%d]",
                      *(DWORD*)((BYTE*)data.m_pRecord + 0x20));
        else
            LogPrintf(0x2000000, "Not Engaged COS Data is exists!! ID[Unknown]");
        data.Release();
    }
    pvecData->clear();
}

// CGStorageOP::vf33 (0x4BAAB0)
BOOL CGStorageOP::CheckEquipsetIntegrity(CGStorage* pStorage)
{
    GStorageOP_LogIllegal("CGStorageOP::CheckEquipsetIntegrity", 839);
    return 0;
}

// CGStorageOP::vf34 (0x4BAAE0)
BOOL CGStorageOP::CheckAvatarsetIntegrity(CGStorage* pStorage)
{
    GStorageOP_LogIllegal("CGStorageOP::CheckAvatarsetIntegrity", 847);
    return 0;
}

// CGStorageOP::vf35 (0x4BAB10)
void CGStorageOP::ProtectItemsFromPenaltyDrop(CGStorage* pStorage, int nProtect)
{
    if (!GStorage_GetOwner(pStorage) || GStorage_GetType(pStorage) == -1)
        return;
    int nCount = GStorage_GetSlotCount(pStorage);
    std::vector<CGItem*>& vecSlots = GStorage_GetSlots(pStorage);
    for (int i = 0; i < nCount; ++i)
    {
        CGItem* pItem = vecSlots.at(i);
        if (pItem)
            GItem_Slot322(pItem, nProtect);
    }
}

// CGStorageOP::vf36 (0x4BAB70): the record comes from the _Items table (shard table 4). The
// stack count of an expendable, else the OptLevel, the durability and the magic parameters are
// checked against the reference object; the dirty bits of the setters are cleared before the
// item object is made from the record (which keeps it). dw28 / dw2C are not read.
BOOL CGStorageOP::InsertItemWithCreatedItemInDataBase(CGStorage* pStorage, DWORD dwArg,
                                                      __int64 nID64, __int64 nSerial,
                                                      int nRefItemID, BYTE bySlot, int nData,
                                                      BYTE byOptLevel, DWORD dw28, DWORD dw2C,
                                                      BYTE byMagParamNum,
                                                      const __int64* pMagParams)
{
    if (GetItem(pStorage, bySlot))
        return 0;
    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(4);
    CInstanceItem* pRecord = static_cast<CInstanceItem*>(pTable->CreateRecord());
    if (!pRecord)
    {
        BSAssertFail();
        return 0;
    }
    pRecord->InitData();
    // The RefItemID setter (update group below 2: no dirty bit).
    DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->RefItemID, nRefItemID, 0);
    pRecord->ResolveRefObj();
    const RefObjItem* pRefObj = static_cast<const RefObjItem*>(pRecord->m_pRefObj);
    if (!pRefObj)
        BSAssertFail();
    if (RefTypeID_Is(pRefObj->TypeID, 0, 3, 3))
    {
        if (!RefObjItem_IsWithinMaxStack(pRefObj, (WORD)nData))
        {
            if (pTable)
                pTable->FreeRecord(pRecord);
            return 0;
        }
        // sub_42FC10
        DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->Data, nData, 2);
    }
    else
    {
        // sub_7283A0 is RefObjItem_IsValidDurability.
        if (!RefObj_IsValidSlotForItem(pRefObj, byOptLevel) ||
            !RefObjItem_IsValidDurability(pRefObj, (DWORD)nData))
        {
            if (pTable)
                pTable->FreeRecord(pRecord);
            return 0;
        }
        if (byMagParamNum > pRefObj->MaxMagicOptCount)
            BSAssertFail();
        if (byMagParamNum >= pRefObj->MaxMagicOptCount)
            byMagParamNum = pRefObj->MaxMagicOptCount;
        for (int i = 0; i < (int)byMagParamNum; ++i)
        {
            if (!pMagParams)
                BSAssertFail();
            DWORD dwValue = (DWORD)(pMagParams[i] >> 32);
            WORD wMagicOptID = (WORD)pMagParams[i];
            // sub_7281F0 is RefData_IsMagicOptEntryAllowed.
            if (!RefData_IsMagicOptEntryAllowed(pRefObj, wMagicOptID))
            {
                if (pTable)
                    pTable->FreeRecord(pRecord);
                return 0;
            }
            // The magic option tables of the reference data (+0x268).
            RefMagicOptTables* pMagicOpt =
                (RefMagicOptTables*)((BYTE*)GetSingleton_CGameReferenceData() + 0x268);
            RefMagicOptLevel* pLevel = pMagicOpt->FindMagicOptLevelEntry(wMagicOptID);
            if (!pLevel)
                BSAssertFail();
            if (!MagOptEachLevel_IsValueInRange(pLevel->pGroup, dwValue, pLevel->MLevel))
            {
                if (pTable)
                    pTable->FreeRecord(pRecord);
                return 0;
            }
            InstanceItem_SetMagParam(pRecord, i, pMagParams[i]);
        }
        DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->OptLevel, byOptLevel, 3);
        DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->Data, nData, 2);
        DBRecord_SetColumn(pRecord, CInstanceItem::s_TableInfo, pRecord->MagParamNum,
                           byMagParamNum, 5);
    }
    pRecord->m_qwDirty = 0;
    CGItem* pItem = GObjFactory_CreateItem(pRecord, GetSingleton_CGObjFactory(), dwArg, 0, 0, 1);
    if (!pItem)
    {
        if (pTable)
            pTable->FreeRecord(pRecord);
        return 0;
    }
    SetItem(pStorage, bySlot, pItem);
    GObj_Cast(pItem)->SetID64(nID64);
    GItem_SetSerial(pItem, nSerial);
    return 1;
}

// CGStorageOP::vf37 (0x4BAEA0)
void CGStorageOP::CheckRentalItemValidity(CGStorage* pStorage)
{
    GStorageOP_LogIllegal("CGStorageOP::CheckRentalItemValidity", 980);
}

// CGStorageOP::vf38 (0x4BAED0)
BOOL CGStorageOP::PushItem(CGStorage* pStorage, DWORD dwArg1, DWORD dwArg2)
{
    GStorageOP_LogIllegal("CGStorageOP::PushItem", 988);
    return 0;
}

// CGStorageOP::vf39 (0x4BAF00)
BOOL CGStorageOP::AttachLinkedStorageToItem(CGStorage* pStorage, DWORD dwArg)
{
    GStorageOP_LogIllegal("CGStorageOP::AttachLinkedStorageToItem", 1006);
    return 0;
}

// CGStorageOP::vf40 (0x4BAF30)
BOOL CGStorageOP::CanPushItem(CGStorage* pStorage, DWORD dwArg)
{
    GStorageOP_LogIllegal("CGStorageOP::CanPushItem", 1014);
    return 0;
}

// CGStorageOP::vf41 (0x4BAF60)
BYTE CGStorageOP::GetLatestAvailableSlot(CGStorage* pStorage)
{
    GStorageOP_LogIllegal("CGStorageOP::GetLatestAvailableSlot", 1022);
    return 0;
}

// CGStorageOP::vf42 (0x4BAF90)
void CGStorageOP::ApplySetItemOptLevel2ThisGroup(CGStorage* pStorage, DWORD dwArg1,
                                                 DWORD dwArg2)
{
    GStorageOP_LogIllegal("CGStorageOP::ApplySetItemOptLevel2ThisGroup", 1030);
}

// CGStorageOP::vf43 (0x4BAFC0)
void CGStorageOP::UpdateRentItemInEquipSlot(CGStorage* pStorage)
{
    GStorageOP_LogIllegal("CGStorageOP::UpdateRentItemInEquipSlot", 1039);
}

// CGStorageOP::vf44 (0x4B9A80)
void CGStorageOP::Release()
{
    if (m_bInUse)
    {
        m_bInUse = false;
        s_Pool.Free(this);
    }
    else
    {
        LogPrintf(0x2000000, "why do you about to delete already deleted !!! [%s]",
                  "CGStorageOP");
        BSAssertFail();
    }
}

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
                         GObj_Cast(pItem)->GetCodeName(), GStorageOP_GetRecord(pItem)->Data);
        FatalLog_AppendLine(szItem);
    }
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
CGItem* GStorage_PopItem2(CGStorage* pStorage, int nSlot)
{
    GSTORAGE_DISPATCH("CGStorage::PopItem", 1988, NULL, NULL);
    return pOP->PopItem2(pStorage, nSlot);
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
