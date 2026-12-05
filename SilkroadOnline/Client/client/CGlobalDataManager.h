#pragma once

// CGlobalDataManager.h: the client's reference-data store (GlobalDataManager.cpp,
// "D:\vss-od\Silkroad\Client\client\GlobalDataManager.cpp"). One static instance g_GlobalDataManager
// (0xEEDF08), built by the static initialiser 0xD75CE0 (Construct 0x959410, atexit 0xD7CC80).
// CGame::LoadGameData fills it from the Media.pk2 text tables through LoadData (one call per table,
// the data type selects the row reader and the container) and the index builders.
//
// RTTI .?AVCGlobalDataManager@@, vftable 0xDDF7A4 (1 slot: scalar deleting dtor 0x95A360, body
// Destroy 0x951B90). No base class. sizeof 0xB94 (Construct writes the last tree at +0xB88).
//
// Layout from Construct 0x959410 (container kind of every member: the tree / list / hash / vector
// constructors it calls), the inserts of LoadData 0x952890 (key / value types) and the releases of
// ReleaseAllData 0x94DC00 / Destroy 0x951B90 (value types: how each value is freed, which member
// destructors are shared). Values still typed void* are plain blocks freed with free whose filler is
// unported (+0x704, +0x764), or are not touched by any ported body (+0x608).

#include <windows.h>

#include "BSLib/PoolStl.h"                          // LMap / LMultiMap / LList / LVector / LHashMap / LSet
#include "gfx/gfxmainframe/StringSeparatorsW.h"     // STRING_SEPARATORS_W (embedded at +0x2C)
#include "client/SRecordFileLocation.h"
#include "client/SGhachaItemEntry.h"
#include "client/SMasterySlotTable.h"
#include "client/SObjectVariant.h"

class IFileManager;
class CStringProcessW;

// Records of the tables (pointers only here).
class CMasteryData;
class CWorldMap_MapInfo;
class CWorldMap_LocalInfo;
class CWorldMap_InstanceInfo;
class CWorldMap_DungeonMapInfo;
class CSkillGroupData;
class CItemData;
class CCharacterData;
class CTeleportBuilding;
class CTeleportData;
class CTeleportLink;
class CGameGuideData;
class CActionWndData;
class CShopData;
class CShopGroupData;
class CShopTabData;
class CShopItemData;
class CRefScrapOfPackageItemData;
class CRefPackageItemData;
class CRefPricePolicyOfItem;
class CRefShopdata;
class CRefShopTabGroupData;
class CRefShopTabData;
struct SRefShopTabData;                 // Data/CRefShopTabData.h
class CRefShopGroupData;
class CRefAccessPermissionOfShop;
class CRefTreatItemOfShop;
class CRefRewardPolicyToSellPackageItem;
class CRefRewardPolicyToBuyScrapItem;
class CRefRewardPolicyToSellScrapItem;
class CRefConditionToSellPackageItem;
class CRefConditionToBuyScrapItem;
class CRefConditionToSellScrapItem;
class CShopItemStockQuantity;
class CShopItemStockPeriod;
class CLevelData;
class CLevelGoldData;
class CNPCChatData;
class CNPCPosData;
class CMagicOptionData;
class CQuestData;
class CQuestRewardData;
class CDropGoldData;
class CMallItemMenuListData;
class CMessageTipData;
class CGhachaItemSetData;
class CGhachaNpcData;
class CStallNetworkData;
class CWorldMapGuideDataManager;
class CWorldMapGuideData;
class CEventGuideManagerCore;
class CSkillData;
struct SSiegeFortressRecord;
struct SSiegeItemForgeRecord;
struct SMagicOptGroupRecord;
struct SRentItemRecord;
struct SGhachaTreeCategory;
struct SItemOptAbilityRecord;
struct SItemOptLevelRecord;
struct SSiegeFortressReward;
struct SMagicOptionAssign;
struct SMagicOptionRecord;              // Data/MagicOptionData.h
struct SMallHotItem;
struct SSiegeBlessBuff;
struct SForceAddObject;
struct SOptionalTeleport;
struct SRefSetItemGroup;
struct SSetItemList;                    // client/SSetItemList.h
struct SCollectionBookTheme;
struct SCollectionBookItem;
struct SGroupWorldConfig;
struct SWorldMapGuideSection;
struct SFmnTidGroupMapRecord;
struct SGameWorldData;
struct SRefShopTabGroupData;                  // Data/CRefShopTabGroupData.h
struct SGameWorldConfigData;
struct SEventData;
struct SNpcCustomizationRecord;
struct SSkillRecord;                    // Data/CSkillData.h
struct SPlayerSkillLists;               // SPlayerSkillLists.h (the local player's skill window)
struct SEventZoneRecord;
struct SStructNameRecord;

// From RefShopLookups.h / Data (records of the finders).
struct SItemRecord;                     // Data/CItemData.h
struct SItemReferenceEntry;             // Data/CItemData.h
struct SObjectDefinition;
struct STeleportBuildingRecord;
struct SNPCChatRecord;                  // Data/NPCChatData.h
struct STypeID;

class CGlobalDataManager
{
public:
    // The data types of LoadData that keep their file open for on-demand rows (index into
    // m_mapRecordLocation): data type 5 characterdata, 1 skilldataenc, 2 itemdata.
    enum
    {
        RECORD_FILE_CHARACTER   = 0,
        RECORD_FILE_SKILL       = 1,
        RECORD_FILE_ITEM        = 2,
        RECORD_FILE_COUNT       = 3,
    };

    // refgachatreeforclientuidata.txt: category id -> category (ReadCategoryHierarchy 0x745100).
    typedef LMap<DWORD, SGhachaTreeCategory*>::Type GhachaTree;

    // 0x959410: the containers, the three name hashes, the separators, the event guide manager.
    CGlobalDataManager();
    // 0x951B90 (scalar deleting dtor 0x95A360, slot 0; atexit 0xD7CC80): ReleaseAllData, then the
    // containers.
    virtual ~CGlobalDataManager();                                          // slot 0

