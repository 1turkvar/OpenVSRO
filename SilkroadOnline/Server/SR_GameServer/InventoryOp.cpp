#include "SR_GameServer/InventoryOp.h"

#include <string>

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefDataShop.h"
#include "SR_GameServer/GStorage.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/LogBuilder.h"
#include "SR_GameServer/StorageUpdate.h"
#include "SR_GameServer/AQStorageUpdater.h"

// sub_485E50 (object in esi; GObj.cpp, declared in OpenMarket.h): CGame::RemoveObject.
void Game_RemoveObject(CGObj* pObj);

// The first inventory slot after the equipment (13 for the type 0 inventory).
static inline int Inventory_GetFirstSlot(CGStorage* pInventory)
{
    return pInventory->m_nType != 0 ? 0 : 13;
}

WORD InventoryOp_MoveItem(STORAGE_UPDATE* pUpdate, CGStorage* pStorage)
{
    if (pUpdate->m_bySrcSlot == pUpdate->m_bySlot)
        return 0x1806;
    int nFrom = pUpdate->m_bySrcSlot;
    if (nFrom < 0 || nFrom >= pStorage->m_nSize)
        return 0x1806;
    int nTo = pUpdate->m_bySlot;
    if (nTo < 0 || nTo >= pStorage->m_nSize)
        return 0x1806;
    if (!pStorage->GetItem(nFrom))
        return 0x1809;
    if ((short)pUpdate->m_wCount <= 0)
        return 0x1829;

    CGItem* pFrom = pStorage->GetItem(pUpdate->m_bySrcSlot);
    if (!pFrom || !GItem_HasID64(pFrom))
        return 3;
    CGItem* pTo = pStorage->GetItem(pUpdate->m_bySlot);
    if (!pTo)
    {
        if (GObj_Cast(pFrom)->IsExpendables() != 1)
        {
            pUpdate->m_byMoveType = 0;
            pStorage->MoveItem(pUpdate->m_bySrcSlot, pUpdate->m_bySlot);
            return 1;
        }
        if ((short)pUpdate->m_wCount == pFrom->GetStockCount())
        {
            pUpdate->m_byMoveType = 0;
            pStorage->MoveItem(pUpdate->m_bySrcSlot, pUpdate->m_bySlot);
            return 1;
        }
        int nCount = (short)pUpdate->m_wCount;
        if (nCount >= pFrom->GetStockCount())
            return 0x1814;
        if (pStorage->m_nType != 0)
            return 5;
        pUpdate->m_byMoveType = 2;
        if (!pStorage->SplitItemTo(pUpdate->m_bySrcSlot, pUpdate->m_bySlot, nCount))
            return 2;
        return 1;
    }

    if (!GItem_HasID64(pTo))
        return 3;
    int nMerge = GStorage_CountCanBeMerged(pStorage, pUpdate->m_bySlot, pFrom);
    if (nMerge <= 0)
    {
        pUpdate->m_byMoveType = 3;
        GStorage_SwapItem(pStorage, pUpdate->m_bySrcSlot, pUpdate->m_bySlot);
        return 1;
    }
    if (!GObj_Cast(pFrom)->IsExpendables() || !GObj_Cast(pTo)->IsExpendables())
    {
        BSAssertFail();
        return 2;
    }
    pUpdate->m_byMoveType = 1;
    pUpdate->m_wCount = (WORD)nMerge;
    pFrom->AddStockCount(-nMerge);
    pTo->AddStockCount(nMerge);
    if (!pFrom->GetStockCount())
    {
        GStorage_RemoveItemByUpdate(pStorage, pUpdate, 0);
        pUpdate->m_adwParam[0] = 0;
        return 1;
    }
    pUpdate->m_adwParam[0] = (GObj_Cast(pFrom)->IsGoldType1() == 0);
    if (GItem_Slot325(pTo))
        GetSingleton_CLogBuilder()->LogStorageUpdate(pUpdate);
    return 1;
}

BYTE GObjPC_FindStackSlotByCodeName(const char* pszCodeName, CGObjPC* pPC, int nCount)
{
    CGStorage* pInventory = GObjPC_GetInventoryStorage(pPC);
    int nLast = pInventory->m_nSize;
    int nFirst = Inventory_GetFirstSlot(pInventory);
    BYTE bySlot = 0xFF;
    std::string strCodeName(pszCodeName, strlen(pszCodeName));
    const BYTE* pRefObj = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                              strCodeName);
    if (!pRefObj)
        return 0xFF;
    WORD wTypeID = ((const RefObjCommon*)pRefObj)->TypeID;
    if ((wTypeID & 2) || (wTypeID & 0x1C) != 0xC)
        return 0xFF;

    for (int n = nFirst; n < nLast; ++n)
    {
        bySlot = 0xFF;
        CGItem* pItem = GStorage_FindItemHasSameRefObj(pInventory, nFirst, nLast,
                                                       (RefObjCommon*)pRefObj, &bySlot);
        if (!pItem)
            continue;
        CInstanceItem* pRecord = GItem_GetRecord(pItem);
        if (!pRecord->m_pRefObj)
            BSAssertFail();
        int nMaxStack = ((const RefObjItem*)pRecord->m_pRefObj)->MaxStack;
        if (pItem->GetStockCount() + nCount <= nMaxStack)
            return bySlot;
        nFirst = bySlot + 1;
    }
    return 0xFF;
}

