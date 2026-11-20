#pragma once

#include <vector>

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "GameServer/GObj.h"

class CGStorage;
class CGItem;
class CByteStream;
class CharData;
class RefObjCommon;
struct STORAGE_UPDATE;

// The operations of one storage type (GStorageOP.cpp). CGStorage (+0x18 the storage type) hands
// every call to the operation object of its type (sub_4A6A50: -1 CGStorageOP, 0
// CGPCInventoryOP, 1 CGNPCInventoryOP, 2 CGCOSInventoryOP, 3 CGChestOP, 4 CGGuildChestOP,
// 5 CGAvatarInventoryOP, 6 CGMagicCubeStorageOP); the storage is the first argument of each
// slot. Slots that only a derived operation supports log "## Illegal Function Entered!##".
// vftable 0xAEC6EC (45 slots), 8 bytes; pooled (s_Pool 0xCD31E0, 500, "CGStorageOP").
class CGStorageOP
{
public:
    // Slot 0 (0x4B9AB0, not in the dump of this part).
    virtual ~CGStorageOP() {}                                                   // 0

    // CGStorageOP::vf01 (0x4B9BE0): the item goes into the empty slot and gets the owner.
    virtual BOOL SetItem(CGStorage* pStorage, int nSlot, CGItem* pItem);          // 1
    // 0x559000 (ReturnConst_0): CGMagicCubeStorageOP pops its items through this slot.
    virtual CGItem* PopItem2(CGStorage* pStorage, int nSlot) { return NULL; }     // 2
    // CGStorageOP::vf03 (0x4B9B50): the item leaves the slot.
    virtual CGItem* PopItem(CGStorage* pStorage, int nSlot);                      // 3
    // CGStorageOP::vf04 (0x4B9AC0): the item moves into an empty slot.
    virtual BOOL MoveItem(CGStorage* pStorage, int nFrom, int nTo);               // 4
    // CGStorageOP::vf05 (0x4B9BA0)
    virtual CGItem* GetItem(CGStorage* pStorage, int nSlot);                      // 5
    // CGStorageOP::vf06 (0x4B9C60): nCount of the stack go into a new item in the empty slot.
    virtual CGItem* SplitItemTo(CGStorage* pStorage, int nFrom, int nTo, int nCount); // 6
    // CGStorageOP::vf07 (0x4B9DB0): both slots must hold an item.
    virtual BOOL SwapItem(CGStorage* pStorage, int nSlot1, int nSlot2);           // 7
    // CGStorageOP::vf08 (0x4B9E40): the slot of the update (+03 / +04 by nIndex) is removed;
    // a player's or a pet's update is logged first.
    virtual void RemoveItemByUpdate(CGStorage* pStorage, STORAGE_UPDATE* pUpdate,
                                    int nIndex);                                // 8
    // CGStorageOP::vf09 (0x4B9EF0): the item leaves the slot and the game.
    virtual void RemoveItem(CGStorage* pStorage, int nSlot);                      // 9
    // CGStorageOP::vf10 (0x4B9F20): 0xFF when there is none.
    virtual BYTE FindFirstEmptySlot(CGStorage* pStorage, int nFirst);             // 10
    // CGStorageOP::vf11 (0x4B9F80): the empty slots from nFirst on (0xFF past the end).
    virtual BYTE FindTotalEmptySlot(CGStorage* pStorage, int nFirst);             // 11
    // CGStorageOP::vf12 (0x4BA5F0): an item with the reference object of pItem.
    virtual CGItem* FindSameItem(CGStorage* pStorage, BOOL bInDB, CGItem* pItem, int nFirst,
                                 BYTE* pbySlot);                                // 12
    // CGStorageOP::vf13 (0x4BA130): an item that matches the non-zero TypeID fields.
    virtual CGItem* FindItemHasSameTID(CGStorage* pStorage, BOOL bInDB, int nFirst, int nEnd,
                                       WORD wTypeID, BYTE* pbySlot);            // 13
    // CGStorageOP::vf14 (0x4BA380)
    virtual CGItem* FindItemHasSameRefObj(CGStorage* pStorage, BOOL bInDB, int nFirst,
                                          int nEnd, RefObjCommon* pRefObj,
                                          BYTE* pbySlot);                       // 14
    // CGStorageOP::vf15 (0x4B9FF0): from slot 13 in the inventory, 0 in a pet, a chest or a
    // guild chest; 0 for the other types.
    virtual BYTE FindItemSlot(CGStorage* pStorage, CGItem* pItem);                // 15
    // CGStorageOP::vf16 (0x4BA040): 0xFF when the item is not there.
    virtual BYTE FindItemSlotFrom(CGStorage* pStorage, CGItem* pItem, int nFirst);  // 16
    // CGStorageOP::vf17 (0x4BA460)
    virtual CGItem* FindItemByDBIDInRange(CGStorage* pStorage, __int64 nID64, int nFirst,
                                          int nEnd);                            // 17
    // CGStorageOP::vf18 (0x4BA420): the range of FindItemSlot.
    virtual CGItem* FindItemByDBID(CGStorage* pStorage, __int64 nID64);           // 18
    // CGStorageOP::vf19 (0x4B9D40): the count of pItem that fits on the stack in the slot.
    virtual int CountCanBeMerged(CGStorage* pStorage, int nSlot, CGItem* pItem);  // 19
    // CGStorageOP::vf20 (0x4BA270): the summed stack counts.
    virtual int CountItemsHasSameRefObj(CGStorage* pStorage, BOOL bInDB, int nFirst, int nEnd,
                                        RefObjCommon* pRefObj);                 // 20
    // CGStorageOP::vf21 (0x4BA310): adds the equipment slots (0 .. 12) holding an item of the
    // set to *pbyCount.
    virtual void CountItemsOfSet(CGStorage* pStorage, int nSetID, BYTE* pbyCount);  // 21
    // CGStorageOP::vf22 (0x4BA500): the occupied (nOccupied 1) or empty (0) slots; nEnd -1 is
    // the slot count.
    virtual int CountItem(CGStorage* pStorage, int nFirst, int nEnd, int nOccupied);  // 22
    // CGStorageOP::vf23 (0x4BA570)
    virtual int CountEmptySlot(CGStorage* pStorage, int nFirst, int nEnd);        // 23
    // CGStorageOP::vf24 (0x4BA090)
    virtual CGItem* GetFirstItem(CGStorage* pStorage, int nFirst, int nEnd, BYTE* pbySlot);  // 24
    // CGStorageOP::vf25 (0x4BA100): illegal here.
    virtual BYTE RandomSelectNonEmptySlotForDeathPenalty(CGStorage* pStorage,
                                                         DWORD dwArg);          // 25
    // CGStorageOP::vf26 (0x4BA590)
    virtual BOOL ItemExists(CGStorage* pStorage, int nFirst);                     // 26
    // 0x559000 (ReturnConst_0); CGNPCInventoryOP 1, CGCOSInventoryOP / CGPCInventoryOP /
    // CGChestOP / CGGuildChestOP their own.
    virtual BOOL CanStoreThisItem(CGStorage* pStorage, CGItem* pItem) { return 0; }  // 27
    // CGStorageOP::vf28 (0x4BA6A0): the items lose their database ID.
    virtual void MakeAllItemOfflined(CGStorage* pStorage);                        // 28
    // CGStorageOP::vf29 (0x4BA720): the slot count, the item count and the items.
    virtual void WriteToStream(CGStorage* pStorage, CByteStream* pStream, int nMode);  // 29
    // CGStorageOP::vf30 (0x4BA880): the item count and the items of a slot range.
    virtual void WriteRangeToStream(CGStorage* pStorage, int nFirst, int nEnd,
                                    CByteStream* pStream, int nMode);           // 30
    // CGStorageOP::vf31 (0x4BA910): illegal here.
    virtual void RefreshEquipParamEntryForPC(CGStorage* pStorage, DWORD dwArg);   // 31
    // CGStorageOP::vf32 (0x4BA940): the COS summoner items take their COS data out of the
    // vector; data left over is released and logged.
    virtual void RefreshEngagedCOSItem(CGStorage* pStorage,
                                       std::vector<CharData>* pvecData);        // 32
    // CGStorageOP::vf33 (0x4BAAB0): illegal here.
    virtual BOOL CheckEquipsetIntegrity(CGStorage* pStorage);                     // 33
    // CGStorageOP::vf34 (0x4BAAE0): illegal here.
    virtual BOOL CheckAvatarsetIntegrity(CGStorage* pStorage);                    // 34
    // CGStorageOP::vf35 (0x4BAB10): item slot 322 of every item.
    virtual void ProtectItemsFromPenaltyDrop(CGStorage* pStorage, int nProtect);  // 35
    // CGStorageOP::vf36 (0x4BAB70): a new item from a new _Items record goes into the slot.
    virtual BOOL InsertItemWithCreatedItemInDataBase(CGStorage* pStorage, DWORD dwArg,
                                                     __int64 nID64, __int64 nSerial,
                                                     int nRefItemID, BYTE bySlot, int nData,
                                                     BYTE byOptLevel, DWORD dw28, DWORD dw2C,
                                                     BYTE byMagParamNum,
                                                     const __int64* pMagParams);  // 36
    // CGStorageOP::vf37 .. vf43 (0x4BAEA0 .. 0x4BAFC0): illegal here.
    virtual void CheckRentalItemValidity(CGStorage* pStorage);                    // 37
    virtual BOOL PushItem(CGStorage* pStorage, DWORD dwArg1, DWORD dwArg2);       // 38
    virtual BOOL AttachLinkedStorageToItem(CGStorage* pStorage, DWORD dwArg);     // 39
    virtual BOOL CanPushItem(CGStorage* pStorage, DWORD dwArg);                   // 40
    virtual BYTE GetLatestAvailableSlot(CGStorage* pStorage);                     // 41
    virtual void ApplySetItemOptLevel2ThisGroup(CGStorage* pStorage, DWORD dwArg1,
                                                DWORD dwArg2);                  // 42
    virtual void UpdateRentItemInEquipSlot(CGStorage* pStorage);                  // 43
    // CGStorageOP::vf44 (0x4B9A80): back to the pool.
    virtual void Release();                                                       // 44

public:
    bool    m_bInUse;   // +04