    // --- the data-table loading of CGame::LoadGameData (0x844CD0) ---
    // 0x952890 (27071 bytes): read the table pszPath of pFM as data type nDataType. nFileList 1:
    // every row names a file (in the table's folder) to read as the same type; 2: such a listed file
    // (skilldataenc rows are encrypted then). 0 / 2 resolve the linked object ids afterwards.
    BOOL                       LoadData(IFileManager* pFM, const char* pszPath, int nDataType, int nFileList);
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
    // 0x94DC00: free every table (CGame::ShutdownGame).
    void                       ReleaseAllData();
    // 0x927740 (index ClearWStringList5FC): free the force_addobject.txt rows (+0x5FC).
    void                       ClearForceAddObjects();
    // 0x93ADB0 (index AddOrUpdateEntryAt1892; packet 0x300C / 0x89A310): the shrine byShrine's union
    // kind and its two 4-number schedules in the map at +0x764 (an entry is created on first use).
    void                       SetShrineSchedule(BYTE byShrine, BYTE byUnionKind, const BYTE* abyEntranceTime,
                                                 const BYTE* abyPeriodStart);
    // 0x93AEF0 (index AddOrUpdateEntryByteAt1892; packet 0x300C): only the union kind of the shrine.
    void                       SetShrineUnionKind(BYTE byShrine, BYTE byUnionKind);
    // 0x93AFB0 (index ClearEntryMapAt1892): free the values of the map at +0x764.
    void                       ClearEntryMap764();

    // --- LoadData's row loaders and post passes ---
    // 0x945B60 / 0x946040: the skill indexes / the mastery skill slots (BuildSkillAndMasteryIndexes).
    void                       BuildSkillIndexes();
    void                       PopulateMasterySkillSlots();
    // 0x936E40: a skilldata row into a new CSkillData filed in the skill map; its ID.
    DWORD                      CreateAndRegisterSkillRecord(CStringProcessW* pLine);
    // 0x93EDD0 / 0x93EC90: an itemdata / characterdata row into the record maps; its ID.
    DWORD                      LoadItemRecord(CStringProcessW* pLine);
    DWORD                      LoadCharacterRecord(CStringProcessW* pLine);
    // 0x93EF10: read the row dwID of the kept file nRecordFile (RECORD_FILE_*) into its record map;
    // FALSE when the file has no such row.
    BOOL                       LoadRecordOnDemand(DWORD nRecordFile, DWORD dwID);
    // 0x93F2F0 / 0x93F370: the item / character record of dwRefObjId (read on demand); NULL if none.
    CItemData*                 FindItemDataOnDemand(DWORD dwRefObjId);
    CCharacterData*            FindCharacterDataOnDemand(DWORD dwRefObjId);
    // 0x93F980 / 0x93F3F0: the item / character record of the ANSI code name (on demand).
    CItemData*                 FindItemDataByNarrowName(const LString& strCodeName);
    CCharacterData*            FindCharacterDataByNarrowName(const LString& strCodeName);
    // 0x946300: the item record of the wide code name pszCodeName (on demand).
    CItemData*                 FindItemDataByWideName(LPCWSTR pszCodeName);
    // 0x945EE0: the mastery slot tables (after skillmasterydata.txt).
    void                       AllocateMasterySlotTables();
    // 0x93FB50: resolve the object ids the rows of nDataType link to.
    void                       ResolveLinkedObjectIds(int nDataType);
    // 0x94CCB0: one refabilitybyitemoptleveldata row (data type 65).
    void                       ParseObjectVariant(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators,
                                                  DWORD* pdwResult);
    // 0x946E80: dwRefObjId into the vector at +0x754 (maxtradescaledata.txt, data type 83).
    void                       AppendReferenceId(DWORD dwRefObjId);
    // 0x9417F0 (index name FindRecordByCodeName3): the MONSTER guide strName (hash +0x7A8); NULL.
    CWorldMapGuideData*        FindMonsterGuideByName(LWString strName);

    // --- ref-object finders by code name ---
    // 0x9461A0: the shared record of the character, item or teleport building strCodeName; NULL.
    SObjectDefinition*         FindObjectRecordByCodeName(const LWString& strCodeName);
    // 0x9463E0 / 0x9465C0 / 0x946930 (unported; the console's F2 / F3 / Ctrl+F2 completion): the
    // character / item-and-quest / skill records whose code name contains pszPattern into *pmapOut
    // (code name -> display line).
    void                       ListCharacterDataMatchingName(LMap<LWString, LWString>::Type* pmapOut, const wchar_t* pszPattern);
    void                       ListItemAndQuestDataMatchingName(LMap<LWString, LWString>::Type* pmapOut, const wchar_t* pszPattern);
    void                       ListSkillDataMatchingName(LMap<LWString, LWString>::Type* pmapOut, const wchar_t* pszPattern);
    // 0x945AE0: the character record strCodeName (ANSI key, on demand); NULL if none.
    CCharacterData*            FindCharacterDataByCodeName(const LWString& strCodeName);

    // --- code-name finders of the shop ref-data family (Data/CRef*.cpp): linear searches by the
    // record's code name; NULL when none ---
    CRefShopdata*              FindShopByName(const LWString& strCodeName);        // 0x926560 (map +0x35C)
    // 0x926670 (map +0x368; the folded GetData 0x985A30 reads the group's record).
    CRefShopTabGroupData*      FindShopTabGroupByName(const LWString& strCodeName);
    // 0x9260B0 (index FindReferenceByName; map +0x374): the record of the tab.
    SRefShopTabData*           FindShopTabByName(const LWString& strCodeName);
    CRefPackageItemData*       FindPackageByName(const LWString& strCodeName);     // 0x926880 (map +0x344)
    CRefShopGroupData*         FindShopGroupByName(const LWString& strCodeName);   // 0x926340 (map +0x38C)
    // --- the item option finders (CSOItem / CSOPackageItem) ---
    // 0x9380C0 (index FindMagicOptionByByteKey): the magic option dwId (map +0x458); NULL if none.
    CMagicOptionData*          FindMagicOption(DWORD dwId);                        // 0x9380C0
    // 0x938120 (index GetRecordById): the record of the magic option dwId. BUG(CL-1605): an unknown
    // id is dereferenced.
    SMagicOptionRecord*        GetMagicOptionRecord(DWORD dwId);                   // 0x938120
    // 0x926A20: the record of the magic option strName (a linear search of +0x458); NULL if none.
    SMagicOptionRecord*        FindMagicOptionByName(const LWString& strName);     // 0x926A20
    // 0x926B30: the magic option strName of level nLevel (a linear search of +0x458); NULL if none.
    SMagicOptionRecord*        FindMagicOptionByNameAndLevel(const LWString& strName, int nLevel); // 0x926B30
    // 0x926C50 (index FindMagicOptionById): the magic option whose Param1 is nParam1 (a linear search of
    // +0x458); NULL if none.
    SMagicOptionRecord*        FindMagicOptionByParam1(int nParam1);               // 0x926C50
    // 0x926CD0 (index FindRecordByBytePair): the magicoptionassign.txt row of the item kind byTID3 /
    // byTID4 (list +0x620); NULL if none.
    SMagicOptionAssign*        FindMagicOptionAssign(BYTE byTID3, BYTE byTID4);    // 0x926CD0
    // 0x937E60 (index FindShopData): the package dwPackageId (map +0x344); NULL if none.
    CRefPackageItemData*       FindPackageItem(DWORD dwPackageId);                 // 0x937E60
    // 0x941280 (index FindValueInDwordHashMap1756): the set dwSetId (hash +0x6DC); NULL if none.
    SRefSetItemGroup*          FindSetItemGroup(DWORD dwSetId);                    // 0x941280
    // 0x946D30 (index GetOrCreateEntryAt1796): the member list of the set key dwKey (hash +0x704); a
    // missing key gets a new list with every item slot 0.
    SSetItemList*              GetOrCreateSetItemList(DWORD dwKey);                // 0x946D30
    // 0x9412E0 (index CollectRecordsByKey): every refmagicoptgroup.txt row of dwGroupId (multimap
    // +0x72C) appended to *pOut.
    void                       CollectMagicOptGroups(DWORD dwGroupId, LList<SMagicOptGroupRecord*>::Type* pOut); // 0x9412E0
    // 0x938140: the quest record of questId (map +0x464), NULL on a miss.
    CQuestData*                FindQuest(DWORD dwQuestId);                         // 0x938140
    // 0x93B2D0 (index FindRecordAt2096): the quest reward record dwRewardId (map +0x830), NULL on a miss.
    CQuestRewardData*          FindQuestReward(DWORD dwRewardId);                  // 0x93B2D0
    // 0x93F5F0: the record of the item dwRefItemId (read on demand); asserts (GlobalDataManager.cpp
    // line 4935) and returns NULL when there is none.
    SItemRecord*               GetItemData(DWORD dwRefItemId);                     // 0x93F5F0