BYTE GObjPC_FindSlotForItem(CGObjPC* pPC, CGItem* pItem)
{
    CGStorage* pInventory = GObjPC_GetInventoryStorage(pPC);
    if (!GObj_Cast(pItem)->IsExpendables())
        return GStorage_FindFirstEmptySlot(pInventory, Inventory_GetFirstSlot(pInventory));

    int nFirst = Inventory_GetFirstSlot(pInventory);
    int nLast = pInventory->m_nSize;
    int nStart = nFirst;
    BYTE bySlot = 0xFF;
    if (nLast <= 0)
        return 0xFF;
    for (int n = 0; ; )
    {
        CGItem* pSame = GStorage_FindSameItem(pInventory, pItem, nStart, &bySlot);
        if (!pSame)
            return GStorage_FindFirstEmptySlot(pInventory, nFirst);
        if (GItem_GetRecord(pSame)->ID64)
        {
            int nMerge = 0;
            if (GItem_GetMergeCount(pSame, pItem, &nMerge) == 1 &&
                pItem->GetStockCount() <= nMerge)
            {
                return bySlot;
            }
        }
        if (nStart >= nLast)
            return GStorage_FindFirstEmptySlot(pInventory, nFirst);
        nStart = bySlot + 1;
        if (++n >= nLast)
            return 0xFF;
    }
}

WORD InventoryOp_PickItem(CGItem* pItem, CGObjPC* pPC, STORAGE_UPDATE* pUpdate)
{
    BYTE bySlot;
    if (GObj_Cast(pItem)->IsGold() == 1)
    {
        __int64 nGold = (DWORD)GItem_GetRecord(pItem)->Data;
        bySlot = 0xFE;
        if (nGold >= 0x7FFFFFFFFFFFFFFF)
            BSAssertFail();
        if (RefPrice_GetCurrencyTypeTable()[0] == 3 &&
            RefPrice_GetSilkCost(StorageUpdate_GetPrice(*pUpdate)))
        {
            BSAssertFail();
        }
        else
        {
            pUpdate->m_List.nCount |= 1;
            pUpdate->m_List.anValue[0] = nGold;
        }
    }
    else
    {
        bySlot = GObjPC_FindSlotForItem(pPC, pItem);
        if (bySlot == 0xFF)
            return 0x1807;
    }

    pUpdate->m_bySlot = bySlot;
    if (pItem->PickUp(bySlot, (CGObjChar*)pPC) == 1)
    {
        // CGItem +0x14C, the owner (slot 321)
        if (*(DWORD*)((BYTE*)pItem + 0x14C))
            BSAssertFail();
        pUpdate->m_adwParam[0] = 1;
        Game_RemoveObject(GObj_Cast(pItem));
        return 1;
    }
    CGStorage* pInventory = GObjPC_GetInventoryStorage(pPC);
    if (pInventory->GetItem(bySlot))
        BSAssertFail();
    pUpdate->m_adwParam[0] = 0;
    pInventory->SetItem(pUpdate->m_bySlot, pItem);
    return 1;
}

WORD InventoryOp_DropItem(CGObjPC* pPC, STORAGE_UPDATE* pUpdate)
{
    CGStorage* pInventory = GObjPC_GetInventoryStorage(pPC);
    int nSlot = pUpdate->m_bySrcSlot;
    if (nSlot < 0 || nSlot >= pInventory->m_nSize)
        return 0x1806;
    CGItem* pItem = pInventory->GetItem(nSlot);
    if (!pItem)
        return 0x1809;
    if (!GItem_GetRecord(pItem)->ID64)
        return 3;
    CGObj* pObj = GObj_Cast(pItem);
    if (pObj->IsContainerItem())
    {
        WORD wTypeID;
        if (!InstanceItem_IsTypeID(*GObj_GetTID(pObj, &wTypeID), 2, 2))
            return 0x1838;
    }
    if (!pObj->CanDrop())
        return 0x1838;

    pUpdate->m_adwParam[1] = (DWORD)pItem;
    pUpdate->m_adwParam[2] = pObj->m_dwGameID;
    pUpdate->m_adwParam[3] = pObj->GetRefObjID();
    pInventory->PopItem(pUpdate->m_bySrcSlot);
    GItem_SetPickOwner(pItem, (DWORD)-1);
    GOBJ_POSITION pos;
    DWORD dwWorld = *(DWORD*)GObj_Cast(pPC)->GetWorldID(&pos);
    GOBJ_PLACE place = GObj_Place(GObj_Cast(pPC));
    if (pItem->DropToGround(dwWorld, place.dw00, place.dw04, place.wRegionID, place.x, place.y,
                     place.z, 6) != 1)
    {
        Game_RemoveObject(pObj);
        pUpdate->m_adwParam[1] = 0;
    }
    return 1;
}
