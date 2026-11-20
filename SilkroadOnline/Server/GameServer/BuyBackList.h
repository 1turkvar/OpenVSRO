#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"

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
// Provided by GS7 (the packet streams and the item helpers of 0x42C000 .. 0x42FFFF)

// sub_42C8F0 (stream in edi): the stream reads / writes the packet's buffer.
void ByteStream_AttachMsg(CByteStream* pStream, CMsg* pMsg);
// sub_42C820 (packet in eax, stream in esi): the positions go back to the packet, the stream
// lets the buffer go (its destructor asserts that it did).
void ByteStream_DetachMsg(CMsg* pMsg, CByteStream* pStream);
// The destructor of such a stream (inlined; 0x42F7D0): asserts that it holds no buffer.
inline void ByteStream_AssertDetached(CByteStream* pStream)
{
    if (*(BYTE**)((BYTE*)pStream + 0x10))
        BSAssertFail();
}
// sub_846280 (item in eax; stream, mode): the parts of an item after its columns.
void InstanceItem_WriteExtra(CInstanceItem* pItem, CByteStream* pStream, int nMode);
// sub_42FC10 (item in eax, count in ecx): the stack count of the item.
void InstanceItem_SetCount(CInstanceItem* pItem, int nCount);
// sub_42F770 (item in esi): what the item object is made from, NULL without it.
void* InstanceItem_GetSource(CInstanceItem* pItem);

// ---------------------------------------------------------------------------------------------
// Provided by the AQ job part: the storage update of an inventory operation (0x22: buy back).

class CGameDBJob;
// The frame of sub_42AAE0 leaves 0x13C bytes for it with the 64-bit values at +50 / +58.
#pragma pack(push, 4)
class AQ_StorageUpdater
{
public:
    AQ_StorageUpdater();                        // sub_42F9F0
    ~AQ_StorageUpdater();                       // sub_42F910
    BOOL Init(CGameDBJob* pJob);                // AQ_StorageUpdater::Init

    BYTE        m_byOperation;  // +00 0x22 buy back, 0xFF failed
    BYTE        m_ab01[3];
    BYTE        m_bySlot;       // +04
    BYTE        m_ab05;
    WORD        m_wCount;       // +06
    BYTE        m_ab08[8];
    BYTE        m_byIndex;      // +10
    BYTE        m_ab11[0x17];
    CGObjPC*    m_pPC;          // +28
    CGObjPC*    m_pPC2;         // +2C
    BYTE        m_ab30[0x20];
    __int64     m_nValue;       // +50
    __int64     m_nItemSerial;  // +58
    BYTE        m_ab60[0xDC];   // size guessed from the stack frame of sub_42AAE0
};
#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_pPC) == 0x28);
C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_nValue) == 0x50);
C_ASSERT(sizeof(AQ_StorageUpdater) == 0x13C);

// sub_459E20: a new job of the game's database thread; slot 3 (+0xC, the job pushed) gives it
// back; sub_4E7350 (job in eax, 1) posts it (FALSE on failure).
CGameDBJob* GameDBJob_Alloc();
void GameDBJob_Release(CGameDBJob* pJob);
BOOL GameDBJob_Post(CGameDBJob* pJob, int nOne);
// sub_468BB0 (the updater in ecx, after the getter of 0xD6A94C): the update is handed on.
class CManager_D6A94C;
void Manager_D6A94C_OnStorageUpdated(CManager_D6A94C* pMgr, AQ_StorageUpdater* pUpdater);

// ---------------------------------------------------------------------------------------------
// Provided by GS34 / GS41 (CGObjPC), GS20 (CGObjFactory) and the inventory part

// The inventory of a player (+0x1C10).
class CPCInventory;
inline CPCInventory* GObjPC_GetInventory(CGObjPC* pPC)
{
    return (CPCInventory*)((BYTE*)pPC + 0x1C10);
}
// sub_4B8260 (inventory in esi, 13): the first free slot, 0xFF when there is none.
BYTE Inventory_FindFreeSlot(CPCInventory* pInventory, int nKind);
// sub_4B7E90 (inventory in esi; slot, item): puts the item into the slot.
void Inventory_PutItem(CPCInventory* pInventory, BYTE bySlot, CGItem* pItem);
// sub_4B81E0 (inventory in esi; updater, 1): undoes the operation of a failed update.
void Inventory_UndoUpdate(CPCInventory* pInventory, AQ_StorageUpdater* pUpdater, int nOne);
// The character record of a player (+0x34).
inline CInstancePC* GObjPC_GetRecord(CGObjPC* pPC)
{
    return *(CInstancePC**)((BYTE*)pPC + 0x34);
}
// slot 91 (+0x16C): the gold of the player changes (amount, reason 0x23, 1, 1).
void GObjPC_ChangeGold(CGObjPC* pPC, __int64 nAmount, int nReason, int n1, int n2);
// sub_489730 (source in ecx; factory, the first DWORD of the position, 0, 0, 1): a new item
// object, NULL on failure.
class CGObjFactory;
CGItem* GObjFactory_CreateItem(void* pSource, CGObjFactory* pFactory, DWORD dwPosition,
                               int nZero, int nZero2, int nOne);
// Item slots 19 (+0x4C), 314 (+0x4E8, the count when 19 is set) and 319 (+0x4FC).
BOOL GItem_Slot19(CGItem* pItem);
WORD GItem_Slot314(CGItem* pItem);
__int64 GItem_Slot319(CGItem* pItem);