    // --- worldmapguidedata.txt finders (used by CWorldMapGuideData's readers) ---
    // 0x941710: a guide-manager record by name (index name "FindNamedRecordAt1924").
    CWorldMapGuideDataManager* FindNamedRecordAt1924(const LWString& strName);     // 0x941710
    // 0x9419B0: the guide text for a name (map +0x7D0); L"" on a miss. Fills and returns *pOut.
    LWString*                  GetNamedRecordText(LWString* pOut, const LWString& strName);  // 0x9419B0

    // --- ref-object finders by id (CCObjAnimation / CIGIDObject) ---
    // 0x93F710: the character, item or teleport-building record of dwRefObjId; NULL when none.
    SObjectDefinition*         FindObjectRecordById(DWORD dwRefObjId);             // 0x93F710
    // 0x93FA50 (index GetShopTabRecord): the record of the shop tab group dwId (map +0x368); NULL.
    SRefShopTabGroupData*      FindShopTabGroupData(DWORD dwId);                   // 0x93FA50
    // 0x8CB810 (inline accessor): the item records by ref id (+0x258).
    LMap<DWORD, CItemData*>::Type* GetItemDataMap();                               // 0x8CB810
    // 0x946380: the item id of the wide code name pszCodeName (0 when unknown).
    DWORD                      GetItemIdByWideName(LPCWSTR pszCodeName);           // 0x946380
    // 0x937F80: the teleport-building record of dwRefObjId (CITeleportGate::ReadSpawnData).
    STeleportBuildingRecord*   GetTeleportBuildingRecord(DWORD dwRefObjId);        // 0x937F80
    // 0x937FA0: the npcchat.txt row object of the NPC dwRefObjId (m_mapNPCChat); NULL if none.
    CNPCChatData*              FindNpcChatData(DWORD dwRefObjId);                  // 0x937FA0
    // 0x938000 (index GetMessageTipData): the npcchat.txt record of dwRefObjId (its message tip keys);
    // NULL if none.
    SNPCChatRecord*            GetMessageTipData(DWORD dwRefObjId);                // 0x938000
    // 0x93F670: the packed TypeID word of dwRefObjId's record.
    STypeID                    GetTIDFromObjectID(DWORD dwRefObjId);               // 0x93F670

    // --- the character / skill records by id (CGEffSoundBody's cue handlers) ---
    // 0x93F630: the character record of dwRefObjId (0x93F370 -> CCharacterData record, 0x971210).
    struct SCharacterRecord*   GetCharacterData(DWORD dwRefObjId);                 // 0x93F630
    // 0x93F5D0: the skill record of dwSkillId (FindSkillDataOnDemand -> CSkillData::GetRecord).
    struct SSkillRecord*       GetSkillData(DWORD dwSkillId);                      // 0x93F5D0
    // 0x93F250: the skill of dwSkillId, read on demand (a skill read now gets its related imbue
    // skill, ResolveRelatedSkill); NULL if none.
    CSkillData*                FindSkillDataOnDemand(DWORD dwSkillId);             // 0x93F250
    // 0x93F770 (index FindSkillInGroupByLevel): the skill of the line dwGroupId at level byLevel; NULL
    // if none.
    CSkillData*                FindSkillInGroupByLevel(DWORD dwGroupId, BYTE byLevel); // 0x93F770
    // 0x9376F0: the skill ids of the skill line dwGroupId (m_mapSkillIdsByGroup); NULL if none.
    LVector<DWORD>::Type*      FindSkillGroup(DWORD dwGroupId);                    // 0x9376F0
    // 0x9371F0 (index FindRecordAt1644): the itemoptability record of dwId (m_mapItemOptAbility);
    // NULL if none.
    SItemOptAbilityRecord*     FindItemOptAbility(DWORD dwId);                     // 0x9371F0
    // 0x937250 (index FindRecordAt1656): the option level record dwId (m_mapItemOptLevel); NULL if none.
    SItemOptLevelRecord*       FindItemOptLevel(DWORD dwId);                       // 0x937250
    // 0x9372F0 (index FindRecordAt1172): the item mall menu row wId (m_mapMallItemMenu); NULL if none.
    CMallItemMenuListData*     FindMallItemMenu(WORD wId);                         // 0x9372F0
    // 0x937D40 (index FindShopGroupData): the refshoptab row dwTabId (m_mapRefShopTab); NULL if none.
    CRefShopTabData*           FindRefShopTab(DWORD dwTabId);                      // 0x937D40
    // 0x93FA10 (index GetShopGroupRecord): FindRefShopTab's record part; NULL if none.
    SRefShopTabData*           GetRefShopTabRecord(DWORD dwTabId);                 // 0x93FA10
    // 0x937E00: the leveldata.txt row object of byLevel (m_mapLevel); NULL if none.
    CLevelData*                FindLevelData(BYTE byLevel);                        // 0x937E00
    // 0x937F20: FindLevelData(byLevel)->GetData().
    struct SLevelRecord*       GetLevelData(BYTE byLevel);                         // 0x937F20
    // 0x9372B0 (index HasEntryAt1668): dwSkillId is a skill of an item option level
    // (m_setItemOptSkill).
    bool                       IsItemOptSkill(DWORD dwSkillId);                    // 0x9372B0
    // 0x925B00: the imbue skill whose imbue value is nearest to pSkill's (the "T" / "H" SKILL
    // skills only) into its record's dwIdleEffectId.
    void                       ResolveRelatedSkill(CSkillData* pSkill);            // 0x925B00
    // 0x937010 (index name FindMasteryRecordByByteKey): the mastery dwMasteryId; NULL if none.
    CMasteryData*              FindMasteryData(DWORD dwMasteryId);                 // 0x937010
    // 0x936F90 (index GetSkillByGroupAndIndex): the skill group nRow of the mastery wMasteryId
    // (m_mapSkillGroups; the row is range-checked); NULL without the mastery.
    CSkillGroupData*           FindSkillGroupData(WORD wMasteryId, DWORD nRow);    // 0x936F90
    // 0x937690 (index GetRecordByGroupAndIndex): FindSkillGroupData(...)->GetData() (no NULL check).
    struct SSkillGroupRecord*  GetSkillGroupRecord(WORD wMasteryId, DWORD nRow);   // 0x937690
    // 0x9376B0 (index GetMasteryRecord): FindMasteryData(dwMasteryId)->GetData() (no NULL check).
    struct SMasteryRecord*     GetMasteryRecord(DWORD dwMasteryId);                // 0x9376B0
    // 0x8D83A0 (index FindEntryById, free): the skill-window slot table of dwMasteryId; NULL.
    SMasterySlotTable*         FindMasterySlotTable(DWORD dwMasteryId);            // 0x8D83A0

