#pragma once

#include <windows.h>
#include <list>
#include <string>
#include <vector>

#include "BSLib/DB/Database.h"

class CGItem;
class CGObjChar;
class CGStorageOP;
class CInstanceRentItemInfo;
class CPCInventory;
struct PCDATA_ITEM_ENTRY;

// GStorage.cpp: the item slots of a character or a storage item (the inventory of a player at
// +0x1C10, a second storage at +0x1C34, the storage of CGItemStorage at +0x190). The slot
// operations go through the static operator of the storage type (CGStorageOP, sub_4A6A50).
// The first part of the file (up to SplitItemTo) is here; the rest (from sub_4B80F0) is GS28's.

// ---------------------------------------------------------------------------------------------
// CGStorage (vftable 0xAED54C, 1 slot: the deleting destructor 0x4B7540; 0x24 bytes)

typedef std::vector<CGItem*> GItemVector;
typedef std::list<std::string> StringList;

class CGStorage
{
public:
    // sub_4B74E0 (__stdcall; CGObjPC::ctor, CGItemStorage::ctor)
    CGStorage();
    // CGStorage::dtor (0x4B7560): the items are removed, then the vector goes.
    virtual ~CGStorage();                                                   // 0

    // sub_4B75D0 (__stdcall; the slot 214 of the characters and of CGItemStorage): every item
    // is removed from the game, the slots are dropped and the storage is unset.
    void Clear();
    // sub_4B7680 (available size in eax, capacity in ecx; the slot 349 of the characters,
    // CGItemStorage): sets the storage up and fills the slots with the item records of pItems
    // (taken from the list); pEntry gives the slot of every record (else the order), the rent
    // infos are attached on the way. 0 on failure.
    int Init(int nAvailable, int nCapacity, int nType, CGObjChar* pOwner, CDBRecordList* pItems,
             void* pInitData, CDBRecordList* pRentInfos, PCDATA_ITEM_ENTRY* pEntry);
    // sub_4B7B50 (storage in ebx; CGObjCOS::vf320, CGObjPC::vf320): the UPDATE statement of
    // group 2 of every item with a database ID (the groups 0 / 1 are cleared first) into
    // pQueries; nothing for type 1 or an unset storage.
    void CollectUpdateQueries(StringList* pQueries);
    // sub_4B7D80 (storage in eax, size in cl; CBuffCharacterStatusForPet::vf01, sub_4E73D0): the
    // used size; the capacity grows to it (the slots too when it does not shrink). TRUE.
    BOOL SetSize(BYTE bySize);
    // sub_4B7DE0 (__stdcall; CGObjNPC::vf398): the same as Clear (a second copy).
    void Clear2();

    // sub_4B7E90 (storage in esi; slot, item pushed; CGStorage::SetItem, line 622): slot 1 of the
    // operator.
    BOOL SetItem(int nSlot, CGItem* pItem);
    // sub_4B7F10 (storage in esi, slot pushed; CGStorage::PopItem, line 656): slot 3.
    CGItem* PopItem(int nSlot);
    // sub_4B7F80 (storage in esi; slots pushed; CGStorage::MoveItem, line 690): slot 4.
    BOOL MoveItem(int nFrom, int nTo);
    // sub_4B8000 (storage in esi, slot pushed; CGStorage::GetItem, line 724): slot 5; NULL for
    // an empty slot.
    CGItem* GetItem(int nSlot);
    // sub_4B8070 (storage in esi; slots, count pushed; CGStorage::SplitItemTo, line 758): slot 6.
    BOOL SplitItemTo(int nFrom, int nTo, int nCount);

    // sub_4B7A50 (rent infos in eax, item pushed): the rent info of the item's ID64 is attached
    // to the item and taken from the list; FALSE (asserted) when it does not attach.
    static BOOL AttachRentInfo(CDBRecordList* pRentInfos, CGItem* pItem);
    // sub_4B7CF0 (item in eax; CGPCInventoryOP::vf25): an item with a database ID that is not
    // bound (+0x15C), no quest / event or cash item, slot 286 set, no container and no equipment
    // of rarity 2 or 6.
    static BOOL IsMovableItem(CGItem* pItem);