    // sub_4BC690 / sub_4BC750 (dynamic initializer and its atexit destructor), sub_4BDB00 /
    // sub_4BDB50 (name), CQue_CGStorageOP::vf00 / sub_4BC850.
    static CChunkAllocatorST<CGStorageOP> s_Pool;
};

C_ASSERT(sizeof(CGStorageOP) == 8);

// ---------------------------------------------------------------------------------------------
// CGStorage: the calls into the operation object of the storage type (GStorage.cpp lines 792 ..
// 2121, sub_4B80F0 .. sub_4B93A0; storage in esi unless noted). Each asserts an owner first;
// an unknown storage type is logged with the owner's name and asserted. The return values of
// both failures are given per function.

// sub_4B80F0: 0 / 0.
BOOL GStorage_SwapItem(CGStorage* pStorage, int nSlot1, int nSlot2);
// sub_4B8170
void GStorage_RemoveItem(CGStorage* pStorage, int nSlot);
// sub_4B81E0
void GStorage_RemoveItemByUpdate(CGStorage* pStorage, STORAGE_UPDATE* pUpdate, int nIndex);
// sub_4B8260: 0 / 0xFF.
BYTE GStorage_FindFirstEmptySlot(CGStorage* pStorage, int nFirst);
// sub_4B82E0: 0 / 0.
BYTE GStorage_FindTotalEmptySlot(CGStorage* pStorage, int nFirst);
// sub_4B8350: only items with a database ID; NULL / NULL.
CGItem* GStorage_FindSameItem(CGStorage* pStorage, CGItem* pItem, int nFirst, BYTE* pbySlot);
// sub_4B83D0: NULL / NULL.
CGItem* GStorage_FindItemHasSameTID(CGStorage* pStorage, BOOL bInDB, int nFirst, int nEnd,
                                    WORD wTypeID, BYTE* pbySlot);