    // --- the skill links of the local player (CICPlayer::ReadSpawnData) ---
    // 0x9512E0: clear the level links of the skills of the player's masteries, then rebuild the
    // level links and the chains.
    void                       RebuildSkillLinks(struct SPlayerSkillLists* pLists); // 0x9512E0
    // 0x9509B0: the previous / next level links of every learnable skill (the required skills of
    // ReqLearn_Skill*, then the line one level lower).
    void                       BuildSkillLevelLinks();                             // 0x9509B0
    // BuildSkillLevelLinks' local index of the learnable skills: group ID -> (skill ID -> skill).
    typedef LMap<DWORD, CSkillData*>::Type          SkillsById;
    typedef LMap<DWORD, SkillsById*>::Type          SkillLines;
    // 0x937850 (index LinkAdjacentSkillLevels, free; thiscall on the manager): link pSkill with
    // the skills of its line one level lower.
    void                       LinkAdjacentSkillLevels(SkillLines* pLines, CSkillData* pSkill); // 0x937850
    // 0x93F540: the chain ids (dwChainRootID / dwChainPrevID) of every skill chain.
    void                       BuildSkillChains();                                 // 0x93F540
    // 0x9374A0: walk the chain from dwNextId: every skill gets dwRootId and the previous skill's ID.
    void                       PropagateSkillChainIds(DWORD dwRootId, DWORD dwPrevId, DWORD dwNextId); // 0x9374A0

    // --- the item references set after the loading (CICPlayer::ReadSpawnData) ---
    // 0x941140 (index name AssignItemGroupIds): every special item's record gets its reference list
    // (BuildSpecialItemIndex, +0x638).
    void                       AttachSpecialItemReferences();                      // 0x941140
    // 0x9413F0 (index name AssignShopIdsToItems): every item sold by a special NPC's shops gets the
    // NPC's ID.
    void                       AssignShopNpcIdsToItems();                          // 0x9413F0
    // 0x926240 (index name FindRecordByField24): the shop group of the NPC dwNpcId; NULL if none.
    CRefShopGroupData*         FindShopGroupByNpcId(DWORD dwNpcId);                // 0x926240
    // --- the NPC talk panel's lookups (CIF_NPCTalk) ---
    // 0x926990 (index FindRecordIdByField20): the teleport whose gate / NPC object is dwRefObjId (a
    // linear search of +0x41C); 0 when none.
    DWORD                      FindTeleportIdByObjectId(DWORD dwRefObjId);         // 0x926990
    // 0x926D50 (index FindRecordByNameMap464): the quest of the code name strCodeName (a linear
    // search of +0x464); NULL when none.
    CQuestData*                FindQuestByCodeName(LWString strCodeName);          // 0x926D50
    // 0x9271E0 (index FindMapCategoryByLocalName): the siege fortress whose strText20 is strName (a
    // linear search of +0x548); NULL when none.
    SSiegeFortressRecord*      FindSiegeFortressByText20(LWString strName);        // 0x9271E0

    // --- siege fortresses ---
    // 0x8CB9E0 (inline): the fortress records (+0x548).
    LMap<DWORD, SSiegeFortressRecord*>::Type* GetSiegeFortressMap() { return &m_mapSiegeFortress; } // 0x8CB9E0
    // 0x90B070 (index lib): the owner guilds of the fortresses are forgotten (packet 0x385F kind 0).
    void                       ClearFortressGuildNames();                          // 0x90B070
    // 0x9274C0 (index name GetMapCategoryNameById): the display name of the fortress dwFortressId;
    // L"" when unknown.
    LWString                   GetSiegeFortressName(DWORD dwFortressId);           // 0x9274C0
    // 0x9399B0 (index GetMapEntryNameByKey): the code name of the game world wWorldId (map +0x590);
    // L"" when unknown.
    LWString                   GetGameWorldCodeName(WORD wWorldId);                // 0x9399B0
    // 0x939A60 (index name GetFlagBit0At1460): bit 0 of the fortress state (a fortress war is on).
    BYTE                       IsFortressWarActive(DWORD dwFortressId);            // 0x939A60
    // 0x939CF0 (index lib): the value of dwKey in m_map5F0 becomes dwValue (added when missing).
    void                       SetMap5F0Value(DWORD dwKey, DWORD dwValue);         // 0x939CF0
    // 0x939D70 (index lib): every value of m_map5E4 and m_map5F0 becomes 0 (the fortress war ended).
    void                       ResetMap5E4And5F0Values();                          // 0x939D70
    // 0x939E20 (index lib): the state bits byFlag of every fortress are set (bSet) or toggled.
    void                       SetFortressStateFlag(BYTE byFlag, BOOL bSet);       // 0x939E20
    // 0x939EA0 (index lib): the owner guild of the fortress dwFortressId (asserts that it is known).
    void                       SetFortressGuildName(DWORD dwFortressId, LWString strGuildName); // 0x939EA0
    // 0x939F70 (index name GetWStringAt1448): the owner guild of the fortress; L"" when none.
    LWString                   GetFortressGuildName(DWORD dwFortressId);           // 0x939F70
    // 0x93A010 / 0x93A130 (index lib): the text of dwFortressId in m_mapB70 / m_mapStringById
    // (added when missing).
    void                       SetMapB70Text(DWORD dwFortressId, LWString strText);    // 0x93A010
    void                       SetStringById(DWORD dwFortressId, LWString strText);    // 0x93A130
    // 0x93A390 (index FindRecordPtrAt2952): the bless buffs of the fortress dwFortressId (map +0xB88);
    // NULL if none.
    LVector<SSiegeBlessBuff*>::Type* FindSiegeBlessBuffs(DWORD dwFortressId);      // 0x93A390
    // 0x93A3F0 (index GetMapEntryByKey): the game world wWorldId (map +0x590); NULL if none.
    SGameWorldData*            FindGameWorldData(WORD wWorldId);                   // 0x93A3F0
    // 0x93A550 (index FindRecordAt1508): the value of dwKey in m_map5E4; 0 if none.
    DWORD                      GetMap5E4Value(DWORD dwKey);                        // 0x93A550
    // 0x93A5B0 (index FindRecordAt1520): the value of dwKey in m_map5F0; 0 if none.
    DWORD                      GetMap5F0Value(DWORD dwKey);                        // 0x93A5B0
    // 0x93A610 (index name FindKeyByWStringAt1448): the fortress owned by the guild strGuildName; 0.
    DWORD                      FindFortressIdByGuildName(LWString strGuildName);   // 0x93A610
    // 0x940CD0 (index lib): the fortress dwFortressId of the fortress list (packet 0x385F kind 0): its
    // owner guild, state, the two map values and the two texts.
    void                       SetFortressInfo(DWORD dwFortressId, LWString strGuildName, BYTE byState,
                                               DWORD dw5E4Value, DWORD dw5F0Value, LWString strB70Text,
                                               LWString strB7CText);                // 0x940CD0

