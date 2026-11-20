#pragma once

#include <list>
#include <string>

#include <winsock2.h>
#include <windows.h>
#include <sqltypes.h>

#include "GameServer/AQBase.h"
#include "GameServer/GObj.h"
#include "GameServer/StorageUpdate.h"

class CGObjChar;
class CGObjPC;
class CGItem;
class CInstanceItem;
class CInstanceBindingOptionWithItem;
struct RefPrice;

// The storages of an object (CGStorage, the inventory and the chests of a player or a pet).
class CGStorage;

enum
{
    GOBJ_STORAGE_INVENTORY      = 0x1C10,   // every storage owner
    GOBJ_STORAGE_AVATAR         = 0x1C34,   // the avatar inventory of a player
    GOBJ_STORAGE_CHEST          = 0x1D74,   // the chest of a player
    GOBJ_STORAGE_GUILD_CHEST    = 0x1FD8,   // the guild chest of a player
};

inline CGStorage* GObjChar_GetStorage(CGObjChar* pChar, DWORD dwOffset)
{
    return (CGStorage*)((BYTE*)pChar + dwOffset);
}

// AQ_StorageUpdater (vftable 0xAE5688, 0x1D8 bytes; AsyncQuery_Storage.cpp): the statements of
// one inventory / storage operation (STORAGE_UPDATE, operation m_Update.m_byOperation). Init
// builds them from the update, Execute runs them; operations that create an item read its new
// database ID (m_nResult) and serial (m_nSerial) back, and the item gets them in OnComplete.
class AQ_StorageUpdater : public CGameAQJobT<AQ_StorageUpdater>
{
public:
    typedef std::list<std::string>                      StringList;
    typedef std::list<CInstanceBindingOptionWithItem*>  OptionList;

    // AQ_StorageUpdater::ctor (0x4595d0)
    AQ_StorageUpdater();
    // sub_4596D0 (deleting vf00 0x461280): ReleaseId, then the members.
    virtual ~AQ_StorageUpdater();                                           // 0

    // AQ_StorageUpdater::vf02 (0x459e60)
    virtual void ReleaseId();                                               // 2
    // AQ_StorageUpdater::vf06 (0x45ce90)
    virtual bool Execute();                                                 // 6
    // AQ_StorageUpdater::vf07 (0x45d4a0): the new item gets its database ID; the player is
    // told (slot 373). Always true.
    virtual bool OnComplete();                                              // 7
    // AQ_StorageUpdater::vf08 (0x45d780): logged with the statements; the player is told.
    virtual bool OnFail();                                                  // 8
    // AQ_StorageUpdater::vf09 (0x459ee0): the player of the JID (asserted) is busy (slot 342).
    virtual void OnPost();                                                  // 9
    // AQ_StorageUpdater::vf10 (0x459f20): the player of the JID, if it is still the same
    // player, is free again.
    virtual void OnUnpost();                                                // 10
    // AQ_StorageUpdater::vf11 (0x45d940): the player of the update is set again; the storage
    // owner is the player itself or its pet with m_dwOwnerID.
    virtual void Slot11(CGObjPC* pPC);                                      // 11
    // AQ_StorageUpdater::vf12 (0x45a5d0): the statement of operation 24 (a cash item bought into
    // the inventory of pPC).
    virtual BOOL BuildBuyCashItem(CGObjPC* pPC);                            // 12
    // AQ_StorageUpdater::vf13 (0x45cb70): Execute of operation 24.
    virtual bool DoWorkBuyCashItem();                                       // 13

    // AQ_StorageUpdater::Init (0x459f70, the update in ecx, the job pushed; CGObjPC slots 139 /
    // 140, the buy back sub_42AAE0, sub_50FA50): the owner task, a copy of the update and its
    // statements. FALSE (mostly asserted and logged with the source line) on failure.
    BOOL Init(STORAGE_UPDATE* pUpdate);

private:
    // sub_45D390: the operations whose statement returns the new item (Execute reads the ID).
    BOOL HasItemResult() const;
    // sub_45D3F0: the operations whose new item takes its binding options along.
    BOOL NeedsBindingOptions() const;
    // sub_45D440: the operations whose new item takes its rent info along.
    BOOL NeedsRentInfo() const;

