#pragma once

// RefShopLookups.h: typed externs for the foreign (not-yet-ported) record stores that the shop
// ref-data family (Data/CRef*.cpp, Data/CShopItemStock*.cpp) resolves its code-name columns
// against. The owners are the global data aggregate CGlobalDataManager (the single instance lives
// at 0xEEDF08) and three ref-record classes; only the finder entry points and the GetData() offset
// views these Parse methods actually touch are modelled here. No RTTI: the view struct and member
// names are ours. Replace this header with the real class headers once those owners are ported.

#include <windows.h>                // BYTE, WORD, DWORD

#include "BSLib/PoolStl.h"          // LWString

class IFileManager;

// --- Offset views of the foreign records (named fields at the GetData() result) ---

// CRefShopdata::GetData() (0x982750 = record at this+4): one shopdata.txt row. [GetData()+4] = id.
struct SRefShopView
{
    int      nService;        // +00
    int      nID;             // +04  shop id (the value the shop lookups return)
    LWString strCodeName;     // +08
};

// CRefPackageItemData::GetData() (0x9809B0 = record at this+8): one package row. [GetData()+4] = id.
struct SRefPackageView
{
    int nInternal;            // +00
    int nID;                  // +04  package id
};

// A ref object/item record as returned by 0x9461A0; [result+4] = the object (item) id.
struct SRefObjectView
{
    int nUnknown00;           // +00
    int nID;                  // +04  object (item) id
};

// The shop-mapping (group) record; its GetData (0x983CA0) is the identity (returns the record).
// [record+4] = the WORD group id; a code-name LWString sits at +8.
struct SRefShopGroupView
{
    int      nUnknown00;      // +00
    WORD     wGroupID;        // +04
    WORD     wPad06;          // +06
    LWString strName;         // +08
};

// Minimal view of the unported CItemData record (RefObjItem row) as returned by GetItemData
// (0x93F5F0). Only the fields the ported CharacterVisualChange code reads are named: the packed
// TypeID bitfield at +0x000, the code name at +0x008, the base-item ref-id at +0x05C (visual-name
// fallback), the visual-name string at +0x124, the drop model path at +0x140 and the avatar visual slot
// at +0x544; the rest is opaque.
struct SItemDataView
{
    WORD    wPackedTypeId;          // +0x000  packed tid1..tid4 bitfield
    BYTE    _reserved_002[0x06];    // +0x002 .. +0x007  (unmodelled item fields)
    LWString strCodeName;           // +0x008 .. +0x023  CodeName128 (wide, SSO)
    BYTE    _reserved_024[0x38];    // +0x024 .. +0x05B  (unmodelled item fields)
    DWORD   dwBaseItemRef;          // +0x05C  base item ref-id; used when strVisualName is empty
    LWString strNameStrId;          // +0x060 .. +0x07B  NameStrID128: the text-table key of the name
    BYTE    _reserved_07C[0xA8];    // +0x07C .. +0x123  (unmodelled item fields)
    LString strVisualName;          // +0x124 .. +0x13F  item visual name (narrow, SSO)
    LString strAssocFileDrop;       // +0x140 .. +0x15B  AssocFileDrop128: the model of the dropped item
    BYTE    _reserved_15C[0x158];   // +0x15C .. +0x2B3  (unmodelled item fields)
    DWORD   dwItemClass;            // +0x2B4  item class 1..4 (CITeleportGate tooltip: UIIT_STT_GOD_CLASS_n)
    DWORD   _reserved_2B8;          // +0x2B8
    DWORD   dwLevelRangeLow;        // +0x2BC  level range of the item (CITeleportGate tooltip "%d - %d")
    DWORD   dwLevelRangeHigh;       // +0x2C0
    BYTE    _reserved_2C4[0x280];   // +0x2C4 .. +0x543  (unmodelled item fields)
    DWORD   dwAvatarVisualSlot;     // +0x544  avatar visual slot id
};
C_ASSERT(FIELD_OFFSET(SItemDataView, strCodeName)        == 0x008);
C_ASSERT(FIELD_OFFSET(SItemDataView, dwBaseItemRef)      == 0x05C);
C_ASSERT(FIELD_OFFSET(SItemDataView, strNameStrId)       == 0x060);
C_ASSERT(FIELD_OFFSET(SItemDataView, strVisualName)      == 0x124);
C_ASSERT(FIELD_OFFSET(SItemDataView, strAssocFileDrop)   == 0x140);
C_ASSERT(FIELD_OFFSET(SItemDataView, dwItemClass)        == 0x2B4);
C_ASSERT(FIELD_OFFSET(SItemDataView, dwLevelRangeLow)    == 0x2BC);
C_ASSERT(FIELD_OFFSET(SItemDataView, dwLevelRangeHigh)   == 0x2C0);
C_ASSERT(FIELD_OFFSET(SItemDataView, dwAvatarVisualSlot) == 0x544);

