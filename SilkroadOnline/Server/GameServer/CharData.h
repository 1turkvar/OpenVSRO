#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"

class CGItem;

// The character data a game object is created from (RTTI CharData, vftable 0xAE0830; PCData
// derives from it): the character record and lists of the records that belong to it (they go
// back to their tables of the shard database on Release; the slots are those of
// ShardDB.cpp). The element types of the two vectors and the list +34 are 4-byte values whose
// meaning the parts that fill them fix; the names here are neutral.
class CharData
{
public:
    typedef std::vector<DWORD>  ValueVector;
    typedef std::list<DWORD>    ValueList;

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
    ValueVector     m_vec08;        // +08
    CDBRecordList   m_listItem;     // +18 slot 4 (CInstanceItem)
    ValueVector     m_vec24;        // +24
    ValueList       m_list34;       // +34
    CDBRecordList   m_list40;       // +40 back to the table of its first record
    DWORD           m_dw4C;         // +4C
    DWORD           m_dw50;         // +50
    CDBRecordList   m_listBindingOption;    // +54 slot 0x33 (CInstanceBindingOptionWithItem)
    CDBRecordList   m_listRentItemInfo;     // +60 slot 0x34 (CInstanceRentItemInfo)
};

C_ASSERT(FIELD_OFFSET(CharData, m_pRecord) == 0x04);
C_ASSERT(FIELD_OFFSET(CharData, m_vec08) == 0x08);
C_ASSERT(FIELD_OFFSET(CharData, m_listItem) == 0x18);
C_ASSERT(FIELD_OFFSET(CharData, m_vec24) == 0x24);
C_ASSERT(FIELD_OFFSET(CharData, m_list34) == 0x34);
C_ASSERT(FIELD_OFFSET(CharData, m_list40) == 0x40);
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
// before its list +0x130). The constructor, the destructor (PCData::dtor) and the code that
// fills the members are of later parts.
class PCData : public CharData
{
public:
    typedef std::vector<CharData>                       CharDataVector;
    typedef std::map<__int64, PCDATA_ITEM_ENTRY>        ItemEntryMap;

    // Provided by the PCData part (PCData::ctor, PCData::dtor).
    PCData();
    virtual ~PCData();                                                      // 0

    // PCData::vf02 (0x431080): with a shard database CharData::Release, then the player's own
    // records and lists.
    virtual void Release();                                                 // 2

public:
    CDBRecordList   m_listSkill;            // +6C slot 5 (CInstanceSkill)
    CDBRecordList   m_listSkillMastery;     // +78 slot 6 (CInstanceSkillMastery)
    CDBRecordList   m_listQuest;            // +84 slot 0x0A (CInstanceQuest)
    CDBRecordList   m_listStaticAvatar;     // +90 slot 0x13 (CInstanceStaticAvatar)
    DWORD           m_adw9C[3];             // +9C
    CharDataVector  m_vecCharData;          // +A8 (CharDataVector_Release)
    DWORD           m_dwB8;                 // +B8
    DWORD           m_dwBC;                 // +BC
    DWORD           m_dwC0;                 // +C0
    CDBRecordList   m_listClientConfig;     // +C4 slot 0x21 (CInstanceClientConfig)
    CDBRecord*      m_pChestInfo;           // +D0 slot 0x2F (CInstanceChestInfo)
    ItemEntryMap    m_mapItemEntry;         // +D4 by the 64-bit key of the item (slot 224)
    DWORD           m_adwE0[4];             // +E0
};

C_ASSERT(FIELD_OFFSET(PCData, m_listSkill) == 0x6C);
C_ASSERT(FIELD_OFFSET(PCData, m_listStaticAvatar) == 0x90);
C_ASSERT(FIELD_OFFSET(PCData, m_vecCharData) == 0xA8);
C_ASSERT(FIELD_OFFSET(PCData, m_dwB8) == 0xB8);
C_ASSERT(FIELD_OFFSET(PCData, m_listClientConfig) == 0xC4);
C_ASSERT(FIELD_OFFSET(PCData, m_pChestInfo) == 0xD0);
C_ASSERT(FIELD_OFFSET(PCData, m_mapItemEntry) == 0xD4);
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
__int64 GItem_Slot224(CGItem* pItem);
// sub_4A30E0 (item in eax, entry in ecx): FALSE on failure.
BOOL PCDataItemEntry_Apply(CGItem* pItem, PCDATA_ITEM_ENTRY* pEntry);