    // AQ_StorageUpdater::Init_7 (0x45b5a0): a move / merge / split / swap inside one storage.
    BOOL BuildMoveInStorage(STORAGE_UPDATE* pSub, CGStorage* pStorage, DWORD dwJID,
                            DWORD dwCharID);
    // AQ_StorageUpdater::Init_6 (0x45c9a0): a move between two storages (the item ID given).
    BOOL BuildMoveBetweenStorages(STORAGE_UPDATE* pSub, CGStorage* pFrom, CGStorage* pTo,
                                  __int64 nItemID);
    // AQ_StorageUpdater::Init_2 (0x45a840): the item of slot m_by03 leaves pStorage.
    BOOL BuildDeleteItem(CGObjPC* pPC, CGStorage* pStorage, __int64 nOwnerID);
    // sub_45A9A0: a new item in slot m_bySlot of pStorage (BuildQuery_AddItem).
    BOOL BuildAddItem(DWORD dwCharID, CGObjPC* pPC, CGStorage* pStorage);
    // AQ_StorageUpdater::Init_3 (0x45ada0): the statement of a new item with magic parameters.
    BOOL BuildAddItemMagic(CGItem* pItem, DWORD dwCharID, char* pszSql);
    // AQ_StorageUpdater::Init_4 (0x45af70): chest / guild chest / avatar inventory moves and the
    // gold of the chests.
    BOOL BuildChestMove(CGObjPC* pPC);
    // sub_45BB60: a sold item bought back (operation 0x22).
    BOOL BuildRestoreSoldItem(CGObjPC* pPC, CGStorage* pStorage, DWORD dwCharID);
    // AQ_StorageUpdater::Init_5 (0x45b970): the same for an item with magic parameters.
    BOOL BuildRestoreSoldItemMagic(CGItem* pItem, DWORD dwCharID, __int64 nGold, char* pszSql);
    // sub_45BFD0: the _Bind_Option_Manager statements of the binding options of the new item.
    BOOL BuildBindingOptions(CGItem* pItem);
    // sub_45C270 (DoWork_AddBindingOption)
    bool DoWorkAddBindingOption();
    // sub_45C580: the _Rent_Info_Manager statement of the new item.
    BOOL BuildRentInfo(CGItem* pItem);
    // sub_45C7D0 (DoWork_AddRentInfo)
    bool DoWorkAddRentInfo();
    // sub_45D5D0: the item in slot m_bySlot of pStorage gets m_nResult / m_nSerial.
    BOOL SetItemDBID(CGStorage* pStorage);

public:
    STORAGE_UPDATE  m_Update;           // +028
    StringList      m_listQuery;        // +160 the statements of the operation
    StringList      m_listBindQuery;    // +16C the _Bind_Option_Manager statements
    OptionList      m_listOption;       // +178 their binding options (not owned)
    StringList      m_listRentQuery;    // +184 the _Rent_Info_Manager statement
    DWORD           m_dwJID;            // +190 slot 2 of the player of the update
    DWORD           m_dwOwnerID;        // +194 the object ID of the storage owner
    __int64         m_nResult;          // +198 the return value (the new item ID)
    __int64         m_n1A0;             // +1A0 cleared by ReleaseId only
    __int64         m_nSerial;          // +1A8 the serial of the item
    DWORD           m_dwCharID;         // +1B0 slot 224 of the storage owner
    std::string     m_str1B4;           // +1B4 cleared by Init / ReleaseId only
    CGItem*         m_pItem;            // +1D0 the item the result goes to
    DWORD           m_dw1D4;            // +1D4 cleared only
};

C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_Update) == 0x28);
C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_listQuery) == 0x160);
C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_listOption) == 0x178);
C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_dwJID) == 0x190);
C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_nResult) == 0x198);
C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_nSerial) == 0x1A8);
C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_str1B4) == 0x1B4);
C_ASSERT(FIELD_OFFSET(AQ_StorageUpdater, m_pItem) == 0x1D0);
C_ASSERT(sizeof(AQ_StorageUpdater) == 0x1D8);

AQ_JOB_POOL_DECL(AQ_StorageUpdater);

// The price block of an update (+0x88): the 0x88 bytes the update code calls STORAGE_UPDATE_LIST
// are a RefPrice (mask, then 16 amounts) in the package item code.
inline const RefPrice& StorageUpdate_GetPrice(const STORAGE_UPDATE& update)
{
    return *(const RefPrice*)&update.m_List;
}

// The statement of a _Rent_Info_Manager call for the rent info of pItem (the formatting shared
// by sub_45C580 and sub_45EA30); the result of StringCchPrintfA.
HRESULT AQ_FormatRentInfo(char* pszSql, CGItem* pItem);
// The parameters of a _Rent_Info_Manager call: the return value (int output).
bool AQ_ExecRentInfo(const std::string& strQuery, const char* pszFunction, int nLine);

// ---------------------------------------------------------------------------------------------
// Provided by GS19 / GS20 / GS27 / GS34 .. GS41 (CGObj, CGObjChar, CGObjPC, CGItem, CGStorage)