// sub_4B8460: only items with a database ID; NULL / NULL.
CGItem* GStorage_FindItemHasSameRefObj(CGStorage* pStorage, int nFirst, int nEnd,
                                       RefObjCommon* pRefObj, BYTE* pbySlot);
// sub_4B84F0: 0 / 0xFF.
BYTE GStorage_FindItemSlotFrom(CGStorage* pStorage, CGItem* pItem, int nFirst);
// sub_4B8570: 0 / 0xFF.
BYTE GStorage_FindItemSlot(CGStorage* pStorage, CGItem* pItem);
// sub_4B85F0: NULL / NULL.
CGItem* GStorage_FindItemByDBID(CGStorage* pStorage, __int64 nID64);
// sub_4B8670: 0 / 0.
int GStorage_CountCanBeMerged(CGStorage* pStorage, int nSlot, CGItem* pItem);
// sub_4B86F0: 0 / 0.
int GStorage_CountItemsHasSameRefObj(CGStorage* pStorage, BOOL bInDB, int nFirst, int nEnd,
                                     RefObjCommon* pRefObj);
// sub_4B8770: 0 / 0.
int GStorage_CountItem(CGStorage* pStorage, int nFirst, int nEnd, int nOccupied);
// sub_4B87F0 (storage in eax): CountItem(nFirst, nEnd, 0); 0 / 0.
int GStorage_CountEmptySlot(CGStorage* pStorage, int nFirst, int nEnd);
// sub_4B8870: the first item before nEnd; NULL / NULL.
CGItem* GStorage_GetFirstItem(CGStorage* pStorage, int nEnd, BYTE* pbySlot);
// sub_4B88F0: 0 / 0xFF.
BYTE GStorage_RandomSelectNonEmptySlotForDeathPenalty(CGStorage* pStorage, DWORD dwArg);
// sub_4B8970: 0 / 0xFF.
BOOL GStorage_ItemExists(CGStorage* pStorage, int nFirst);
// sub_4B89F0: 0 / 0.
BOOL GStorage_CanStoreThisItem(CGStorage* pStorage, CGItem* pItem);
// sub_4B8A60
void GStorage_MakeAllItemOfflined(CGStorage* pStorage);
// sub_4B8AD0 (storage in ecx; CGObjPC / CGObjCOS slot 294): an unknown storage type writes
// the owner and the items to the fatal log.
void GStorage_WriteToStream(CGStorage* pStorage, CByteStream* pStream, int nMode);
// sub_4B8C30 (storage in ecx): the slot range into g_PCDataStream (mode 1).
void GStorage_WriteRangeToPCData(CGStorage* pStorage, int nFirst, int nEnd);
// sub_4B8D90
void GStorage_RefreshEquipParamEntryForPC(CGStorage* pStorage, DWORD dwArg);
// sub_4B8E00
void GStorage_RefreshEngagedCOSItem(CGStorage* pStorage, std::vector<CharData>* pvecData);
// sub_4B8E70: 0 / 0.
BOOL GStorage_CheckEquipsetIntegrity(CGStorage* pStorage);
// sub_4B8EE0: 0 / 0.
BOOL GStorage_CheckAvatarsetIntegrity(CGStorage* pStorage);
// sub_4B8F50
void GStorage_ProtectItemsFromPenaltyDrop(CGStorage* pStorage, int nProtect);
// sub_4B8FC0: no OptLevel and no magic parameters; 0 / 0.
BOOL GStorage_InsertItemWithCreatedItemInDataBase(CGStorage* pStorage, DWORD dwArg,
                                                  __int64 nID64, __int64 nSerial,
                                                  int nRefItemID, BYTE bySlot, int nData);