    // --- misc lookups ---
    // 0x941000 (index name GetLocalizedStringVariant): title nIndex of the Hwan level byHwanLevel
    // (hwanleveldata.txt); L"" when unknown.
    LWString                   GetHwanTitle(BYTE byHwanLevel, BYTE nIndex);        // 0x941000
    // 0x938A70 (index name FindMapEntryTextByNames): the STRING value strValueCodeName of the
    // config group of the game world wWorldId; L"" when unknown.
    LWString                   GetGameWorldConfigString(WORD wWorldId, LWString strValueCodeName); // 0x938A70
    // 0x93F460 (index name FindRecordByCodeName): the event_npc_look.txt row of strCodeName; NULL.
    SNpcCustomizationRecord*   FindNpcCustomization(LWString strCodeName);         // 0x93F460
    // 0x8CBB20 (index Notify, free): forward (nKind, nParam) to the event guide manager (slot 1); 0
    // without a manager (the console's "EventGuideTest").
    int                        NotifyEventGuide(int nKind, int nParam);            // 0x8CBB20
    // 0x8CBC00 (index GetControllerFlags, free): the already-shown guide bits; 0 without a manager.
    ULONGLONG                  GetShownGuideMask();                                // 0x8CBC00
    // 0x8CBC20 (index SetControllerFlags, free): the already-shown guide bits of the event guide
    // manager (the character's login data).
    void                       SetShownGuideMask(ULONGLONG qwMask);                // 0x8CBC20
    // 0x8CBA60 (index NotifyKind4, free): ask the event guide manager for the guide of the item
    // dwRefItemId (category 4); 0 without a manager.
    int                        RequestItemGuide(DWORD dwRefItemId);                // 0x8CBA60
    // 0x8CBAC0 (index NotifyKind8, free): ask the event guide manager for the guide of the opened
    // window dwWndId (category 8); 0 without a manager.
    int                        RequestWindowGuide(DWORD dwWndId);                  // 0x8CBAC0
    // 0x8CBBC0 (index NotifyKind9Sub5, free): ask the event guide manager for the stall guide (category
    // 9, entry 5); 0 without a manager.
    int                        RequestStallGuide();                                // 0x8CBBC0

    // --- event zones / structures ---
    // 0x8CBA10 (inline): the structures of the event zones (+0x584).
    LMap<BYTE, SStructNameRecord*>::Type* GetStructureMap() { return &m_mapStructure; } // 0x8CBA10
    // 0x9383E0 (index name FindRecordAt1364): the event zone byZoneId (map +0x554); NULL if none.
    SEventZoneRecord*          FindEventZone(BYTE byZoneId);                       // 0x9383E0
    // 0x9384C0 (index FindRecordAt1436): the item forge of the siege fortress byFortressId (map +0x59C);
    // NULL if none.
    SSiegeItemForgeRecord*     FindSiegeItemForge(BYTE byFortressId);              // 0x9384C0
    // 0x938A10 (index name FindRecordAt1412): the structure of the event zone byZoneId (map +0x584);
    // NULL if none.
    SStructNameRecord*         FindStructure(BYTE byZoneId);                       // 0x938A10
    // 0x9373B0 / 0x937410: the group-world config record of dwId (map +0x854) / add one.
    // 0x9370D0 / 0x937130 / 0x937190 (index FindRecordAt1052 / 1064 / 1076): the teleport (map
    // +0x41C), the teleport link (+0x428), the teleport building (+0x434) of dwId; NULL if none.
    CTeleportData*             FindTeleportData(DWORD dwId);                       // 0x9370D0
    CTeleportLink*             FindTeleportLink(DWORD dwId);                       // 0x937130
    CTeleportBuilding*         FindTeleportBuilding(DWORD dwId);                   // 0x937190
    SGroupWorldConfig*         FindRecordAt2132(DWORD dwId);                       // 0x9373B0
    void                       InsertRecordAt2132(DWORD dwId, SGroupWorldConfig* pRecord); // 0x937410
    // 0x927350: the id of the map category (siege fortress) named strCodeName.
    DWORD                      FindMapCategoryIdByName(LWString strCodeName);      // 0x927350
    // 0x926EC0: the quest id of the code name strCodeName (a linear search of +0x464; 0 when
    // unknown).
    DWORD                      FindRecordIdByName(LWString strCodeName);           // 0x926EC0