// sub_4B8000 (storage in esi, slot pushed; CGStorage::GetItem, GStorage.cpp): NULL for an
// empty slot.
CGItem* GStorage_GetItem(CGStorage* pStorage, int nSlot);
// sub_4B87F0 (storage in eax; 13, -1 pushed; GStorage.cpp CGStorage::CountEmptySlot): the
// number of empty slots from nFirstSlot on; 0 (asserted) without an owner (+0x14) or when the
// storage type (+0x18) is unknown (logged with the owner's name). Provided by GS28.
int GStorage_CountEmptySlot(CGStorage* pStorage, int nFirstSlot, int nMinusOne);
// +0x18 of a storage (asserted 0 for operation 4 of a move).
inline DWORD GStorage_Field18(CGStorage* pStorage)
{
    return *(DWORD*)((BYTE*)pStorage + 0x18);
}
// sub_4A31C0 (item in eax): the storage inside the item (+0x190), NULL when it has none.
CGStorage* GItem_GetLinkedStorage(CGItem* pItem);
// CGObj::GetTID (0x485c90, GObj.h) for an item.
inline const WORD* GObj_GetTID(CGItem* pItem, WORD* pwTypeID)
{
    return GObj_GetTID((CGObj*)pItem, pwTypeID);
}
// sub_4FC0C0 (map owner in edi, ID pushed): the pet of a player (+0x1CE8) with the object ID.
CGObjChar* GObjPC_FindPetByID(BYTE* pPetOwner, DWORD dwObjectID);
// slot 1 (+0x04): the reference object ID.
inline DWORD GObjChar_GetRefID(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->GetRefObjID();
}
// slot 11 (+0x2C) of the storage owner: tested for the pet operations 16 .. 20.
inline int GObjChar_GetSlot11(CGObjChar* pChar)
{
    return GObj_Cast(pChar)->IsCOS();
}
// CGItem slots.
// slot 20 (+0x50)
inline int GItem_Slot20(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsContainerItem();
}
// slot 21 (+0x54)
inline int GItem_Slot21(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsContainerSummonerItem();
}
// slot 22 (+0x58) specialty
inline int GItem_Slot22(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsSpecialty();
}
// slot 31 (+0x7C)
inline int GItem_Slot31(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsGold();
}
// slot 33 (+0x84) equipment
inline int GItem_Slot33(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsEquip();
}
// slot 46 (+0xB8)
inline int GItem_Slot46(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsQuest_n_EventItem();
}
// slot 47 (+0xBC)
inline int GItem_Slot47(CGItem* pItem)
{
    return GObj_Cast(pItem)->IsCashItem();
}
// slot 223 (+0x37C)
inline void GItem_SetID64(CGItem* pItem, __int64 nID64)
{
    GObj_Cast(pItem)->SetID64(nID64);
}
// slot 259 (+0x40C)
inline int GItem_Slot259(CGItem* pItem)
{
    return GObj_Cast(pItem)->vf259();
}
// slot 274 (+0x448) magic
inline int GItem_Slot274(CGItem* pItem)
{
    return GObj_Cast(pItem)->vf274();
}
int GItem_Slot300(CGItem* pItem);                           // slot 300 (+0x4B0) magic
void GItem_SetSerial(CGItem* pItem, __int64 nSerial);       // slot 320 (+0x500)
int GItem_Slot324(CGItem* pItem);                           // slot 324 (+0x510) rent
BOOL GItem_SetRentItemID(CGItem* pItem, __int64 nID64);     // slot 325 (+0x514)

// ---------------------------------------------------------------------------------------------
// Provided by the CInstanceItem part of SR_GameServer (0x845A10 .., the rent info +0xD4 and the
// binding options +0xC8 of the record)

// sub_845A10 (record in eax): nItemDBID of the rent info (asserted to exist) through its
// setter; false when the table cannot be updated.
bool InstanceItem_SetRentItemDBID(CInstanceItem* pRecord, __int64 nItemDBID);
// sub_846460 (record in edx): nItemDBID of every binding option.
void InstanceItem_SetBindingOptionsDBID(CInstanceItem* pRecord, __int64 nItemDBID);
// sub_845B70 / sub_845B90 / sub_845CC0 / sub_845CE0 (record in eax): the rent columns, 0 without
// rent info.
__int64 InstanceItem_GetRentItemDBID(CInstanceItem* pRecord);
int InstanceItem_GetRentType(CInstanceItem* pRecord);
WORD InstanceItem_GetRentCanDelete(CInstanceItem* pRecord);
WORD InstanceItem_GetRentCanRecharge(CInstanceItem* pRecord);
// sub_845BC0 (record in esi, pFirst in ecx, pSecond in eax): the period of the rent (2000-1-1
// without rent info).
void InstanceItem_GetRentPeriod(CInstanceItem* pRecord, TIMESTAMP_STRUCT* pFirst,
                                TIMESTAMP_STRUCT* pSecond);
// sub_845C50 (record in ecx, buffer in eax): MeterRateTime.
void InstanceItem_GetRentMeterRateTime(CInstanceItem* pRecord, TIMESTAMP_STRUCT* pTime);
// sub_845E00 (record in eax): nPackingState and nPackingTime (the rent info is not checked).
void InstanceItem_GetRentPacking(CInstanceItem* pRecord, WORD* pwState, int* pnTime);