    // The operator of the storage type for the slot operations; logged with the owner's name
    // and asserted without one (NULL also without an owner).
    CGStorageOP* GetOP(const char* pszFunction, int nLine);

public:
    GItemVector     m_vecItem;      // +04
    CGObjChar*      m_pOwner;       // +14
    int             m_nType;        // +18 -1: unset
    int             m_nCapacity;    // +1C
    int             m_nSize;        // +20 the slots in use
};

C_ASSERT(sizeof(GItemVector) == 0x10);
C_ASSERT(FIELD_OFFSET(CGStorage, m_vecItem) == 0x04);
C_ASSERT(FIELD_OFFSET(CGStorage, m_pOwner) == 0x14);
C_ASSERT(FIELD_OFFSET(CGStorage, m_nType) == 0x18);
C_ASSERT(FIELD_OFFSET(CGStorage, m_nCapacity) == 0x1C);
C_ASSERT(FIELD_OFFSET(CGStorage, m_nSize) == 0x20);
C_ASSERT(sizeof(CGStorage) == 0x24);

// sub_4B7AE0 (type in al, kind pushed; CGStorageOP::vf08, sub_4E73D0): types 0, 1 and 16 for
// every kind but 2, types 9 and 20 for any kind.
BOOL GStorage_CheckType(BYTE byType, BYTE byKind);

// The entry points the other parts call.
void GStorage_Construct(CGStorage* pStorage);
void GStorage_Destruct(CGStorage* pStorage);
void GStorage_Clear(CGStorage* pStorage);
int GStorage_LoadItems(int nRowLimit, CGStorage* pStorage, int nType, DWORD dwOwner,
                       CDBRecordList* pItems, int nArg5, int nArg6, PCDATA_ITEM_ENTRY* pEntry);
// sub_4B8000 / sub_4B7F10 / sub_4B7E90 (AQStorageUpdater, OpenMarket, TradeMgr, BuyBackList):
// GetItem, PopItem, SetItem.
CGItem* GStorage_GetItem(CGStorage* pStorage, int nSlot);
CGItem* GStorage_PopItem(CGStorage* pStorage, int nSlot);
BOOL GStorage_PutItem(CGStorage* pStorage, int nSlot, CGItem* pItem);
void Inventory_PutItem(CPCInventory* pInventory, BYTE bySlot, CGItem* pItem);

// ---------------------------------------------------------------------------------------------
// Provided by GS25: sub_4A6A50 (type in eax): the static storage operator of the type.
CGStorageOP* GStorageOP_Get(int nType);

// Provided by GS28: the slots of CGStorageOP (vftable 0xAEC6EC) the storage calls.
BOOL GStorageOP_SetItem(CGStorageOP* pOP, CGStorage* pStorage, int nSlot, CGItem* pItem);  // 1
CGItem* GStorageOP_PopItem(CGStorageOP* pOP, CGStorage* pStorage, int nSlot);              // 3
BOOL GStorageOP_MoveItem(CGStorageOP* pOP, CGStorage* pStorage, int nFrom, int nTo);       // 4
CGItem* GStorageOP_GetItem(CGStorageOP* pOP, CGStorage* pStorage, int nSlot);              // 5
BOOL GStorageOP_SplitItemTo(CGStorageOP* pOP, CGStorage* pStorage, int nFrom, int nTo,
                            int nCount);                                                    // 6

// Provided by GS21 / GS22: the CGItem slots above 299 the storage calls.
int GItem_GetCount(CGItem* pItem);                              // slot 314 (+0x4E8)
void GItem_SetCount(CGItem* pItem, int nCount);                 // slot 315 (+0x4EC)
void GItem_SetOwnerChar(CGItem* pItem, CGObjChar* pOwner);      // slot 321 (+0x504)
// sub_4926D0 (item in eax, rent info pushed; GItem.h of GS21)
BYTE GItem_AttachRentInfo(CGItem* pItem, CInstanceRentItemInfo* pRentInfo);