// sub_4B9060
void GStorage_CheckRentalItemValidity(CGStorage* pStorage);
// sub_4B90D0
void GStorage_ApplySetItemOptLevel2ThisGroup(CGStorage* pStorage, DWORD dwArg1,
                                             DWORD dwArg2);
// sub_4B9150: 0 / 0.
BOOL GStorage_PushItem(CGStorage* pStorage, DWORD dwArg1, DWORD dwArg2);
// sub_4B91D0 (operation slot 2): NULL / NULL.
CGItem* GStorage_PopItem2(CGStorage* pStorage, int nSlot);
// sub_4B9240: 0 / 0.
BOOL GStorage_AttachLinkedStorageToItem(CGStorage* pStorage, DWORD dwArg);
// sub_4B92B0: 0 / 0.
BOOL GStorage_CanPushItem(CGStorage* pStorage, DWORD dwArg);
// sub_4B9320: 0 / 0xFF.
BYTE GStorage_GetLatestAvailableSlot(CGStorage* pStorage);
// sub_4B93A0
void GStorage_UpdateRentItemInEquipSlot(CGStorage* pStorage);

// ---------------------------------------------------------------------------------------------
// Provided by GS27 (CGStorage): the members the operations use.

// +04 the slots.
inline std::vector<CGItem*>& GStorage_GetSlots(CGStorage* pStorage)
{
    return *(std::vector<CGItem*>*)((BYTE*)pStorage + 0x04);
}
// +14 the owner (a player or a pet).
inline CGObj* GStorage_GetOwner(CGStorage* pStorage)
{
    return *(CGObj**)((BYTE*)pStorage + 0x14);
}
// +18 the storage type (see CGStorageOP).
inline int GStorage_GetType(CGStorage* pStorage)
{
    return *(int*)((BYTE*)pStorage + 0x18);
}
// +20 the slot count.
inline int GStorage_GetSlotCount(CGStorage* pStorage)
{
    return *(int*)((BYTE*)pStorage + 0x20);
}
// sub_4B8000 (storage in esi, slot pushed; CGStorage::GetItem): NULL for an empty slot.
CGItem* GStorage_GetItem(CGStorage* pStorage, int nSlot);
// sub_4B7AE0 (operation in al, +01 pushed): the update is one that the item log records.
BOOL StorageUpdate_IsLogged(BYTE byOperation, BYTE by01);

