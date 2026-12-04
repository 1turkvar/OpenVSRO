#pragma once

// RefShopLookups.h: typed externs for the foreign (not-yet-ported) record stores that the shop
// ref-data family (Data/CRef*.cpp, Data/CShopItemStock*.cpp) resolves its code-name columns
// against. The owners are the global data aggregate CGlobalDataManager (the single instance lives
// at 0xEEDF08) and three ref-record classes; only the finder entry points and the GetData() offset
// views these Parse methods actually touch are modelled here. No RTTI: the view struct and member
// names are ours. Replace this header with the real class headers once those owners are ported.

#include <windows.h>                // BYTE, WORD, DWORD

#include "BSLib/PoolStl.h"          // LWString

class CRefShopTabGroupData;
class CRefScrapOfPackageItemData;
class CRefPricePolicyOfItem;

// --- Offset views of the foreign records (named fields at the GetData() result) ---

// CRefShopdata::GetData() (0x982750 = record at this+4): one shopdata.txt row. [GetData()+4] = id.
struct SRefShopView
{
    int      nService;        // +00
    int      nID;             // +04  shop id (the value the shop lookups return)
    LWString strCodeName;     // +08
    LVector<CRefShopTabGroupData*>::Type vecTabGroups;  // +24 (AddTabGroup; accessor 0x982760 = shop+0x28)
};
C_ASSERT(FIELD_OFFSET(SRefShopView, vecTabGroups) == 0x24);

// CRefPackageItemData::GetData() (0x9809B0 = record at this+8): one package row. [GetData()+4] = id.
struct SRefPackageView
{
    int nInternal;            // +00
    int nID;                  // +04  package id
};

// The shop-mapping (group) record; its GetData (0x983CA0) is the identity (returns the record).
// [record+4] = the WORD group id; a code-name LWString sits at +8.
class CRefShopdata;
struct SRefShopGroupView
{
    int      nUnknown00;      // +00
    WORD     wGroupID;        // +04
    WORD     wPad06;          // +06
    LWString strName;         // +08
    DWORD    dwNpcID;         // +24 the NPC of the group (CGlobalDataManager::FindShopGroupByNpcId)
    DWORD    dwUnknown28;     // +28
    LVector<CRefShopdata*>::Type vecShops;  // +2C the shops of the group (accessor 0x983CB0)
};
C_ASSERT(FIELD_OFFSET(SRefShopGroupView, dwNpcID)  == 0x24);
C_ASSERT(FIELD_OFFSET(SRefShopGroupView, vecShops) == 0x2C);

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
    // vtable slot 0: CGlobalDataManager::ReleaseAllData deletes the records through it.
    virtual ~CRefShopdata();
    SRefShopView* GetData();  // 0x982750 (this+4)
    // 0x983A60: adds a tab group of refmappingshopwithtab.txt (CGlobalDataManager::LoadData).
    void AddTabGroup(CRefShopTabGroupData* pTabGroup);
};

class CRefPackageItemData     // unported foreign (package-item record)
{
public:
    // vtable slot 0: CGlobalDataManager::ReleaseAllData deletes the records through it.
    virtual ~CRefPackageItemData();
    SRefPackageView* GetData();   // 0x9809B0 (this+8)
    // 0x981B00: adds a scrap row of refscrapofpackageitem.txt (CGlobalDataManager::LoadData).
    void AddItem(CRefScrapOfPackageItemData* pScrap);
    // 0x980D90: applies a refpricepolicyofitem.txt row (CGlobalDataManager::LoadData).
    void ApplyPaymentData(CRefPricePolicyOfItem* pPrice);
};

class CRefShopMappingData     // unported foreign (shop-group mapping record)
{
public:
    // 0x984280 (index ReleaseMembers; no vptr): CGlobalDataManager::ReleaseAllData deletes the records.
    ~CRefShopMappingData();
    SRefShopGroupView* GetData(); // 0x983CA0 (identity: returns the record)
};

// FindShopTabByName returns this family's own record (Data/CRefShopTabData.h).
class CRefShopTabData;

// The quest-data record (client/CQuestData.h); only a pointer is needed here.
class CQuestData;

// --- worldmapguidedata.txt loader support (client/CWorldMapGuideData.cpp) ---

// The guide-manager record (client/CWorldMapGuideDataManager.h); pointer only here.
class CWorldMapGuideDataManager;

struct SObjectDefinition;   // Data/SObjectDefinition.h
class CItemData;            // Data/CItemData.h
struct STeleportBuildingRecord;   // Data/CTeleportBuilding.h
struct STypeID;             // TypeID.h
struct SEventZoneRuleView;  // SEventZoneRuleView.h
struct SStructNameRecordView; // SStructNameRecordView.h

// --- CGlobalDataManager: client/CGlobalDataManager.h (the real class, ported from LoadData) ---

#include "client/CGlobalDataManager.h"
#include "client/Data/SObjectDefinition.h"   // FindObjectRecordByCodeName / FindObjectRecordById results