    // --- unity servers (event\unity_server.txt, read by CPSTitle::LoadServerList) ---
    // 0x8CB920: the server-name map at +0x4E4.
    LMap<WORD, LWString>::Type* GetUnityServerMap();                               // 0x8CB920
    // 0x940400 (index lib:stl): the map's entry of wServerId = strName.
    void                       AddUnityServer(WORD wServerId, LWString strName);   // 0x940400

public:
    LMap<DWORD, SRecordFileLocation>::Type          m_mapRecordLocation[RECORD_FILE_COUNT]; // +004 row -> file place
    IFileManager*                                   m_pSeekIFileMgr;            // +028 the manager of the kept files
    STRING_SEPARATORS_W                             m_separators;               // +02C 0, '\t', '\r'
    LHashMap<LString, DWORD>::Type*                 m_pCharacterIdByName;       // +160 ANSI code name -> id
    LHashMap<LWString, CTeleportBuilding*>::Type*   m_pTeleportBuildingByName;  // +164
    LHashMap<LString, DWORD>::Type*                 m_pItemIdByName;            // +168 ANSI code name -> id
    LMap<DWORD, CSkillData*>::Type                  m_mapSkill;                 // +16C skilldataenc.txt (by ID)
    LMap<DWORD, LVector<DWORD>::Type*>::Type        m_mapSkillIdsByGroup;       // +178 group ID -> skill IDs (BuildSkillIndexes)
    LMap<WORD, LVector<CSkillGroupData*>::Type*>::Type m_mapSkillGroups;       // +184 skillgroup.txt
    LMap<DWORD, LVector<DWORD>::Type*>::Type        m_mapSkillIdsByMastery;     // +190 mastery ID -> skill IDs (BuildSkillIndexes)
    // The imbue skills by the first value of their imbue parameter (BuildSkillIndexes; destructor
    // 0x450530): imbue value -> skill ID. ResolveRelatedSkill picks the nearest value.
    LMap<DWORD, DWORD>::Type                        m_mapColdImbueSkills;       // +19C COLD_GIGONGTA skills
    LMap<DWORD, DWORD>::Type                        m_mapFireImbueSkills;       // +1A8 FIRE_GIGONGTA skills
    LMap<DWORD, DWORD>::Type                        m_mapLightningImbueSkills;  // +1B4 LIGHTNING_GIGONGTA skills
    LMap<DWORD, CMasteryData*>::Type                m_mapMastery;               // +1C0 skillmasterydata.txt
    LMap<DWORD, CWorldMap_MapInfo*>::Type           m_mapWorldMapInfo;          // +1CC worldmap_mapinfo WLocalmap
    LMap<DWORD, CWorldMap_LocalInfo*>::Type         m_mapWorldMapLocalInfo;     // +1D8 worldmap_localinfo.txt
    LMap<DWORD, CWorldMap_InstanceInfo*>::Type      m_mapWorldMapInstanceInfo;  // +1E4 worldmap_instanceinfo.txt
    LMap<DWORD, SSiegeFortressReward*>::Type        m_mapSiegeFortressReward;   // +1F0 siegefortressreward.txt by fortress ID (never freed)
    LHashMap<LWString, DWORD>::Type                 m_hashSiegeFortressRewardId; // +1FC its names -> id
    LMap<DWORD, CWorldMap_DungeonMapInfo*>::Type    m_mapWorldMapDungeonInfo;   // +224 worldmap_mapinfo Dungeonmap
    LHashMap<LWString, WORD>::Type                  m_hashEventWord;            // +230 eventword.txt
    LMap<DWORD, CItemData*>::Type                   m_dsItemMap;                // +258 (original name, assert)
    LMap<DWORD, CCharacterData*>::Type              m_dsCharacterMap;           // +264 (original name, assert)
    LMap<DWORD, CGameGuideData*>::Type              m_mapGameGuide;             // +270 gameguidedata.txt
    LList<CGameGuideData*>::Type                    m_listGameGuide;            // +27C the same in file order
    LList<DWORD>::Type                              m_listUsableResObj;         // +288 usableresobjiddata.txt (country 0)
    LVector<DWORD>::Type                            m_vecUsableCharacterObj;    // +294 its character ids
    LMap<DWORD, DWORD>::Type                        m_map2A4;                   // +2A4 (destructor 0x450530 of the <DWORD, DWORD> maps)
    LList<DWORD>::Type                              m_listUsableResObjEurope;   // +2B0 (country 1)
    LVector<DWORD>::Type                            m_vecUsableCharacterObjEurope; // +2BC
    LMap<DWORD, CActionWndData*>::Type              m_mapActionWnd;             // +2CC actionwnddata.txt
    LMap<DWORD, LList<DWORD>::Type*>::Type          m_mapIdLists[4];            // +2D8 data types 10..13 (12 erasableskill, 13 erasablemastery)
    LMap<DWORD, CShopData*>::Type                   m_mapShopData;              // +308
    LMap<DWORD, CShopGroupData*>::Type              m_mapShopGroupData;         // +314
    LMap<DWORD, CShopTabData*>::Type                m_mapShopTabData;           // +320
    LMap<DWORD, LList<CShopItemData*>::Type*>::Type m_mapShopItems;             // +32C shopitemdata.txt by tab
    LMap<DWORD, CRefScrapOfPackageItemData*>::Type  m_mapScrapOfPackageItem;    // +338 refscrapofpackageitem.txt
    LMap<DWORD, CRefPackageItemData*>::Type         m_mapPackageItem;           // +344 refpackageitem.txt
    LMap<DWORD, CRefPricePolicyOfItem*>::Type       m_mapPricePolicyOfItem;     // +350 refpricepolicyofitem.txt
    LMap<DWORD, CRefShopdata*>::Type                m_mapRefShop;               // +35C refshop.txt
    LMap<DWORD, CRefShopTabGroupData*>::Type        m_mapRefShopTabGroup;       // +368 refshoptabgroup.txt
    LMap<DWORD, CRefShopTabData*>::Type             m_mapRefShopTab;            // +374 refshoptab.txt
    LMap<DWORD, CRefShopGroupData*>::Type           m_mapRefShopGroup;          // +380 refshopgroup.txt
    LMap<LWString, CRefShopGroupData*>::Type        m_mapRefShopGroupByName;    // +38C
    LMap<DWORD, CRefAccessPermissionOfShop*>::Type  m_mapAccessPermissionOfShop; // +398
    LMap<DWORD, CRefTreatItemOfShop*>::Type         m_mapTreatItemOfShop;       // +3A4
    LMap<DWORD, CRefRewardPolicyToSellPackageItem*>::Type m_mapRewardPolicyToSellPackageItem; // +3B0
    LMap<DWORD, CRefRewardPolicyToBuyScrapItem*>::Type    m_mapRewardPolicyToBuyScrapItem;    // +3BC
    LMap<DWORD, CRefRewardPolicyToSellScrapItem*>::Type   m_mapRewardPolicyToSellScrapItem;   // +3C8
    LMap<DWORD, CRefConditionToSellPackageItem*>::Type    m_mapConditionToSellPackageItem;    // +3D4
    LMap<DWORD, CRefConditionToBuyScrapItem*>::Type       m_mapConditionToBuyScrapItem;       // +3E0
    LMap<DWORD, CRefConditionToSellScrapItem*>::Type      m_mapConditionToSellScrapItem;      // +3EC
    LSet<WORD>::Type                                m_setStockQuantityKey;      // +3F8 shopitemstockquantity.txt keys
    LMap<WORD, CShopItemStockQuantity*>::Type       m_mapStockQuantity;         // +404
    LMap<BYTE, CLevelData*>::Type                   m_mapLevel;                 // +410 leveldata.txt
    LMap<DWORD, CTeleportData*>::Type               m_mapTeleport;              // +41C teleportdata.txt
    LMap<DWORD, CTeleportLink*>::Type               m_mapTeleportLink;          // +428 teleportlink.txt (by row)
    LMap<DWORD, CTeleportBuilding*>::Type           m_mapTeleportBuilding;      // +434 teleportbuilding.txt
    LMap<DWORD, CNPCChatData*>::Type                m_mapNPCChat;               // +440 npcchat.txt (by owner id)
    LMap<DWORD, CMessageTipData*>::Type             m_mapMessageTip;            // +44C messagetipdata.txt
    LMap<DWORD, CMagicOptionData*>::Type            m_mapMagicOption;           // +458 magicoption.txt
    LMap<DWORD, CQuestData*>::Type                  m_mapQuest;                 // +464 questdata.txt
    LMap<DWORD, LMap<DWORD, DWORD>::Type*>::Type    m_mapLinkedIdCounts;        // +470 data type 27
    LMap<BYTE, CDropGoldData*>::Type                m_mapDropGold;              // +47C dg.txt
    LMap<DWORD, CNPCPosData*>::Type                 m_mapNPCPos;                // +488 npcpos.txt
    LMap<WORD, CMallItemMenuListData*>::Type        m_mapMallItemMenu;          // +494 ITEMMALL_MENU_LIST
    LMap<DWORD, CShopItemStockPeriod*>::Type        m_mapStockPeriod;           // +4A0 refshopitemstockperiod.txt
    LMap<WORD, SMallHotItem*>::Type                 m_mapMallHotItem;           // +4AC ITEMMALL_HOTITEM_LIST
    LHashMap<LWString, SRentItemRecord*>::Type      m_hashRentItem;             // +4B8 refrentitem.txt
    SMasterySlotTable*                              m_pMasterySlotTables;       // +4E0 new[] one per mastery (AllocateMasterySlotTables)
    LMap<WORD, LWString>::Type                      m_mapUnityServer;           // +4E4 event\unity_server.txt
    LMap<WORD, LWString>::Type                      m_map4F0;                   // +4F0 (the destructor of +4E4)
    LMultiMap<BYTE, CGhachaItemSetData*>::Type      m_mapGhachaItemSet;         // +4FC gachaitemset.txt
    LMap<DWORD, CGhachaNpcData*>::Type              m_mapGhachaNpc;             // +508 gachanpcmap.txt
    LMap<DWORD, LList<SGhachaItemEntry>::Type>::Type m_mapGhachaNpcItems;      // +514 npc -> its gacha's item sets
    GhachaTree*                                     m_pGhachaTree;              // +520 refgachatreeforclientuidata.txt
    LMap<BYTE, CLevelGoldData*>::Type               m_mapLevelGold;             // +524 levelgold.txt
    LMap<LWString, CStallNetworkData*>::Type        m_mapFmnCategoryTree;       // +530 fmncategorytreedata.txt
    LMap<WORD, SFmnTidGroupMapRecord*>::Type        m_mapFmnTidGroup;           // +53C fmntidgroupmapdata.txt
    LMap<DWORD, SSiegeFortressRecord*>::Type        m_mapSiegeFortress;         // +548 siegefortress.txt
    LMap<BYTE, SEventZoneRecord*>::Type             m_mapEventZone;             // +554 eventzonedata.txt
    LMultiMap<LWString, SEventZoneRecord*>::Type    m_mapEventZoneByName;       // +560
    LMultiMap<LWString, SEventZoneRecord*>::Type    m_mapBarricadeByName;       // +56C BARRICADE zones
    LMultiMap<LWString, SEventZoneRecord*>::Type    m_mapHeadquartersByName;    // +578 HEADQUARTERS zones
    LMap<BYTE, SStructNameRecord*>::Type            m_mapStructure;             // +584 one per event zone
    LMap<WORD, SGameWorldData*>::Type               m_mapGameWorld;             // +590 gameworlddata.txt
    LMap<DWORD, SSiegeItemForgeRecord*>::Type       m_mapSiegeItemForge;        // +59C siegefortressitemforge.txt
    // The siege state of the fortresses by fortress ID (filled outside the loaders): the name of
    // the owner guild, and the state flags (bit 0: a fortress war is on).
    LMap<DWORD, LWString>::Type                     m_mapFortressGuildName;     // +5A8 (constructor 0x556890 of +B70 / +B7C)
    LMap<DWORD, BYTE>::Type                         m_mapFortressState;         // +5B4 (destructor 0x94C550 of +5C0)
    LMap<DWORD, BYTE>::Type                         m_mapBattleRank;            // +5C0 siegefortressbattlerank.txt
    LMap<BYTE, LString>::Type                       m_mapBattleRankName;        // +5CC
    LMap<DWORD, DWORD>::Type                        m_mapStructUpgrade;         // +5D8 siegestructupgradedata.txt
    LMap<DWORD, DWORD>::Type                        m_map5E4;                   // +5E4
    LMap<DWORD, DWORD>::Type                        m_map5F0;                   // +5F0
    LList<SForceAddObject*>::Type                   m_listForceAddObject;       // +5FC force_addobject.txt
    LList<void*>::Type                              m_list608;                  // +608
    LMap<DWORD, SObjectVariant>::Type               m_mapObjectVariant;         // +614 data type 65 (ParseObjectVariant)
    LList<SMagicOptionAssign*>::Type                m_listMagicOptionAssign;    // +620 magicoptionassign.txt (never freed)
    LMap<BYTE, LVector<LWString>::Type>::Type       m_mapHwanLevel;             // +62C hwanleveldata.txt
    LMap<DWORD, LVector<SItemReferenceEntry>::Type*>::Type m_mapSpecialItemRefs; // +638 BuildSpecialItemIndex
    LHashMap<LWString, SNpcCustomizationRecord*>::Type m_hashNpcCustomization; // +644 event_npc_look.txt
    LMap<DWORD, SItemOptAbilityRecord*>::Type       m_mapItemOptAbility;        // +66C data type 74 (0x8CC record)
    LMap<DWORD, SItemOptLevelRecord*>::Type         m_mapItemOptLevel;          // +678 data types 74..76 (0x3C record)
    LSet<DWORD>::Type                               m_setItemOptSkill;          // +684 refskillbyitemoptleveldata ids
    LMap<DWORD, SOptionalTeleport*>::Type           m_mapOptionalTeleport;      // +690 refoptionalteleport.txt
    LMap<DWORD, LVector<DWORD>::Type>::Type         m_mapOptionalTeleportByRegion; // +69C region -> teleport ids
    LMap<WORD, LWString>::Type                      m_mapItemGroupingByTID;     // +6A8 item_grouping.txt GROUPING_TID
    LHashMap<LWString, LWString>::Type              m_hashItemGroupingByName;   // +6B4 GROUPING_CODENAME
    LHashMap<DWORD, SRefSetItemGroup*>::Type        m_hashSetItemGroup;         // +6DC refsetitemgroup.txt
    LHashMap<DWORD, SSetItemList*>::Type            m_hashSetItemList;          // +704 set key -> member items (freed with free)
    LMultiMap<DWORD, SMagicOptGroupRecord*>::Type   m_mapMagicOptGroup;         // +72C refmagicoptgroup.txt
    LVector<DWORD*>::Type                           m_vecSpecialNpc;            // +738 specialnpcdata.txt
    LSet<DWORD>::Type                               m_setSpecialNpc;            // +748
    LVector<DWORD>::Type                            m_vecMaxTradeScale;         // +754 maxtradescaledata.txt
    LMap<DWORD, void*>::Type                        m_map764;                   // +764 values freed with free (ClearEntryMap764)
    LVector<SGameWorldConfigData*>::Type            m_vecGameWorldConfig;       // +770 gameworldconfigdata.txt
    LHashMap<LWString, CWorldMapGuideDataManager*>::Type m_hashGuideManager;    // +780 MAP_MANAGER
    LHashMap<LWString, CWorldMapGuideData*>::Type   m_hashMonsterGuide;         // +7A8 MONSTER
    LHashMap<LWString, CWorldMapGuideData*>::Type   m_hashAreaGuide;            // +7D0 AREA
    LVector<SWorldMapGuideSection*>::Type           m_vecGuideSections;         // +7F8
    LHashMap<LWString, LVector<CWorldMapGuideData*>::Type*>::Type m_hashQuestGuides; // +808 QUEST
    LMap<DWORD, CQuestRewardData*>::Type            m_mapQuestReward;           // +830 refqusetreward / refeventreward
    LMap<DWORD, SCollectionBookTheme*>::Type        m_mapCollectionBookTheme;   // +83C collectionbook_theme.txt
    LMap<DWORD, SCollectionBookItem*>::Type         m_mapCollectionBookItem;    // +848 collectionbook_item.txt
    LMap<DWORD, SGroupWorldConfig*>::Type           m_mapGroupWorldConfig;      // +854 groupworld_config_forclient.txt
    BYTE                                            m_abSilkData[0x300];        // +860 silk.dat (LoadBinaryData)
    LMap<DWORD, SEventData*>::Type                  m_mapEventData;             // +B60 eventdata.txt
    CEventGuideManagerCore*                         m_pEventGuideManager;       // +B6C (a CEventGuideManager, 0x28)
    LMap<DWORD, LWString>::Type                     m_mapB70;                   // +B70 (node 0x30, as +B7C)
    LMap<DWORD, LWString>::Type                     m_mapStringById;            // +B7C
    LMap<DWORD, LVector<SSiegeBlessBuff*>::Type>::Type m_mapSiegeBlessBuff;     // +B88 refsiegeblessbuff.txt

