#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "SR_GameServer/GObj.h"

class CGItem;

// The character data a game object is created from (RTTI CharData, vftable 0xAE0830; PCData
// derives from it): the character record and lists of the records that belong to it (they go
// back to their tables of the shard database on Release; the slots are those of
// ShardDB.cpp). The vectors +08 / +24 hold the slots of the loaded items (sub_44A9A0: +08 the
// inventory, +24 the avatar inventory).
class CharData
{
public:
    typedef std::vector<DWORD>  ValueVector;

    // sub_426690
    CharData();
    // CharData::dtor (0x426570): Release, then the members.
    virtual ~CharData();                                                    // 0
    // CharData::vf01 (0x426440): empties every container and the three counters.
    virtual void Clear();                                                   // 1
    // CharData::vf02 (0x430EB0): with a shard database, the records go back to their tables
    // and every container is emptied.
    virtual void Release();                                                 // 2
    // CharData::vf03 (0x424810): TRUE when the record, the vector +08 and the lists +18 / +54
    // are empty.
    virtual BOOL IsEmpty();                                                 // 3

public:
    CDBRecord*      m_pRecord;      // +04 CInstancePC (slot 1), a COS (slot 7) or a fortress
    ValueVector     m_vecInventorySlot; // +08
    CDBRecordList   m_listItem;     // +18 slot 4 (CInstanceItem)
    ValueVector     m_vecAvatarSlot; // +24
    CDBRecordList   m_listAvatarItem; // +34 slot 4 (CInstanceItem): the avatar inventory (kind 5)
    CDBRecordList   m_listTimedJob; // +40 back to the table of its first record
    DWORD           m_dw4C;         // +4C
    DWORD           m_dwSummonerGameID; // +50
    CDBRecordList   m_listBindingOption;    // +54 slot 0x33 (CInstanceBindingOptionWithItem)
    CDBRecordList   m_listRentItemInfo;     // +60 slot 0x34 (CInstanceRentItemInfo)
};

C_ASSERT(FIELD_OFFSET(CharData, m_pRecord) == 0x04);
C_ASSERT(FIELD_OFFSET(CharData, m_vecInventorySlot) == 0x08);
C_ASSERT(FIELD_OFFSET(CharData, m_listItem) == 0x18);
C_ASSERT(FIELD_OFFSET(CharData, m_vecAvatarSlot) == 0x24);
C_ASSERT(FIELD_OFFSET(CharData, m_listAvatarItem) == 0x34);
C_ASSERT(FIELD_OFFSET(CharData, m_listTimedJob) == 0x40);
C_ASSERT(FIELD_OFFSET(CharData, m_dw4C) == 0x4C);
C_ASSERT(FIELD_OFFSET(CharData, m_listBindingOption) == 0x54);
C_ASSERT(FIELD_OFFSET(CharData, m_listRentItemInfo) == 0x60);
C_ASSERT(sizeof(CharData) == 0x6C);

// The items of a player's entry of PCData::m_mapItemEntry (the mapped part of the 0x38-byte tree
// node: vector +18, list +28).
struct PCDATA_ITEM_ENTRY
{
    std::vector<DWORD>  vecValue;   // +00
    CDBRecordList       listItem;   // +10 slot 4 (CInstanceItem)
};

C_ASSERT(sizeof(PCDATA_ITEM_ENTRY) == 0x1C);

// The character data of a player (RTTI PCData, 0xF0 bytes: AQ_CharDataLoader embeds it at +0x40
// before its list +0x130).
class PCData : public CharData
{
public:
    typedef std::vector<CharData>                       CharDataVector;
    typedef std::map<__int64, PCDATA_ITEM_ENTRY>        ItemEntryMap;

    // PCData::ctor (0x44b100, __stdcall): the members, then the gold and the chest info; the
    // trijob and safe trade pointers are not set.
    PCData();
    // PCData::dtor (0x44abf0, deleting vf00 0x44ad50): Release, then the members.
    virtual ~PCData();                                                      // 0

