#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "GameServer/StorageUpdate.h"
#include "GameServer/GObj.h"
#include "GameServer/GStorage.h"
#include "GameServer/GStorageOP.h"

class CMsg;
class CGObjPC;
class CGItem;
class CByteStream;

// An item a player sold to an NPC (0xE8 bytes): the item record, the price it can be bought
// back for and the value the storage update carries.
struct CBuyBackItem : public CInstanceItem
{
    // sub_42A3F0: InitData of the record, the price 0 (the value stays as it is).
    CBuyBackItem();

    __int64     m_nPrice;       // +D8
    __int64     m_nValue;       // +E0
};

C_ASSERT(FIELD_OFFSET(CBuyBackItem, m_nPrice) == 0xD8);
C_ASSERT(FIELD_OFFSET(CBuyBackItem, m_nValue) == 0xE0);
C_ASSERT(sizeof(CBuyBackItem) == 0xE8);

// The items a player can buy back (a member of CGObjPC, at most 5; the oldest goes first).
class CBuyBackList
{
public:
    typedef std::vector<CBuyBackItem> ItemVector;

    enum { MAX_ITEMS = 5 };

    CBuyBackList();                             // sub_42A900
    ~CBuyBackList();                            // sub_42A960

    // sub_42A9E0 (list in eax; thunk of sub_42B290)
    void Clear()                                { m_vecItems.clear(); }

    // sub_42AF00 (item in ecx): keeps the sold item (count, price, value); the oldest is dropped
    // when the list is full. The new count, 0xFF when the item was refused.
    BYTE Add(CInstanceItem* pItem, __int64 nPrice, short nCount, __int64 nValue);
    // sub_42AAE0 (list in ecx, player in edx): the 0x7034 buy back of the item whose index the
    // packet holds. 1 on success, otherwise the error code.
    WORD BuyBack(CGObjPC* pPC, CMsg* pMsg);

    // sub_42A9F0 (list in esi; CGObjPC slot 292): count and items.
    void Write(CMsg* pMsg);
    // sub_42AA80 (packet in eax, list in ebx; CGObjPC slot 291)
    void Read(CMsg* pMsg);

private:
    // sub_42ADE0 (packet in edi, list in esi)
    void ReadItem(CMsg* pMsg);

public:
    ItemVector  m_vecItems;     // +00
};

C_ASSERT(sizeof(CBuyBackList) == 0x10);

// sub_42A5C0 (count in bx, buy back item in edi, sold item in esi): FALSE (after an assert) for
// a missing item, a stackable item without a count, no reference ID or a negative price.
BOOL BuyBackItem_Init(CBuyBackItem* pBuyBack, CInstanceItem* pItem, short nCount,
                      __int64 nPrice, __int64 nValue);
// sub_42A680 (packet in ecx, item in ebx): price, value, then the item in mode 3.
void BuyBackItem_Write(CMsg* pMsg, CBuyBackItem* pItem);
// sub_42A730: the counterpart, with the binding options of the item (types 1 and 2).
void BuyBackItem_Read(CBuyBackItem* pItem, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by the item part (0x846280 is not in GS7)

// sub_846280 (item in eax; stream, mode): the parts of an item after its columns. Its call in
// CInstanceItem slot 10 (0x42E230) shows it is CInstanceItem::WriteBindingOptions
// (SR_ShardManager 0x637980, private in ServerCommon).
void InstanceItem_WriteExtra(CInstanceItem* pItem, CByteStream* pStream, int nMode);

// ---------------------------------------------------------------------------------------------
// The storage update of an inventory operation (0x22: buy back) goes to an AQ_StorageUpdater
// (AQStorageUpdater.h: sub_459E20 is AQ_StorageUpdater::Alloc, slot 3 ReturnToPool).

// Provided by GS35: sub_4E7350 (job in eax, 1) posts the job (FALSE on failure).
class AQ_Base;
BOOL GameDBJob_Post(AQ_Base* pJob, int nOne);

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS41 (CGObjPC), GS20 (CGObjFactory) and the inventory part

// The inventory of a player (+0x1C10).
class CPCInventory;
inline CPCInventory* GObjPC_GetInventory(CGObjPC* pPC)
{
    return (CPCInventory*)((BYTE*)pPC + 0x1C10);
}
// sub_4B8260 (inventory in esi, 13; GStorageOP.cpp): the first free slot, 0xFF when there is
// none.
inline BYTE Inventory_FindFreeSlot(CPCInventory* pInventory, int nKind)
{
    return GStorage_FindFirstEmptySlot((CGStorage*)pInventory, nKind);
}
// sub_4B7E90 (CGStorage::SetItem): Inventory_PutItem, GStorage.h.

// sub_4B81E0 (inventory in esi; updater, 1; GStorageOP.cpp CGStorage::RemoveItem): the slot of
// the update (+04 for 1) is removed, logged first.
inline void Inventory_UndoUpdate(CPCInventory* pInventory, STORAGE_UPDATE* pUpdate, int nOne)
{
    GStorage_RemoveItemByUpdate((CGStorage*)pInventory, pUpdate, nOne);
}
// The character record of a player (+0x34).
inline CInstancePC* GObjPC_GetRecord(CGObjPC* pPC)
{
    return *(CInstancePC**)((BYTE*)pPC + 0x34);
}
// slot 91 (+0x16C): the gold of the player changes (amount, reason 0x23, 1, 1).
inline void GObjPC_ChangeGold(CGObjPC* pPC, __int64 nAmount, int nReason, int n1, int n2)
{
    GObj_Cast(pPC)->OffsetGold(nAmount, nReason, n1, n2);
}
// sub_489730 (source in ecx; factory, the first DWORD of the position, 0, 0, 1): a new item
// object, NULL on failure.
class CGObjFactory;
CGItem* GObjFactory_CreateItem(void* pSource, CGObjFactory* pFactory, DWORD dwPosition,
                               int nZero, int nZero2, int nOne);
// Item slots 19 (+0x4C), 314 (+0x4E8, the count when 19 is set) and 319 (+0x4FC).
inline BOOL GItem_Slot19(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsExpendables();
}
WORD GItem_Slot314(CGItem* pItem);
__int64 GItem_Slot319(CGItem* pItem);