    // 0xEEDF00 / 0xEEDF04: the row buffer of LoadRecordOnDemand (grown, never shrunk) and its size in
    // characters.
    static wchar_t*                                 s_pszRecordBuffer;
    static DWORD                                    s_nRecordBufferChars;
};

C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapRecordLocation)  == 0x004);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_pSeekIFileMgr)      == 0x028);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_separators)         == 0x02C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_pCharacterIdByName) == 0x160);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapSkill)           == 0x16C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapSkillIdsByMastery) == 0x190);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapSkillGroups)     == 0x184);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapMastery)         == 0x1C0);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashSiegeFortressRewardId) == 0x1FC);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapWorldMapDungeonInfo) == 0x224);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashEventWord)      == 0x230);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_dsItemMap)          == 0x258);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_listGameGuide)      == 0x27C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_vecUsableCharacterObj) == 0x294);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_vecUsableCharacterObjEurope) == 0x2BC);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapActionWnd)       == 0x2CC);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapIdLists)         == 0x2D8);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapShopData)        == 0x308);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapPackageItem)     == 0x344);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapRefShop)         == 0x35C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapRefShopTabGroup) == 0x368);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapRefShopGroupByName) == 0x38C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_setStockQuantityKey) == 0x3F8);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapLevel)           == 0x410);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapNPCChat)         == 0x440);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapMagicOption)     == 0x458);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapQuest)           == 0x464);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapMallHotItem)     == 0x4AC);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashRentItem)       == 0x4B8);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_pMasterySlotTables) == 0x4E0);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_map4F0)             == 0x4F0);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapUnityServer)     == 0x4E4);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapGhachaItemSet)   == 0x4FC);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_pGhachaTree)        == 0x520);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapFmnTidGroup)     == 0x53C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapEventZone)       == 0x554);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapStructure)       == 0x584);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapGameWorld)       == 0x590);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapColdImbueSkills) == 0x19C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapLightningImbueSkills) == 0x1B4);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapFortressGuildName) == 0x5A8);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapFortressState)   == 0x5B4);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapBattleRankName)  == 0x5CC);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapStructUpgrade)   == 0x5D8);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_listForceAddObject) == 0x5FC);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_listMagicOptionAssign) == 0x620);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapHwanLevel)       == 0x62C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashNpcCustomization) == 0x644);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapItemOptAbility)  == 0x66C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_setItemOptSkill)    == 0x684);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapItemGroupingByTID) == 0x6A8);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashItemGroupingByName) == 0x6B4);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashSetItemGroup)   == 0x6DC);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapMagicOptGroup)   == 0x72C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_vecSpecialNpc)      == 0x738);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_setSpecialNpc)      == 0x748);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_vecMaxTradeScale)   == 0x754);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_map764)             == 0x764);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_vecGameWorldConfig) == 0x770);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashGuideManager)   == 0x780);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashMonsterGuide)   == 0x7A8);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashAreaGuide)      == 0x7D0);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_vecGuideSections)   == 0x7F8);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_hashQuestGuides)    == 0x808);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapQuestReward)     == 0x830);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapGroupWorldConfig) == 0x854);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_abSilkData)         == 0x860);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapEventData)       == 0xB60);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_pEventGuideManager) == 0xB6C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapB70)             == 0xB70);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapStringById)      == 0xB7C);
C_ASSERT(FIELD_OFFSET(CGlobalDataManager, m_mapSiegeBlessBuff)  == 0xB88);
C_ASSERT(sizeof(CGlobalDataManager) == 0xB94);

extern CGlobalDataManager g_GlobalDataManager;   // 0xEEDF08