// --- Foreign owner classes (unported; only the GetData() accessor is modelled) ---

class CRefShopdata            // unported foreign (shopdata record)
{
public:
    SRefShopView* GetData();  // 0x982750 (this+4)
};

class CRefPackageItemData     // unported foreign (package-item record)
{
public:
    SRefPackageView* GetData();   // 0x9809B0 (this+8)
};

class CRefShopMappingData     // unported foreign (shop-group mapping record)
{
public:
    SRefShopGroupView* GetData(); // 0x983CA0 (identity: returns the record)
};

// FindShopTabByName returns this family's own record (Data/CRefShopTabData.h).
class CRefShopTabData;

// The quest-data record (client/CQuestData.h); only a pointer is needed here.
class CQuestData;

// --- worldmapguidedata.txt loader support (client/CWorldMapGuideData.cpp) ---

// The guide-manager record (client/CWorldMapGuideDataManager.h); pointer only here.
class CWorldMapGuideDataManager;

// The ref-object record returned by the ref-object-by-name lookup (0x945AE0). Its GetData()
// (0x971210 = record+8) yields the data block; CWorldMapGuideData::Parse's 'sub' branch reads one
// DWORD at +0x1C0 of that block. Unported foreign record; only that field is modelled.
struct SWorldMapGuideRefData
{
    BYTE  _reserved_000[0x1C0];     // +0x000 .. +0x1BF  (unmodelled)
    DWORD dwObjectParam;            // +0x1C0
};
C_ASSERT(FIELD_OFFSET(SWorldMapGuideRefData, dwObjectParam) == 0x1C0);

class CWorldMapGuideRefObject      // unported foreign (ref object record)
{
public:
    SWorldMapGuideRefData* GetData();   // 0x971210 (record+8)
};

struct SObjectDefinition;   // Data/SObjectDefinition.h
class CItemData;            // Data/CItemData.h
struct STeleportBuildingRecord;   // Data/CTeleportBuilding.h
struct STypeID;             // TypeID.h
struct SEventZoneRuleView;  // SEventZoneRuleView.h
struct SStructNameRecordView; // SStructNameRecordView.h

// --- CGlobalDataManager code-name finders (thiscall; the one instance is g_GlobalDataManager) ---
// Minimal typed view of the unported aggregate: only the five finders this family calls. Each
// scans one of the manager's name->record maps and returns the record pointer (or NULL).
class CGlobalDataManager
{
public:
    CRefShopdata*        FindShopByName(const LWString& strCodeName);        // 0x926560 (map +0x35C)
    CRefShopTabData*     FindShopTabByName(const LWString& strCodeName);     // 0x926670 (map +0x368)
    CRefPackageItemData* FindPackageByName(const LWString& strCodeName);     // 0x926880 (map +0x344)
    CRefShopMappingData* FindShopMappingByName(const LWString& strCodeName); // 0x926340 (map +0x38C)
    // 0x9461A0: listed as a free function in the index (thiscall on CGlobalDataManager); finds a
    // ref object by code name across three maps. Name kept sub_ (no resolved index name).
    SRefObjectView*      sub_9461A0(const LWString& strCodeName);            // 0x9461A0
    // 0x938140: quest-data lookup. Finds questId in the ordered map at this+0x464
    // (std::map<DWORD, CQuestData*>) and returns the record pointer, or NULL on a miss. Listed as a
    // free function in the index (thiscall on CGlobalDataManager); name kept sub_ (no resolved name).
    CQuestData*          sub_938140(DWORD questId);                          // 0x938140
    // 0x93F5F0: item-data lookup by item ref-id (asserts at GlobalDataManager.cpp:4935 on a miss).
    // The record is the unported CItemData; modelled through SItemDataView.
    SItemDataView*       GetItemData(DWORD dwRefItemId);                     // 0x93F5F0

    // --- worldmapguidedata.txt finders (used by CWorldMapGuideData's readers) ---
    // 0x941710: finds a guide-manager record by name (name->record map at +0x780; node value at
    // +0x24). Returns the record or NULL on a miss. (Index name G1603 "FindNamedRecordAt1924".)
    CWorldMapGuideDataManager* FindNamedRecordAt1924(const LWString& strName);   // 0x941710
    // 0x9419B0: the guide text for a name (map +0x7D4 -> record -> +0x80 -> LWString; L"" on a
    // miss). Fills and returns *pOut.
    LWString*                  GetNamedRecordText(LWString* pOut, const LWString& strName);  // 0x9419B0
    // 0x945AE0: finds a ref object by name (narrow key via 0x4FC950, ref-object map 0x93F3F0).
    // Returns the record or NULL; callers do NOT null-check the result (see BUG(CL-0990)).
    CWorldMapGuideRefObject*   FindRefObjectByName(const LWString& strName);     // 0x945AE0