    // PCData::vf01 (0x44ad70): CharData::Clear, then the lists +6C / +78 / +84 / +9C, the
    // vector, the gold, the chest info, the map and the list +E4 (the static avatar and client
    // config lists and the trijob / safe trade pointers stay).
    virtual void Clear();                                                   // 1
    // PCData::vf02 (0x431080): with a shard database CharData::Release, then the player's own
    // records and lists.
    virtual void Release();                                                 // 2
    // PCData::vf03 (0x44ae90): CharData::IsEmpty's checks plus the skill and mastery lists and
    // the gold.
    virtual BOOL IsEmpty();                                                 // 3

public:
    CDBRecordList   m_listSkill;            // +6C slot 5 (CInstanceSkill)
    CDBRecordList   m_listSkillMastery;     // +78 slot 6 (CInstanceSkillMastery)
    CDBRecordList   m_listQuest;            // +84 slot 0x0A (CInstanceQuest)
    CDBRecordList   m_listStaticAvatar;     // +90 slot 0x13 (CInstanceStaticAvatar)
    CDBRecordList   m_listGameWorldData;    // +9C slot 0x1A (CCharInstanceGameWorldData)
    CharDataVector  m_vecCharData;          // +A8 (CharDataVector_Release)
    DWORD           m_dwGoldLow;            // +B8 the gold of a chest load (__int64, low part)
    DWORD           m_dwGoldHigh;           // +BC (high part)
    CDBRecord*      m_pTrijob;              // +C0 slot 0x1F (CInstanceCharTrijob)
    CDBRecordList   m_listClientConfig;     // +C4 slot 0x21 (CInstanceClientConfig)
    CDBRecord*      m_pChestInfo;           // +D0 slot 0x2F (CInstanceChestInfo)
    ItemEntryMap    m_mapItemEntry;         // +D4 by the 64-bit key of the item (slot 224)
    CDBRecord*      m_pSafeTrade;           // +E0 slot 0x31 (CInstanceCharTrijobSafeTrade)
    CDBRecordList   m_listCollectionBook;   // +E4 slot 0x37 (CInstanceCollectionBook)
};

C_ASSERT(FIELD_OFFSET(PCData, m_listSkill) == 0x6C);
C_ASSERT(FIELD_OFFSET(PCData, m_listStaticAvatar) == 0x90);
C_ASSERT(FIELD_OFFSET(PCData, m_vecCharData) == 0xA8);
C_ASSERT(FIELD_OFFSET(PCData, m_dwGoldLow) == 0xB8);
C_ASSERT(FIELD_OFFSET(PCData, m_listClientConfig) == 0xC4);
C_ASSERT(FIELD_OFFSET(PCData, m_pChestInfo) == 0xD0);
C_ASSERT(FIELD_OFFSET(PCData, m_mapItemEntry) == 0xD4);
C_ASSERT(FIELD_OFFSET(PCData, m_pSafeTrade) == 0xE0);
C_ASSERT(FIELD_OFFSET(PCData, m_listCollectionBook) == 0xE4);
C_ASSERT(sizeof(PCData) == 0xF0);

// sub_431340 (list in eax; AQ_CharDataLoader): the records of a memo list go back to slot 0x15
// (CInstanceMemo), the list is emptied.
void MemoList_Release(CDBRecordList* pList);
// sub_4313B0 (list in eax; AQ_CharDataLoader): the same for slot 0x24
// (CInstanceBlockedWhispererEntity).
void BlockedWhispererList_Release(CDBRecordList* pList);
// sub_431420 (vector in ebx): with the tables of slots 7 and 4 present, every entry releases
// its records (slot 2) and the vector is emptied; otherwise nothing happens.
void CharDataVector_Release(std::vector<CharData>* pVector);
// sub_4316F0 (__stdcall; the chest / inventory operations, slot 39): the entry of the item's key
// (item slot 224) is handed to PCDataItemEntry_Apply and erased when that succeeds. FALSE when
// it fails, TRUE otherwise (also without an entry).
BOOL PCData_ApplyItemEntry(PCData* pData, CGItem* pItem);

// ---------------------------------------------------------------------------------------------
// Provided by the item part (CGItem)

// CGItem slot 224 (+0x380): the 64-bit key of the item (its serial).
inline __int64 GItem_GetID64(CGItem* pItem)
{
    return GObj_Cast(pItem)->GetID64();
}
// sub_4A30E0 (item in eax, entry in ecx): FALSE on failure.
BOOL PCDataItemEntry_Apply(CGItem* pItem, PCDATA_ITEM_ENTRY* pEntry);
