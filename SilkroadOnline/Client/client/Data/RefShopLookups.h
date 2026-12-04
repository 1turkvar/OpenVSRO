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
struct SEventZoneRecord;    // SEventZoneRecord.h
struct SStructNameRecord;   // SStructNameRecord.h

// --- CGlobalDataManager: client/CGlobalDataManager.h (the real class, ported from LoadData) ---

#include "client/CGlobalDataManager.h"
#include "client/Data/SObjectDefinition.h"   // FindObjectRecordByCodeName / FindObjectRecordById results
#include "client/Data/CItemData.h"           // SItemRecord (GetItemData results)