    // --- ref-object finders by id (CCObjAnimation / CIGIDObject) ---
    // 0x93F710: the ref-object record of dwRefObjId: the character (0x93F370 -> CCharacterData::
    // GetRecord), item (0x93F2F0 -> CItemData::GetRecord) or teleport-building (0x937190 ->
    // CTeleportBuilding::GetRecord) record, i.e. their shared SObjectDefinition base; NULL when none.
    SObjectDefinition*         FindObjectRecordById(DWORD dwRefObjId);           // 0x93F710
    // 0x8CB810 (inline accessor): the item records by ref id (the map at +0x258; the item effect
    // tables of CGlobalEffectManager walk it).
    LMap<DWORD, CItemData*>::Type* GetItemDataMap();                             // 0x8CB810
    // 0x946380: the item id of the wide code name pszCodeName (0 when unknown).
    DWORD                      GetItemIdByWideName(LPCWSTR pszCodeName);         // 0x946380
    // 0x937F80: the teleport-building record of dwRefObjId (CITeleportGate::ReadSpawnData).
    STeleportBuildingRecord*   GetTeleportBuildingRecord(DWORD dwRefObjId);      // 0x937F80
    // 0x93F670: the packed TypeID word of dwRefObjId's record, probed in the same three stores.
    STypeID                    GetTIDFromObjectID(DWORD dwRefObjId);             // 0x93F670

    // --- event-zone rules (OnEventZoneObject) ---
    // 0x9383E0 (index name FindRecordAt1364): the record of byKey in the map at +0x554
    // (std::map<BYTE, record*>), NULL on a miss.
    SEventZoneRuleView*        FindRecordAt1364(BYTE byKey);                     // 0x9383E0
    // 0x938A10 (index name FindRecordAt1412): the record of byKey in the map at +0x584
    // (std::map<BYTE, record*>), NULL on a miss; CICATStruct's debug line names a structure with it.
    SStructNameRecordView*     FindRecordAt1412(BYTE byKey);                     // 0x938A10

    // --- unity servers (event\unity_server.txt, read by CPSTitle::LoadServerList) ---
    // 0x8CB920: the server-name map at +0x4E4 (std::map<WORD, LWString>, 0x30-byte nodes).
    LMap<WORD, LWString>::Type* GetUnityServerMap();                             // 0x8CB920
    // 0x940400 (index lib:stl): the map's entry of wServerId = strName.
    void                       AddUnityServer(WORD wServerId, LWString strName); // 0x940400

    // --- the data-table loading of CGame::LoadGameData (0x844CD0) ---
    // 0x952890 (27071 bytes): read the table pszPath of pFM as data type nDataType (bFileList: the
    // file lists the files to read: skilldataenc / characterdata / itemdata).
    BOOL                       LoadData(IFileManager* pFM, const char* pszPath, int nDataType, BOOL bFileList);
    // 0x936BF0: messagetipdata.txt (UTF-16) as data type nDataType (22).
    void                       LoadMessageTipData(IFileManager* pFM, const char* pszPath, int nDataType);
    // 0x94CCA0: the skill indexes, then the mastery indexes.
    void                       BuildSkillAndMasteryIndexes();
    // 0x93A830: the special-item index over the item records.
    void                       BuildSpecialItemIndex();
    // 0x8CB960: the binary file pszPath of pFM into the buffer at +0x860 (silk.dat).
    void                       LoadBinaryData(IFileManager* pFM, const char* pszPath);
    // 0x927620: create and register the world objects of the loaded tables.
    void                       CreateRegisteredWorldObjects();
    // 0x925860: destroy the reference objects (CGame::ClearWorldObjects).
    void                       ClearReferenceObjects();

    // --- the character / skill records by id (CGEffSoundBody's cue handlers) ---
    // 0x93F630: the character record of dwRefObjId (0x93F370 -> CCharacterData record, 0x971210).
    struct SCharacterRecord*   GetCharacterData(DWORD dwRefObjId);               // 0x93F630
    // 0x93F5D0: the skill record of dwSkillId (FindSkillDataOnDemand 0x93F250 -> +0x774, 0x95F4D0).
    struct SSkillRecordView*   GetSkillData(DWORD dwSkillId);                    // 0x93F5D0
};

extern CGlobalDataManager g_GlobalDataManager;   // 0xEEDF08