// Provided by GS25: sub_4A6A50 (type in eax), the operation object of the storage type; NULL
// (asserted) for an unknown type.
CGStorageOP* GStorageOP_GetByType(int nType);

// Provided by GS21 (CGItem)
// sub_490230 (pDest in ebx; pSrc, out pushed)
BOOL GItem_GetMergeCount(CGItem* pDest, CGItem* pSrc, int* pnCount);
// slot 304 (+0x4C0): the COS summoner item takes its COS data out of the vector.
void GItem_Slot304(CGItem* pItem, std::vector<CharData>* pvecData);
// slot 312 (+0x4E0): a new item with nCount of the stack, NULL when it fails.
CGItem* GItem_Slot312(CGItem* pItem, int nCount);
// slot 314 (+0x4E8): the stack count.
int GItem_GetStackCount(CGItem* pItem);
// slot 319 (+0x4FC)
__int64 GItem_Slot319(CGItem* pItem);
// slot 321 (+0x504): the owner of the item.
void GItem_Slot321(CGItem* pItem, CGObj* pOwner);
// slot 322 (+0x508)
void GItem_Slot322(CGItem* pItem, int nValue);
// slot 320 (+0x500, CGItem::vf320 0x48F6E0): Serial64 of the record.
void GItem_SetSerial(CGItem* pItem, __int64 nSerial);
