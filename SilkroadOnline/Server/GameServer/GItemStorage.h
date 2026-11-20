#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "BSLib/DB/Database.h"
#include "GameServer/GObj.h"

// GItemStorage.cpp: the storage item (CGItemStorage, TypeID 3-2-3: an item that holds a storage
// of its own) and its pool, plus the storage helpers of the item part that lie next to it
// (GItem_GetLinkedStorage of AQStorageUpdater.h, PCDataItemEntry_Apply of CharData.h).

class CGItem;
class CGStorage;
class CGObjChar;
struct PCDATA_ITEM_ENTRY;

// ---------------------------------------------------------------------------------------------
// Provided by GS21: CGItemContainer (ctor 0x492A00, dtor sub_492A80, vftable 0xAE9934, 325
// slots), the base of the container items (COS summoner, monster capsule, storage). Its slot 0
// (0x49A990, GS23) and slot 214 (j_CGItem::vf214 0x49A9A0, GS23) are thunks to CGItem's.
#include "GameServer/GItemContainer.h"

// ---------------------------------------------------------------------------------------------
// Provided by GS27 / GS28: CGStorage (0x28 bytes; +0x14 the owner, +0x18 the storage type).

// sub_4B74E0 (__stdcall): the constructor of the embedded storage.
void GStorage_Construct(CGStorage* pStorage);
// CGStorage::dtor.
void GStorage_Destruct(CGStorage* pStorage);
// sub_4B75D0 (__stdcall): drops every item of the storage.
void GStorage_Clear(CGStorage* pStorage);
// sub_4B7680 (row limit in eax / ecx; storage, type, owner, item records, 0, 0, entry
// pushed): fills the storage with the item records; 0 on failure.
int GStorage_LoadItems(int nRowLimit, CGStorage* pStorage, int nType, DWORD dwOwner,
                       CDBRecordList* pItems, int nArg5, int nArg6, PCDATA_ITEM_ENTRY* pEntry);
// sub_4B86F0 (item in ecx, storage in esi; CGStorage::CountItemsHasSameRefObj).
int GStorage_CountItemsHasSameRefObj(CGItem* pItem, CGStorage* pStorage, int nArg1, int nArg2,
                                     int nArg3, int nArg4);

// ---------------------------------------------------------------------------------------------
// CGItemStorage (vftable 0xAEB824, 327 slots; CBase part vftable_4 0xAEBD44; 0x1B8 bytes): the
// container item with a CGStorage at +0x190. New slots 325 / 326.

class CGItemStorage : public CGItemContainer
{
public:
    // CGItemStorage::ctor (0x4A2E10)
    CGItemStorage();
    // sub_4A2E80 (CBase slot 1: vector deleting sub_4A38C0, thunk CGItemStorage::vf01 0x4A3E30)
    virtual ~CGItemStorage();

    // sub_4A2EF0: jumps to the container's slot 0 (0x49A990).
    virtual void Reset();                                                           // 0
    // CGItemStorage::vf212 (0x4A2F20): TRUE only when CGItem's returns exactly 1.
    virtual BOOL Initialize(DWORD dwWorldLayer, DWORD dwGameID, CInstanceObj* pRecord,
                            DWORD dwArg4, DWORD dwArg5);                            // 212
    // CGItemStorage::vf213 (0x4A2DB0): back to the pool.
    virtual void vf213(CGObj** ppObj);                                              // 213
    // CGItemStorage::vf214 (0x4A2F00): the storage is emptied, then the container's slot 214.
    virtual void Release();                                                         // 214
    // CGItemStorage::vf294 (0x4A2F50): CGItem's, then in mode 1 the DWORD of slot 326.
    virtual void WriteToStream(CByteStream* pStream, int nMode);                    // 294
    // CGItemStorage::vf325 (0x4A2F90): for the item's own ID64 the storage is loaded from an
    // empty item entry and the record's Data becomes 0xFF; FALSE for another ID or on failure.
    virtual BOOL LoadEmptyStorage(__int64 nID64);                                   // 325
    // CGItemStorage::vf326 (0x4A30B0): CountItemsHasSameRefObj(1, 0, 0, 0) of the storage,
    // -1 when it has no owner or no type.
    virtual int CountStoredItems();                                                 // 326

    CGStorage* GetStorage()
    {
        return (CGStorage*)m_Storage;
    }

public:
    BYTE                m_Storage[0x28];    // +190 CGStorage (GS27)
};

C_ASSERT(FIELD_OFFSET(CGItemStorage, m_Storage) == 0x190);
C_ASSERT(sizeof(CGItemStorage) == 0x1B8);

// The pool of the storage items (0xCCF050; dynamic initializer sub_4A31E0, atexit sub_4A32B0).
extern CChunkAllocatorST<CGItemStorage> g_GItemStoragePool;

// sub_4A2D70 (GObjFactory.h GObjPool_New3_2_3): an object from the pool, Reset, marked in use.
CGObj* GObjPool_New3_2_3();

// sub_4A3150 (item in ebx, other in esi; sub_526F20): the other item is an expendable (TypeID
// 3-3) with the same Params[9] as the item, and the item's record test sub_492690 is 0.
BOOL GItem_IsMatchingExpendable(CGItem* pItem, CGItem* pOther);

// ---------------------------------------------------------------------------------------------
// Provided by GS21: sub_492690 (item in eax): sub_845B90 of the item's record.
int GItem_492690(CGItem* pItem);
// The DWORD at +0x14C of an item (the first member of CGItem), passed as the owner to
// GStorage_LoadItems.
inline DWORD GItem_Field14C(CGItem* pItem)
{
    return *(DWORD*)((BYTE*)pItem + 0x14C);
}
