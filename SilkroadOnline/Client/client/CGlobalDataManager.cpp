#include "client/CGlobalDataManager.h"

#include <stdlib.h>     // _wtol, free
#include <string.h>     // strlen, _strlwr_s
#include <wchar.h>      // wcscmp, wcslen
#include <new>          // ::operator new

#include "BSLib/BSDebug.h"                            // BSAssertDialog
#include "GFXFileManager/FileManager.h"               // IFileManager (Open 11 / Close 17 / Read 18 / GetFileSize 35)
#include "gfx/gfxmainframe/StringLineReaderW.h"       // CStringLineReaderW
#include "gfx/gfxmainframe/StringProcessW.h"          // CStringProcessW
#include "gfx/gfxmainframe/StringSeparatorsW.h"       // STRING_SEPARATORS_W
#include "BSLib/Util/StringCheck.h"                   // CStringLineReader, CStringProcess, STRING_SEPARATORS
#include "client/StringConvert.h"                     // WideToLString
#include "client/TypeID.h"                            // STypeID
#include "client/Data/RefShopLookups.h"               // the unported shop records' views (AddTabGroup, AddItem ...)
#include "client/Data/SObjectDefinition.h"
#include "client/Data/CCharacterData.h"
#include "client/Data/CItemData.h"
#include "client/Data/CTeleportBuilding.h"
#include "client/Data/MasteryData.h"
#include "client/Data/GameGuideData.h"
#include "client/Data/LevelData.h"
#include "client/Data/ActionWndData.h"
#include "client/Data/ShopGroupData.h"
#include "client/Data/ShopTabData.h"
#include "client/Data/TeleportData.h"
#include "client/Data/NPCChatData.h"
#include "client/Data/SkillGroupData.h"
#include "client/Data/MagicOptionData.h"
#include "client/Data/DropGoldData.h"
#include "client/Data/NPCPosData.h"
#include "client/Data/GhachaNpcData.h"
#include "client/Data/LevelGoldData.h"
#include "client/Data/StallNetworkData.h"
#include "client/Data/CRefShopTabGroupData.h"
#include "client/Data/CRefShopTabData.h"
#include "client/Data/CRefMappingShopWithTabData.h"
#include "client/Data/CRefScrapOfPackageItemData.h"
#include "client/Data/CRefPricePolicyOfItem.h"
#include "client/Data/CRefAccessPermissionOfShop.h"
#include "client/Data/CRefTreatItemOfShop.h"
#include "client/Data/CRefRewardPolicyToSellPackageItem.h"
#include "client/Data/CRefRewardPolicyToBuyScrapItem.h"
#include "client/Data/CRefRewardPolicyToSellScrapItem.h"
#include "client/Data/CRefConditionToSellPackageItem.h"
#include "client/Data/CRefConditionToBuyScrapItem.h"
#include "client/Data/CRefConditionToSellScrapItem.h"
#include "client/Data/CShopItemStockQuantity.h"
#include "client/Data/CShopItemStockPeriod.h"
#include "client/Data/GameWorldData.h"
#include "client/Data/GameWorldConfigData.h"
#include "client/Data/EventData.h"
#include "client/Data/MallItemMenuListData.h"
#include "client/Data/MessageTipData.h"
#include "client/Data/SNpcCustomizationRecord.h"
#include "client/FmnTidGroupMapRecord.h"
#include "client/WorldMap_MapInfo.h"
#include "client/WorldMap_DungeonMapInfo.h"
#include "client/WorldMap_LocalInfo.h"
#include "client/WorldMap_InstanceInfo.h"
#include "client/WorldMapInstanceData.h"
#include "client/CShopData.h"
#include "client/TeleportLink.h"
#include "client/TeleportLinkRecord.h"
#include "client/CQuestData.h"
#include "client/CQuestRewardData.h"
#include "client/CGhachaItemSetData.h"
#include "client/CWorldMapGuideDataManager.h"
#include "client/CWorldMapGuideData.h"
#include "client/CEventGuideManagerCore.h"
#include "client/SMallHotItem.h"
#include "client/SWorldMapGuideSection.h"
#include "client/SSiegeBlessBuff.h"
#include "client/SForceAddObject.h"
#include "client/SOptionalTeleport.h"
#include "client/SRefSetItemGroup.h"
#include "client/SCollectionBookTheme.h"
#include "client/SCollectionBookItem.h"
#include "client/SGroupWorldConfig.h"
#include "client/SWorldView.h"
#include "client/Data/CSkillData.h"
#include "client/CEventGuideManager.h"
#include "client/SSiegeFortressRecord.h"
#include "client/SSiegeItemForgeRecord.h"
#include "client/SMagicOptGroupRecord.h"
#include "client/SRentItemRecord.h"
#include "client/SGhachaTreeCategory.h"
#include "client/SItemOptAbilityRecordView.h"
#include "client/SItemOptLevelRecordView.h"
#include "client/SEventZoneRuleView.h"
#include "client/SStructNameRecordView.h"

extern SWorldView g_worldView;          // 0x01101950 (inlined accessor 0x9EDD60)

// --- foreign free functions (unported) ---------------------------------------------------------

// 0x4F5140 (cdecl): adds a key stream (two byte tables, 0xEAE948 % 0xA7 / 0xEAE758 % 0x1EF) to
// nSize bytes of pData, starting at stream position nKey + nStart (skilldataenc.txt, the on-demand
// row reader 0x93EF10).
unsigned int DecodeBuffer(BYTE* pData, int nSize, int nKey, unsigned int nStart);
// 0x5339F0: one atstructeffect.txt row (data type 57); *pdwState carries the current structure
// between rows.
void ParseStructureVisualRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators, DWORD* pdwState);
// 0x4FA040: a UTF-16 file image (dwSize bytes, byte-order mark first) as a new ANSI text (release
// with free); its length into *pnLength.
char* ConvertUtf16FileToAnsi(const void* pData, DWORD dwSize, int* pnLength);

namespace
{
    // The key of the skilldataenc.txt stream (DecodeBuffer) and the bytes it leaves undecoded at the
    // end of the file.
    const int SKILLDATA_KEY        = 0x8C1F;
    const int SKILLDATA_PLAIN_TAIL = 22;

    // The service column of most tables: rows with 0 are skipped.
    int ReadIntColumn(CStringProcessW* pLine)
    {
        return pLine->ReadInt(NULL, true);
    }

    void ReadTokenColumn(CStringProcessW* pLine, LWString* pstrToken, STRING_SEPARATORS_W* pSeparators)
    {
        pLine->ReadToken(pstrToken, pSeparators, true, false);
    }

    bool IsToken(const LWString& strToken, const wchar_t* psz)
    {
        return wcscmp(strToken.c_str(), psz) == 0;
    }
}

// ================================================================================================
// LoadData 0x952890
// ================================================================================================

// 0x952890. The table is UTF-16 with a byte-order mark; every non-empty line is one row, the
// columns are separated by tabs. Data types (CGame::LoadGameData's tables):
//   0 skillmasterydata        1 skilldataenc / skilldata_virtual  2 itemdata    3 worldmap_mapinfo
//   4 worldmap_localinfo      5 characterdata    6 gameguidedata    7 usableresobjiddata
//   8 leveldata               9 actionwnddata    10..13 id lists (12 erasableskill, 13 erasablemastery)
//   14 shopdata               15 shopgroup       16 shoptab         17 shopitem
//   18 teleportdata           19 teleportlink    20 teleportbuilding  21 npcchat
//   23 skillgroup             24 magicoption     25 questdata       26 questcontentsdata
//   27 linked id counts       28 dg              29 npcpos          30 gachaitemset
//   31 gachanpcmap            32 levelgold       33 fmncategorytreedata  34 fmntidgroupmapdata
//   35 refshop  36 refshoptabgroup  37 refshoptab  38 refmappingshopwithtab  39 refpackageitem
//   40 refshopgoods  41 refscrapofpackageitem  42 refpricepolicyofitem  43 refaccesspermissionofshop
//   44 reftreatitemofshop  45..47 refrewardpolicy*  48..50 refcondition*  51 shopitemstockquantity
//   52 refshopgroup  53 refmappingshopgroup  54 siegefortress  55 eventzonedata  56 gameworlddata
//   57 atstructeffect  58 siegefortressitemforge  59 siegefortressbattlerank  60 siegestructupgradedata
//   61 force_addobject  65 refabilitybyitemoptleveldata  66 magicoptionassign
//   67 refgachatreeforclientuidata  68 hwanleveldata  69 eventdata  71 worldmap_instanceinfo
//   72 event_npc_look  74 refskillbyitemoptleveldata  75 / 76 refmagicoptbyitemoptleveldata (two forms)
//   77 itemeffect  78 refoptionalteleport  79 eventguidedata  80 item_grouping  81 refsetitemgroup
//   82 specialnpcdata  83 maxtradescaledata  85 mallitemmenulistdata  86 refshopitemstockperiod
//   87 gameworldconfigdata  89 worldmapguidedata  90 eventword  91 refmagicoptgroup
//   93 worldmapguidedata_region  94 / 100 refquestrewarditems / refeventrewarditems
//   95 / 101 refqusetreward / refeventreward  97 collectionbook_theme  98 collectionbook_item
//   99 refrentitem  102 siegefortressreward  103 refsiegeblessbuff  104 refsiegedungeon
//   106 groupworld_config_forclient
// Not ported yet (their rows are skipped here; see AppCore_notes.md "Login path gaps"): 17, 26 (with
// its after-load pass), 35, 39, 40, 52, 53, 55, 58, 66, 67, 74, 75, 76, 77, 99, 102, 104.
BOOL CGlobalDataManager::LoadData(IFileManager* pFM, const char* pszPath, int nDataType, int nFileList)
{
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                // slot 11
    if (hFile == INVALID_HANDLE_VALUE)
    {
        bool bContinue = BSAssertDialog(__LINE__, __FILE__, "File Not Find. (LoadData) : \"%s\"", pszPath);
        if (!bContinue)
            __debugbreak();
        return bContinue;
    }

    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    DWORD nChars = dwSize >> 1;
    // operator new maps to the CRT malloc in this build: released with free below.
    wchar_t* pText = (wchar_t*)::operator new(2 * (nChars + 1));
    pText[nChars] = 0;
    DWORD dwRead;
    pFM->Read(hFile, pText, dwSize, &dwRead);                          // slot 18
    if (nDataType == 1 && nFileList == 2)
        DecodeBuffer((BYTE*)pText, (int)dwSize - SKILLDATA_PLAIN_TAIL, SKILLDATA_KEY, 0);

    CStringLineReaderW reader(FALSE, TRUE);
    reader.Attach(pText + 1, (int)nChars - 1);                         // after the byte-order mark

    STRING_SEPARATORS_W separators;
    separators.Add(0, 0);
    separators.Add(L'\t', 0);
    separators.Add(L'\r', 0);

    // The seekable tables keep their file open: each row's place is filed for the on-demand reader.
    int nRecordFile = -1;
    switch (nDataType)
    {
    case 1: nRecordFile = RECORD_FILE_SKILL;     break;
    case 2: nRecordFile = RECORD_FILE_ITEM;      break;
    case 5: nRecordFile = RECORD_FILE_CHARACTER; break;
    }
    SRecordFileLocation location;
    location.hFile = INVALID_HANDLE_VALUE;
    location.nOffset = 0;
    location.nSize = 0;
    if (nRecordFile != -1)
    {
        if (!m_pSeekIFileMgr)
            m_pSeekIFileMgr = pFM;
        if (m_pSeekIFileMgr != pFM && !BSAssertDialog(__LINE__, __FILE__, "m_pSeekIFileMgr == pIFileMgr"))
            __debugbreak();
        location.hFile = hFile;
    }

    // A file list: the folder of the list, every row names a file in it.
    LString strFolder;
    if (nFileList == 1)
    {
        strFolder.assign(pszPath, strlen(pszPath));
        int nPos = (int)strFolder.rfind("\\", LString::npos, 1);
        if (nPos >= 0)
            strFolder.resize(nPos + 1);
        else
            strFolder.assign("", 0);
    }

    int      nSection = 0;              // the current "#section" of the sectioned tables (3, 89)
    DWORD    dwStructureState = 0;      // atstructeffect.txt (57)
    DWORD    dwRow = 0;                 // rows handled (teleportlink.txt files its links by it)
    // worldmapguidedata_region.txt (93): the last "XxY" cell; kept between rows (the original's
    // locals are not reset, so a piece without "x" repeats the previous cell).
    SIntPair cell;
    cell.first = 0;
    cell.second = 0;

    while (CStringProcessW* pLine = reader.NextNonEmptyLine())
    {
        if (nFileList == 1)
        {
            LString strName = WideToLString(pLine->m_pszLine);
            if (!strName.empty())
                _strlwr_s(&strName[0], strName.size() + 1);
            LString strFile(strFolder, 0, LString::npos);
            strFile.append(strName, 0, LString::npos);
            LoadData(pFM, strFile.c_str(), nDataType, 2);
            continue;
        }

        switch (nDataType)
        {
        case 0:
        {
            CMasteryData* pMastery = new CMasteryData;
            int nID = pMastery->Read(pLine, &separators);
            m_mapMastery.insert(std::make_pair((DWORD)nID, pMastery));
            break;
        }

        case 1:
        case 2:
        case 5:
        {
            if (!ReadIntColumn(pLine))
                break;
            // The row's byte place in the text: the reader's cursor is past the line (and its
            // terminator); the line's rest after the service column is the record.
            int nConsumed = (int)(reader.m_pszCursor - reader.m_pszText) * 2;
            if (reader.m_pszText[nConsumed / 2 - 1])
                nConsumed += 4;
            const wchar_t* pszRest = pLine->m_pszLine + pLine->m_nPos;
            location.nSize = 2 * (int)wcslen(pszRest);
            location.nOffset = nConsumed - location.nSize - 2;

            DWORD dwID = (DWORD)-1;
            if (nDataType == 1)
            {
                dwID = CreateAndRegisterSkillRecord(pLine);
            }
            else if (nDataType == 2)
            {
                dwID = LoadItemRecord(pLine);
                LMap<DWORD, CItemData*>::Type::iterator itFind = m_dsItemMap.find(dwID);
                if (itFind == m_dsItemMap.end()
                    && !BSAssertDialog(__LINE__, __FILE__, "itFind != m_dsItemMap.end()"))
                    __debugbreak();
                m_pItemIdByName->insert(
                    std::make_pair(WideToLString(itFind->second->GetRecord()->strCodeName), dwID));
            }
            else
            {
                dwID = LoadCharacterRecord(pLine);
                LMap<DWORD, CCharacterData*>::Type::iterator itFind = m_dsCharacterMap.find(dwID);
                if (itFind == m_dsCharacterMap.end()
                    && !BSAssertDialog(__LINE__, __FILE__, "itFind != m_dsCharacterMap.end()"))
                    __debugbreak();
                m_pCharacterIdByName->insert(
                    std::make_pair(WideToLString(itFind->second->GetRecord()->strCodeName), dwID));
            }
            if (dwID == (DWORD)-1 && !BSAssertDialog(__LINE__, __FILE__, "dwID != (DWORD)-1"))
                __debugbreak();
            m_mapRecordLocation[nRecordFile].insert(std::make_pair(dwID, location));
            break;
        }

        case 3:
        {
            // "#section<TAB>WLocalmap" / "#section<TAB>Dungeonmap" switch the record type.
            STRING_SEPARATORS_W tabSeparator;
            tabSeparator.AddSeparator(L'\t');
            LWString strToken;
            pLine->ReadToken(&strToken, &tabSeparator, true, false);
            if (!IsToken(strToken, L"#section"))
            {
                pLine->SetPos(0);
                if (nSection == 1)
                {
                    CWorldMap_MapInfo* pInfo = new CWorldMap_MapInfo;
                    int nID = pInfo->Read(pLine, &separators);
                    m_mapWorldMapInfo.insert(std::make_pair((DWORD)nID, pInfo));
                }
                else if (nSection == 2)
                {
                    CWorldMap_DungeonMapInfo* pInfo = new CWorldMap_DungeonMapInfo;
                    int nID = pInfo->Read(pLine, &separators);
                    m_mapWorldMapDungeonInfo.insert(std::make_pair((DWORD)nID, pInfo));
                }
            }
            else
            {
                pLine->ReadToken(&strToken, &tabSeparator, true, false);
                if (IsToken(strToken, L"WLocalmap"))
                    nSection = 1;
                else if (IsToken(strToken, L"Dungeonmap"))
                    nSection = 2;
            }
            break;
        }

        case 4:
        {
            LWString strService;
            ReadTokenColumn(pLine, &strService, &separators);
            if (_wtol(strService.c_str()))
            {
                CWorldMap_LocalInfo* pInfo = new CWorldMap_LocalInfo;
                int nID = pInfo->Read(pLine, &separators);
                m_mapWorldMapLocalInfo.insert(std::make_pair((DWORD)nID, pInfo));
            }
            break;
        }

        case 6:
            if (ReadIntColumn(pLine))
            {
                CGameGuideData* pGuide = new CGameGuideData;
                DWORD dwID = pGuide->Read(pLine, &separators);
                m_mapGameGuide.insert(std::make_pair(dwID, pGuide));
                m_listGameGuide.push_back(pGuide);
            }
            break;

        case 7:
        {
            // The usable objects by country (0 China, 1 Europe). An id that is neither a character
            // nor an item lands in the Europe list (quirk of the original's branch order).
            if (!ReadIntColumn(pLine))
                break;
            DWORD dwID = (DWORD)ReadIntColumn(pLine);
            if (FindCharacterDataOnDemand(dwID))
            {
                BYTE byCountry = FindCharacterDataOnDemand(dwID)->GetRecord()->byCountry;
                if (byCountry == 0)
                {
                    m_vecUsableCharacterObj.push_back(dwID);
                    m_listUsableResObj.push_back(dwID);
                }
                else if (FindCharacterDataOnDemand(dwID)->GetRecord()->byCountry == 1)
                {
                    m_vecUsableCharacterObjEurope.push_back(dwID);
                    m_listUsableResObjEurope.push_back(dwID);
                }
            }
            else if (!FindItemDataOnDemand(dwID))
            {
                m_listUsableResObjEurope.push_back(dwID);
            }
            else if (FindItemDataOnDemand(dwID)->GetRecord()->byCountry == 0)
            {
                m_listUsableResObj.push_back(dwID);
            }
            else if (FindItemDataOnDemand(dwID)->GetRecord()->byCountry == 1)
            {
                m_listUsableResObjEurope.push_back(dwID);
            }
            break;
        }

        case 8:
        {
            CLevelData* pLevel = new CLevelData;
            BYTE byLevel = pLevel->Read(pLine, &separators);
            m_mapLevel.insert(std::make_pair(byLevel, pLevel));
            break;
        }

        case 9:
        {
            CActionWndData* pAction = new CActionWndData;
            DWORD dwID = pAction->Read(pLine, &separators);
            m_mapActionWnd.insert(std::make_pair(dwID, pAction));
            break;
        }

        case 10:
        case 11:
        case 12:
        case 13:
        {
            LMap<DWORD, LList<DWORD>::Type*>::Type& mapLists = m_mapIdLists[nDataType - 10];
            DWORD dwKey = (DWORD)ReadIntColumn(pLine);
            DWORD dwValue = (DWORD)ReadIntColumn(pLine);
            LMap<DWORD, LList<DWORD>::Type*>::Type::iterator it = mapLists.find(dwKey);
            if (it != mapLists.end())
            {
                it->second->push_back(dwValue);
            }
            else
            {
                LList<DWORD>::Type* pList = new LList<DWORD>::Type;
                pList->push_back(dwValue);
                mapLists.insert(std::make_pair(dwKey, pList));
            }
            break;
        }

        case 14:
            if (ReadIntColumn(pLine))
            {
                CShopData* pShop = new CShopData;
                int nID = pShop->Read(pLine, &separators);
                pShop->LinkTabs();
                m_mapShopData.insert(std::make_pair((DWORD)nID, pShop));
            }
            break;

        case 15:
            if (ReadIntColumn(pLine))
            {
                CShopGroupData* pGroup = new CShopGroupData;
                int nID = pGroup->Read(pLine, &separators);
                m_mapShopGroupData.insert(std::make_pair((DWORD)nID, pGroup));
            }
            break;

        case 16:
            if (ReadIntColumn(pLine))
            {
                CShopTabData* pTab = new CShopTabData;
                int nID = pTab->Read(pLine, &separators);
                m_mapShopTabData.insert(std::make_pair((DWORD)nID, pTab));
            }
            break;

        case 18:
            if (ReadIntColumn(pLine))
            {
                CTeleportData* pTeleport = new CTeleportData;
                int nID = pTeleport->Read(pLine, &separators);
                m_mapTeleport.insert(std::make_pair((DWORD)nID, pTeleport));
            }
            break;

        case 19:
            if (ReadIntColumn(pLine))
            {
                // A link is filed under its row; its owner teleport learns the target and the row.
                CTeleportLink* pLink = new CTeleportLink;
                int nOwnerID = pLink->Read(pLine, &separators);
                m_mapTeleportLink.insert(std::make_pair(dwRow, pLink));
                LMap<DWORD, CTeleportData*>::Type::iterator it = m_mapTeleport.find((DWORD)nOwnerID);
                if (it != m_mapTeleport.end())
                    it->second->AddLink((DWORD)pLink->GetData()->nTargetTeleportID, (int)dwRow);
            }
            break;

        case 20:
            if (ReadIntColumn(pLine))
            {
                CTeleportBuilding* pBuilding = new CTeleportBuilding;
                DWORD dwID = pBuilding->Parse(pLine, &separators);
                m_mapTeleportBuilding.insert(std::make_pair(dwID, pBuilding));
                m_pTeleportBuildingByName->insert(std::make_pair(pBuilding->GetRecord()->strCodeName, pBuilding));
            }
            break;

        case 21:
        {
            if (!ReadIntColumn(pLine))
                break;
            // Filed under the owner object's id; a chat of an unknown owner is dropped.
            CNPCChatData* pChat = new CNPCChatData;
            LWString strOwner(*pChat->Read(pLine, &separators));
            SObjectDefinition* pOwner = FindObjectRecordByCodeName(strOwner);
            if (pOwner)
            {
                pChat->SetOwnerID(pOwner->dwID);
                m_mapNPCChat.insert(std::make_pair(pOwner->dwID, pChat));
            }
            else
            {
                delete pChat;
            }
            break;
        }

        case 23:
            if (ReadIntColumn(pLine))
            {
                // Grouped by the group number (the high word of Read's result).
                CSkillGroupData* pSkillGroup = new CSkillGroupData;
                WORD wGroup = HIWORD(pSkillGroup->Read(pLine, &separators));
                LMap<WORD, LVector<CSkillGroupData*>::Type*>::Type::iterator it = m_mapSkillGroups.find(wGroup);
                if (it != m_mapSkillGroups.end())
                {
                    it->second->push_back(pSkillGroup);
                }
                else
                {
                    LVector<CSkillGroupData*>::Type* pGroups = new LVector<CSkillGroupData*>::Type;
                    pGroups->push_back(pSkillGroup);
                    m_mapSkillGroups.insert(std::make_pair(wGroup, pGroups));
                }
            }
            break;

        case 24:
            if (ReadIntColumn(pLine))
            {
                CMagicOptionData* pOption = new CMagicOptionData;
                int nID = pOption->Read(pLine, &separators);
                m_mapMagicOption.insert(std::make_pair((DWORD)nID, pOption));
            }
            break;

        case 25:
            if (ReadIntColumn(pLine))
            {
                // Quests of a type above 110 are not used by the client.
                CQuestData* pQuest = new CQuestData;
                DWORD dwID = pQuest->ParseRecord(pLine, &separators);
                if (pQuest->m_byType <= 110)
                    m_mapQuest.insert(std::make_pair(dwID, pQuest));
                else
                    delete pQuest;
            }
            break;

        case 27:
        {
            DWORD dwKey = (DWORD)ReadIntColumn(pLine);
            DWORD dwLinkedID = (DWORD)ReadIntColumn(pLine);
            LMap<DWORD, LMap<DWORD, DWORD>::Type*>::Type::iterator it = m_mapLinkedIdCounts.find(dwKey);
            if (it != m_mapLinkedIdCounts.end())
            {
                it->second->insert(std::make_pair(dwLinkedID, (DWORD)1));
            }
            else
            {
                LMap<DWORD, DWORD>::Type* pLinked = new LMap<DWORD, DWORD>::Type;
                pLinked->insert(std::make_pair(dwLinkedID, (DWORD)1));
                m_mapLinkedIdCounts.insert(std::make_pair(dwKey, pLinked));
            }
            break;
        }

        case 28:
        {
            CDropGoldData* pGold = new CDropGoldData;
            BYTE byLevel = (BYTE)pGold->Read(pLine, &separators);
            m_mapDropGold.insert(std::make_pair(byLevel, pGold));
            break;
        }

        case 29:
        {
            CNPCPosData* pPos = new CNPCPosData;
            DWORD dwID = pPos->Read(pLine, &separators);
            m_mapNPCPos.insert(std::make_pair(dwID, pPos));
            break;
        }

        case 30:
        {
            // A row without a gacha id is not filed (the record leaks).
            CGhachaItemSetData* pSet = new CGhachaItemSetData;
            BYTE byGacha = pSet->ReadItemCategoryRecord(pLine, &separators);
            if (byGacha)
                m_mapGhachaItemSet.insert(std::make_pair(byGacha, pSet));
            break;
        }

        case 31:
        {
            // A row without an NPC id is not filed (the record leaks).
            CGhachaNpcData* pNpc = new CGhachaNpcData;
            DWORD dwNpcID = pNpc->Read(pLine, &separators);
            if (dwNpcID)
                m_mapGhachaNpc.insert(std::make_pair(dwNpcID, pNpc));
            break;
        }

        case 32:
        {
            CLevelGoldData* pGold = new CLevelGoldData;
            BYTE byLevel = pGold->Read(pLine, &separators);
            m_mapLevelGold.insert(std::make_pair(byLevel, pGold));
            break;
        }

        case 33:
        {
            if (!ReadIntColumn(pLine))
                break;
            CStallNetworkData* pCategory = new CStallNetworkData;
            LWString strKey = pCategory->ReadCategoryTree(pLine, &separators);
            m_mapFmnCategoryTree.insert(std::make_pair(strKey, pCategory));
            break;
        }

        case 34:
            if (ReadIntColumn(pLine))
            {
                // BUG(CL-1060): only the record inside the object is filed; the object itself leaks.
                CStallNetworkData* pGroup = new CStallNetworkData;
                WORD wTidGroup = pGroup->ReadTidGroupMap(pLine, &separators);
                m_mapFmnTidGroup.insert(std::make_pair(wTidGroup, pGroup->GetTidGroupData()));
            }
            break;

        case 36:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefShopTabGroupData* pTabGroup = new CRefShopTabGroupData;
                int nID = pTabGroup->ParseRecord(pLine, &separators);
                m_mapRefShopTabGroup.insert(std::make_pair((DWORD)nID, pTabGroup));
            }
            break;

        case 37:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // Each tab joins its tab group (nRefTabID is the group's id).
                CRefShopTabData* pTab = new CRefShopTabData;
                int nID = pTab->Parse(pLine, &separators);
                m_mapRefShopTab.insert(std::make_pair((DWORD)nID, pTab));
                LMap<DWORD, CRefShopTabGroupData*>::Type::iterator it =
                    m_mapRefShopTabGroup.find((DWORD)pTab->GetData()->nRefTabID);
                if (it != m_mapRefShopTabGroup.end())
                    it->second->AddTab(pTab);
            }
            break;

        case 38:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // BUG(CL-1059): the shop and the tab group are not checked for a miss.
                CRefMappingShopWithTabData mapping;
                int nShopID = mapping.Parse(pLine, &separators);
                LMap<DWORD, CRefShopdata*>::Type::iterator itShop = m_mapRefShop.find((DWORD)nShopID);
                LMap<DWORD, CRefShopTabGroupData*>::Type::iterator itGroup =
                    m_mapRefShopTabGroup.find((DWORD)mapping.GetData()->nTabID);
                itShop->second->AddTabGroup(itGroup->second);
            }
            break;

        case 41:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // BUG(CL-1059): the package is not checked for a miss.
                CRefScrapOfPackageItemData* pScrap = new CRefScrapOfPackageItemData;
                int nID = pScrap->Parse(pLine, &separators);
                m_mapScrapOfPackageItem.insert(std::make_pair((DWORD)nID, pScrap));
                m_mapPackageItem.find((DWORD)pScrap->m_Data.nPackageID)->second->AddItem(pScrap);
            }
            break;

        case 42:
            if ((BYTE)ReadIntColumn(pLine))
            {
                // BUG(CL-1059): the package is not checked for a miss.
                CRefPricePolicyOfItem* pPrice = new CRefPricePolicyOfItem;
                int nID = pPrice->Parse(pLine, &separators);
                m_mapPricePolicyOfItem.insert(std::make_pair((DWORD)nID, pPrice));
                m_mapPackageItem.find((DWORD)pPrice->GetData()->nPackageID)->second->ApplyPaymentData(pPrice);
            }
            break;

        case 43:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefAccessPermissionOfShop* pRecord = new CRefAccessPermissionOfShop;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapAccessPermissionOfShop.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 44:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefTreatItemOfShop* pRecord = new CRefTreatItemOfShop;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapTreatItemOfShop.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 45:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefRewardPolicyToBuyScrapItem* pRecord = new CRefRewardPolicyToBuyScrapItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapRewardPolicyToBuyScrapItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 46:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefRewardPolicyToSellPackageItem* pRecord = new CRefRewardPolicyToSellPackageItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapRewardPolicyToSellPackageItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 47:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefRewardPolicyToSellScrapItem* pRecord = new CRefRewardPolicyToSellScrapItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapRewardPolicyToSellScrapItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 48:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefConditionToSellPackageItem* pRecord = new CRefConditionToSellPackageItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapConditionToSellPackageItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 49:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefConditionToBuyScrapItem* pRecord = new CRefConditionToBuyScrapItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapConditionToBuyScrapItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 50:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CRefConditionToSellScrapItem* pRecord = new CRefConditionToSellScrapItem;
                int nID = pRecord->Parse(pLine, &separators);
                m_mapConditionToSellScrapItem.insert(std::make_pair((DWORD)nID, pRecord));
            }
            break;

        case 51:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CShopItemStockQuantity* pStock = new CShopItemStockQuantity;
                WORD wKey = pStock->Parse(pLine, &separators);
                m_setStockQuantityKey.insert(wKey);
                m_mapStockQuantity.insert(std::make_pair(wKey, pStock));
            }
            break;

        case 54:
        {
            if (!ReadIntColumn(pLine))
                break;
            SSiegeFortressRecord* pFortress = new SSiegeFortressRecord;
            DWORD dwID = pFortress->ReadRecord(pLine, &separators);
            m_mapSiegeFortress.insert(std::make_pair(dwID, pFortress));
            break;
        }

        case 56:
        {
            SGameWorldData* pWorld = new SGameWorldData;
            WORD wID = pWorld->Read(pLine, &separators);
            m_mapGameWorld.insert(std::make_pair(wID, pWorld));
            break;
        }

        case 57:
            ParseStructureVisualRecord(pLine, &separators, &dwStructureState);
            break;

        case 59:
        {
            if (!ReadIntColumn(pLine))
                break;
            LWString strToken;
            BYTE byRank = (BYTE)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            DWORD dwKey = (DWORD)ReadIntColumn(pLine);
            ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            m_mapBattleRank.insert(std::make_pair(dwKey, byRank));
            m_mapBattleRankName.insert(std::make_pair(byRank, WideToLString(strToken)));
            break;
        }

        case 60:
        {
            // The upgrade chain of a structure: structure -> next stage, then every further stage
            // under the structure id with the stage in the top bits (0x40000000 per stage).
            if (!ReadIntColumn(pLine))
                break;
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            CCharacterData* pStructure = FindCharacterDataByCodeName(strToken);
            DWORD dwStructureID = pStructure ? pStructure->GetRecord()->dwID : 0;
            ReadTokenColumn(pLine, &strToken, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"xxx"))
                break;
            CCharacterData* pNext = FindCharacterDataByCodeName(strToken);
            DWORD dwNextID = pNext ? pNext->GetRecord()->dwID : 0;
            m_mapStructUpgrade.insert(std::make_pair(dwStructureID, dwNextID));
            for (DWORD dwStageKey = dwStructureID + 0x40000000;
                 pLine->ReadToken(&strToken, &separators, true, false);
                 dwStageKey += 0x40000000)
            {
                if (IsToken(strToken, L"xxx") || IsToken(strToken, L""))
                    break;
                // BUG(CL-1061): an unknown code name is not checked (NULL record).
                CCharacterData* pStage = FindCharacterDataByCodeName(strToken);
                m_mapStructUpgrade.insert(std::make_pair(dwStageKey, pStage->GetRecord()->dwID));
            }
            break;
        }

        case 61:
        {
            if (!ReadIntColumn(pLine))
                break;
            SForceAddObject* pObject = new SForceAddObject;
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            pObject->strCodeName = strToken;
            pObject->byRegionX = (BYTE)ReadIntColumn(pLine);
            pObject->byRegionZ = (BYTE)ReadIntColumn(pLine);
            pObject->vPos.x = pLine->ReadFloat(NULL, true);
            pObject->vPos.y = pLine->ReadFloat(NULL, true);
            pObject->vPos.z = pLine->ReadFloat(NULL, true);
            pObject->fAngle = pLine->ReadFloat(NULL, true);
            pObject->byValue30 = (BYTE)ReadIntColumn(pLine);
            pObject->byValue31 = (BYTE)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            DWORD dwFortressID = FindMapCategoryIdByName(strToken);
            if (!dwFortressID && !BSAssertDialog(__LINE__, __FILE__, "dwFortressID"))
                __debugbreak();
            pObject->dwFortressID = dwFortressID;
            pObject->dwKey = dwFortressID | ((DWORD)MAKEWORD(pObject->byValue31, pObject->byValue30) << 16);
            m_listForceAddObject.push_back(pObject);
            break;
        }

        case 65:
        {
            DWORD dwResult = 0;
            ParseObjectVariant(pLine, &separators, &dwResult);
            break;
        }

        case 68:
        {
            // Two text columns per hwan level.
            BYTE byLevel = (BYTE)ReadIntColumn(pLine);
            LWString strToken;
            LVector<LWString>::Type vecTexts;
            ReadTokenColumn(pLine, &strToken, &separators);
            vecTexts.push_back(strToken);
            ReadTokenColumn(pLine, &strToken, &separators);
            vecTexts.push_back(strToken);
            m_mapHwanLevel[byLevel] = vecTexts;
            break;
        }

        case 69:
        {
            DWORD dwID = (DWORD)ReadIntColumn(pLine);
            SEventData* pEvent = new SEventData;
            pEvent->Read(pLine, &separators);
            m_mapEventData.insert(std::make_pair(dwID, pEvent));
            break;
        }

        case 71:
        {
            // One record per world region of the rectangle (x from..to, z from..to) that leads into
            // the instance region.
            LWString strName;
            LWString strUnused;
            ReadTokenColumn(pLine, &strName, &separators);
            ReadTokenColumn(pLine, &strUnused, &separators);
            int nXFrom = ReadIntColumn(pLine);
            int nZFrom = ReadIntColumn(pLine);
            int nXTo = ReadIntColumn(pLine);
            int nZTo = ReadIntColumn(pLine);
            BYTE byRegionX = (BYTE)ReadIntColumn(pLine);
            BYTE byRegionZ = (BYTE)ReadIntColumn(pLine);
            WORD wInstanceRegion = (WORD)(MAKEWORD(byRegionX, byRegionZ) & 0x7FFF);
            float fX = (float)ReadIntColumn(pLine);
            float fY = (float)ReadIntColumn(pLine);
            float fZ = (float)ReadIntColumn(pLine);
            for (int nZ = nZFrom; nZ <= nZTo; ++nZ)
            {
                for (int nX = nXFrom; nX <= nXTo; ++nX)
                {
                    CWorldMap_InstanceInfo* pInfo = new CWorldMap_InstanceInfo;
                    SWorldMapInstanceData* pData = pInfo->GetData();
                    pData->dwWorldRegion = 0;
                    pData->dwWorldRegion |= (DWORD)nX;
                    pData->dwWorldRegion |= (DWORD)nZ << 8;
                    pData->vPos.x = fX;
                    pData->vPos.y = fY;
                    pData->vPos.z = fZ;
                    pData->dwInstanceRegion = wInstanceRegion;
                    pData->strName = strName;
                    pData->wInstanceRegion = (WORD)((wInstanceRegion & 0x7FFF) | (pData->wInstanceRegion & 0x8000));
                    m_mapWorldMapInstanceInfo.insert(std::make_pair(pData->dwWorldRegion, pInfo));
                }
            }
            break;
        }

        case 72:
            if (ReadIntColumn(pLine))
            {
                SNpcCustomizationRecord* pLook = new SNpcCustomizationRecord;
                if (pLook)
                {
                    pLook->Parse(pLine, &separators);
                    m_hashNpcCustomization.insert(std::make_pair(pLook->strCodeName, pLook));
                }
            }
            break;

        case 78:
        {
            if (!ReadIntColumn(pLine))
                break;
            // Filed by id; its id also joins the teleport ids of its region.
            SOptionalTeleport* pTeleport = new SOptionalTeleport;
            LWString strToken;
            pTeleport->dwID = (DWORD)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            pTeleport->strName = strToken;
            pTeleport->wValue3C = (WORD)ReadIntColumn(pLine);
            pTeleport->fX = pLine->ReadFloat(NULL, true);
            pTeleport->fY = pLine->ReadFloat(NULL, true);
            pTeleport->fZ = pLine->ReadFloat(NULL, true);
            pTeleport->dwValue4C = (DWORD)ReadIntColumn(pLine);
            pTeleport->dwRegion = (DWORD)ReadIntColumn(pLine);
            pTeleport->byValue54 = (BYTE)ReadIntColumn(pLine);
            m_mapOptionalTeleport.insert(std::make_pair(pTeleport->dwID, pTeleport));
            LMap<DWORD, LVector<DWORD>::Type>::Type::iterator it = m_mapOptionalTeleportByRegion.find(pTeleport->dwRegion);
            if (it == m_mapOptionalTeleportByRegion.end())
            {
                LVector<DWORD>::Type vecIDs;
                vecIDs.push_back(pTeleport->dwID);
                m_mapOptionalTeleportByRegion.insert(std::make_pair(pTeleport->dwRegion, vecIDs));
            }
            else
            {
                it->second.push_back(pTeleport->dwID);
            }
            break;
        }

        case 79:
            if (m_pEventGuideManager)
                m_pEventGuideManager->ReadCondition(pLine, &separators);
            break;

        case 80:
        {
            // item_grouping.txt: "#section GROUPING_TID" rows map a type id to a group name,
            // "#section GROUPING_CODENAME" rows a code name to one. The section survives the call.
            static BYTE s_byItemGroupingSection = 0;        // 0xEEEAA0
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"#section"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                if (IsToken(strToken, L"GROUPING_TID"))
                    s_byItemGroupingSection = 1;
                else if (IsToken(strToken, L"GROUPING_CODENAME"))
                    s_byItemGroupingSection = 2;
            }
            else if (s_byItemGroupingSection == 1)
            {
                LWString strGroup;
                WORD wTypeID1 = (WORD)ReadIntColumn(pLine);
                WORD wTypeID2 = (WORD)ReadIntColumn(pLine);
                WORD wTypeID3 = (WORD)ReadIntColumn(pLine);
                WORD wTypeID4 = (WORD)ReadIntColumn(pLine);
                ReadTokenColumn(pLine, &strGroup, &separators);
                STypeID tid(0, (BYTE)wTypeID1, (BYTE)wTypeID2, (BYTE)wTypeID3, wTypeID4);
                m_mapItemGroupingByTID.insert(std::make_pair(tid.wValue, strGroup));
            }
            else if (s_byItemGroupingSection == 2)
            {
                LWString strCodeName;
                LWString strGroup;
                ReadTokenColumn(pLine, &strCodeName, &separators);
                ReadTokenColumn(pLine, &strGroup, &separators);
                m_hashItemGroupingByName.insert(std::make_pair(strCodeName, strGroup));
            }
            break;
        }

        case 81:
            if (ReadIntColumn(pLine))
            {
                SRefSetItemGroup* pGroup = new SRefSetItemGroup;
                pGroup->dwID = (DWORD)ReadIntColumn(pLine);
                ReadTokenColumn(pLine, &pGroup->str04, &separators);
                ReadTokenColumn(pLine, &pGroup->str20, &separators);
                ReadTokenColumn(pLine, &pGroup->str3C, &separators);
                ReadTokenColumn(pLine, &pGroup->str58, &separators);
                pGroup->byValue74 = (BYTE)ReadIntColumn(pLine);
                pGroup->dwValue78 = (DWORD)ReadIntColumn(pLine);
                pGroup->dwValueA4 = 0;
                for (int i = 0; i < 10; ++i)
                    pGroup->adwValue[i] = (DWORD)ReadIntColumn(pLine);
                m_hashSetItemGroup.insert(std::make_pair(pGroup->dwID, pGroup));
            }
            break;

        case 82:
        {
            DWORD* pdwNpcID = new DWORD;
            *pdwNpcID = (DWORD)ReadIntColumn(pLine);
            m_vecSpecialNpc.push_back(pdwNpcID);
            m_setSpecialNpc.insert(*pdwNpcID);
            break;
        }

        case 83:
            AppendReferenceId((DWORD)ReadIntColumn(pLine));
            break;

        case 85:
        {
            // mallitemmenulistdata.txt: "#section ITEMMALL_MENU_LIST" / "ITEMMALL_HOTITEM_LIST". The
            // section rows are not counted; the section survives the call.
            static int s_nMallItemSection = 0;              // 0xEEEA9C
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"#section"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                if (IsToken(strToken, L"ITEMMALL_MENU_LIST"))
                    s_nMallItemSection = 1;
                else if (IsToken(strToken, L"ITEMMALL_HOTITEM_LIST"))
                    s_nMallItemSection = 2;
                continue;
            }
            int nService = _wtol(strToken.c_str());
            if (s_nMallItemSection == 1)
            {
                if (!nService)
                    break;
                CMallItemMenuListData* pMenu = new CMallItemMenuListData;
                WORD wID = pMenu->Read(pLine, &separators);
                m_mapMallItemMenu.insert(std::make_pair(wID, pMenu));
            }
            if (s_nMallItemSection == 2 && nService)
            {
                SMallHotItem* pHot = new SMallHotItem;
                ReadTokenColumn(pLine, &strToken, &separators);
                WORD wGroup = (WORD)ReadIntColumn(pLine);
                pHot->dwValue = (DWORD)ReadIntColumn(pLine);
                ReadTokenColumn(pLine, &pHot->strCodeName, &separators);
                m_mapMallHotItem.insert(std::make_pair(wGroup, pHot));
            }
            break;
        }

        case 86:
            if ((BYTE)ReadIntColumn(pLine))
            {
                CShopItemStockPeriod* pPeriod = new CShopItemStockPeriod;
                int nID = pPeriod->Parse(pLine, &separators);
                m_mapStockPeriod.insert(std::make_pair((DWORD)nID, pPeriod));
            }
            break;

        case 87:
        {
            SGameWorldConfigData* pConfig = new SGameWorldConfigData;
            ReadTokenColumn(pLine, &pConfig->strGroupCodeName, &separators);
            ReadTokenColumn(pLine, &pConfig->strValueCodeName, &separators);
            ReadTokenColumn(pLine, &pConfig->strType, &separators);
            pConfig->ReadValue(pLine, &separators, pConfig->strType);
            m_vecGameWorldConfig.push_back(pConfig);
            break;
        }

        case 89:
        {
            // worldmapguidedata.txt: "#section <kind> <flag> <code name> <text>" headers (not
            // counted), then the rows of the kind with a service column.
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"#section"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                if (IsToken(strToken, L"MAP_MANAGER"))
                    nSection = 1;
                else if (IsToken(strToken, L"AREA"))
                    nSection = 2;
                else if (IsToken(strToken, L"MONSTER"))
                    nSection = 3;
                else if (IsToken(strToken, L"QUEST"))
                    nSection = 4;
                if (ReadIntColumn(pLine) == 1)
                {
                    SWorldMapGuideSection* pSection = new SWorldMapGuideSection;
                    pSection->nKind = nSection;
                    ReadTokenColumn(pLine, &strToken, &separators);
                    pSection->strCodeName = WideToLString(strToken.c_str());
                    ReadTokenColumn(pLine, &strToken, &separators);
                    pSection->strText.assign(strToken.c_str());
                    m_vecGuideSections.push_back(pSection);
                }
                continue;
            }
            if (!_wtol(strToken.c_str()))
                break;
            LWString strKey;
            switch (nSection)
            {
            case 1:
            {
                CWorldMapGuideDataManager* pManager = new CWorldMapGuideDataManager;
                pManager->ParseRecord(&strKey, pLine, &separators);
                m_hashGuideManager.insert(std::make_pair(strKey, pManager));
                break;
            }
            case 2:
            {
                CWorldMapGuideData* pGuide = new CWorldMapGuideData;
                pGuide->ReadLocalGuide(&strKey, pLine, &separators);
                m_hashAreaGuide.insert(std::make_pair(strKey, pGuide));
                break;
            }
            case 3:
            {
                CWorldMapGuideData* pGuide = new CWorldMapGuideData;
                pGuide->Parse(&strKey, pLine, &separators);
                m_hashMonsterGuide.insert(std::make_pair(strKey, pGuide));
                break;
            }
            case 4:
            {
                CWorldMapGuideData* pGuide = new CWorldMapGuideData;
                pGuide->ReadEventGuide(&strKey, pLine, &separators);
                LHashMap<LWString, LVector<CWorldMapGuideData*>::Type*>::Type::iterator it =
                    m_hashQuestGuides.find(strKey);
                if (it != m_hashQuestGuides.end())
                {
                    it->second->push_back(pGuide);
                }
                else
                {
                    LVector<CWorldMapGuideData*>::Type* pGuides = new LVector<CWorldMapGuideData*>::Type;
                    pGuides->push_back(pGuide);
                    m_hashQuestGuides.insert(std::make_pair(strKey, pGuides));
                }
                break;
            }
            }
            break;
        }

        case 90:
        {
            // The word's key: the language in the high byte, the low byte of the text's first
            // character in the low byte.
            BYTE byLanguage = (BYTE)ReadIntColumn(pLine);
            LWString strWord;
            LWString strText;
            ReadTokenColumn(pLine, &strWord, &separators);
            ReadTokenColumn(pLine, &strText, &separators);
            WORD wKey = MAKEWORD((BYTE)strText.at(0), byLanguage);
            m_hashEventWord.insert(std::make_pair(strWord, wKey));
            break;
        }

        case 91:
        {
            if (!ReadIntColumn(pLine))
                break;
            SMagicOptGroupRecord* pGroup = new SMagicOptGroupRecord;
            DWORD dwID = pGroup->ParseRecord(pLine, &separators);
            m_mapMagicOptGroup.insert(std::make_pair(dwID, pGroup));
            break;
        }

        case 93:
        {
            // worldmapguidedata_region.txt: a MONSTER guide and its regions "x1Xz1,x2Xz2,..."
            // (rows of an unknown guide are not counted).
            LWString strName;
            LWString strList;
            ReadTokenColumn(pLine, &strName, &separators);
            CWorldMapGuideData* pGuide = g_GlobalDataManager.FindMonsterGuideByName(strName);
            if (!pGuide)
                continue;
            ReadTokenColumn(pLine, &strList, &separators);
            LWString strPiece;
            LWString strX;
            LWString strZ;
            for (LWString::size_type nComma = strList.find(L",", 0); nComma != LWString::npos;
                 nComma = strList.find(L",", 0))
            {
                strPiece = strList.substr(0, nComma);
                LWString::size_type nX = strPiece.find(L"x", 0);
                if (nX != LWString::npos)
                {
                    strX = strPiece.substr(0, nX);
                    cell.first = _wtol(strX.c_str());
                    strZ = strPiece.substr(nX + 1, strPiece.size());
                    cell.second = _wtol(strZ.c_str());
                }
                strList = strList.substr(nComma + 1, strList.size());
                pGuide->m_monster.vecPairs.push_back(cell);
            }
            LWString::size_type nX = strList.find(L"x", 0);
            if (nX != LWString::npos)
            {
                strX = strList.substr(0, nX);
                cell.first = _wtol(strX.c_str());
                strZ = strList.substr(nX + 1, strList.size());
                cell.second = _wtol(strZ.c_str());
            }
            pGuide->m_monster.vecPairs.push_back(cell);
            break;
        }

        case 94:
        case 100:
        {
            // A reward item line: the reward's item list gets the item (with its text unless "xxx").
            // Rows of an active reward id below 10000 are not counted.
            LWString strToken;
            DWORD dwRewardID = (DWORD)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            if (ReadIntColumn(pLine) && dwRewardID < 10000)
                continue;
            ReadTokenColumn(pLine, &strToken, &separators);
            DWORD dwItemID = GetItemIdByWideName(strToken.c_str());
            LWString strText;
            ReadTokenColumn(pLine, &strText, &separators);
            bool bHasText = strText != LWString(L"xxx");
            ReadTokenColumn(pLine, &strToken, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            DWORD dwCount = (DWORD)ReadIntColumn(pLine);
            LMap<DWORD, CQuestRewardData*>::Type::iterator it = m_mapQuestReward.find(dwRewardID);
            if (it != m_mapQuestReward.end())
            {
                SQuestRewardPayload* pPayload = it->second->GetRewardPayload();
                if (pPayload->bHasReward && pPayload->pItemList)
                {
                    SQuestRewardText* pItem = new SQuestRewardText;
                    if (bHasText)
                        pItem->strText = strText;
                    pItem->dwValue0 = dwCount;
                    pItem->dwValue1 = dwItemID;
                    pPayload->pItemList->vecTexts.push_back(pItem);
                }
            }
            break;
        }

        case 95:
        case 101:
        {
            CQuestRewardData* pReward = new CQuestRewardData;
            int nID = pReward->ReadRewardDefinition(pLine, &separators);
            m_mapQuestReward.insert(std::make_pair((DWORD)nID, pReward));
            break;
        }

        case 97:
        {
            if (!ReadIntColumn(pLine))
                break;
            SCollectionBookTheme* pTheme = new SCollectionBookTheme;
            LWString strToken;
            pTheme->dwID = (DWORD)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &strToken, &separators);
            ReadTokenColumn(pLine, &pTheme->str04, &separators);
            ReadTokenColumn(pLine, &pTheme->str20, &separators);
            ReadTokenColumn(pLine, &pTheme->str3C, &separators);
            pTheme->dwValue58 = (DWORD)ReadIntColumn(pLine);
            m_mapCollectionBookTheme.insert(std::make_pair(pTheme->dwID, pTheme));
            break;
        }

        case 98:
        {
            if (!ReadIntColumn(pLine))
                break;
            SCollectionBookItem* pItem = new SCollectionBookItem;
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            // BUG(CL-1062): an unknown object code name is not checked (NULL record).
            pItem->dwObjectID = FindObjectRecordByCodeName(strToken)->dwID;
            ReadTokenColumn(pLine, &pItem->str04, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            pItem->dwValue20 = (DWORD)ReadIntColumn(pLine);
            pItem->dwValue24 = (DWORD)ReadIntColumn(pLine);
            ReadTokenColumn(pLine, &pItem->str28, &separators);
            ReadTokenColumn(pLine, &strToken, &separators);
            pItem->str44 = WideToLString(strToken);
            m_mapCollectionBookItem.insert(std::make_pair(pItem->dwObjectID, pItem));
            break;
        }

        case 106:
        {
            // One value of a group world per row (the key is matched against the token as it is
            // after the previous key's value was read, as in the original).
            DWORD dwID = (DWORD)ReadIntColumn(pLine);
            SGroupWorldConfig* pConfig = FindRecordAt2132(dwID);
            if (!pConfig)
            {
                pConfig = new SGroupWorldConfig;
                InsertRecordAt2132(dwID, pConfig);
            }
            LWString strToken;
            ReadTokenColumn(pLine, &strToken, &separators);
            if (IsToken(strToken, L"TIMEDJOB_SUBJECT_FORCLIENT"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                pConfig->strSubject = strToken;
            }
            if (IsToken(strToken, L"TIMEDJOB_EXPANATION_FORCLIENT"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                pConfig->strExplanation = strToken;
            }
            if (IsToken(strToken, L"TIMEDJOB_ICONURL_FORCLIENT"))
            {
                ReadTokenColumn(pLine, &strToken, &separators);
                pConfig->strIconUrl = WideToLString(strToken);
            }
            if (IsToken(strToken, L"TIMEDJOB_COOL_TIME_FORCLIENT"))
                pConfig->dwCoolTime = 60 * (DWORD)ReadIntColumn(pLine);
            break;
        }

        case 103:
            if (ReadIntColumn(pLine))
            {
                SSiegeBlessBuff* pBuff = new SSiegeBlessBuff;
                pBuff->dwID = (DWORD)ReadIntColumn(pLine);
                pBuff->dwKey = (DWORD)ReadIntColumn(pLine);
                pBuff->dwValue08 = (DWORD)ReadIntColumn(pLine);
                pBuff->dwValue0C = (DWORD)ReadIntColumn(pLine);
                pBuff->dwValue10 = (DWORD)ReadIntColumn(pLine);
                LMap<DWORD, LVector<SSiegeBlessBuff*>::Type>::Type::iterator it = m_mapSiegeBlessBuff.find(pBuff->dwKey);
                if (it == m_mapSiegeBlessBuff.end())
                {
                    LVector<SSiegeBlessBuff*>::Type vecBuffs;
                    vecBuffs.push_back(pBuff);
                    m_mapSiegeBlessBuff.insert(std::make_pair(pBuff->dwKey, vecBuffs));
                }
                else
                {
                    it->second.push_back(pBuff);
                }
            }
            break;

        default:
            break;
        }
        ++dwRow;
    }

    // After the whole table.
    if (nDataType == 0)
    {
        AllocateMasterySlotTables();
    }
    else if (nDataType == 31)
    {
        // Each gacha NPC gets the item sets of its gacha.
        m_mapGhachaNpcItems.clear();
        LList<SGhachaItemEntry>::Type listItems;
        for (LMap<DWORD, CGhachaNpcData*>::Type::iterator itNpc = m_mapGhachaNpc.begin();
             itNpc != m_mapGhachaNpc.end(); ++itNpc)
        {
            DWORD dwNpcID = itNpc->first;
            BYTE byGacha = itNpc->second->GetSelectionGachaID();
            listItems.clear();
            std::pair<LMultiMap<BYTE, CGhachaItemSetData*>::Type::iterator,
                      LMultiMap<BYTE, CGhachaItemSetData*>::Type::iterator> range =
                m_mapGhachaItemSet.equal_range(byGacha);
            for (LMultiMap<BYTE, CGhachaItemSetData*>::Type::iterator it = range.first; it != range.second; ++it)
            {
                SGhachaItemEntry entry;
                entry.dwToken = it->second->m_token08;
                entry.dwValue14 = it->second->m_dword14;
                entry.dwValue10 = it->second->m_dword10;
                listItems.push_back(entry);
            }
            m_mapGhachaNpcItems.insert(std::make_pair(dwNpcID, listItems));
        }
    }

    free(pText);   // operator new is malloc in this CRT
    if (nRecordFile == -1)
        pFM->Close(hFile);                                             // slot 17
    if (nFileList != 2)
        ResolveLinkedObjectIds(nDataType);
    return TRUE;
}

// 0x8CB960. BUG(CL-1058): the whole file is read into the fixed 0x300-byte buffer without a size
// check.
void CGlobalDataManager::LoadBinaryData(IFileManager* pFM, const char* pszPath)
{
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                // slot 11
    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    DWORD dwRead;
    pFM->Read(hFile, m_abSilkData, dwSize, &dwRead);                   // slot 18
    pFM->Close(hFile);                                                 // slot 17
}

// 0x9461A0. The character records first, then the items, then the teleport buildings (the item and
// character lookups use the ANSI code name).
SObjectDefinition* CGlobalDataManager::FindObjectRecordByCodeName(const LWString& strCodeName)
{
    LString strNarrow = WideToLString(strCodeName);
    if (CCharacterData* pCharacter = FindCharacterDataByNarrowName(strNarrow))
        return pCharacter->GetRecord();
    if (CItemData* pItem = FindItemDataByNarrowName(strNarrow))
        return pItem->GetRecord();
    if (!m_pTeleportBuildingByName)
        return NULL;
    LHashMap<LWString, CTeleportBuilding*>::Type::iterator it = m_pTeleportBuildingByName->find(strCodeName);
    if (it == m_pTeleportBuildingByName->end())
        return NULL;
    return it->second->GetRecord();
}

// 0x945AE0
CCharacterData* CGlobalDataManager::FindCharacterDataByCodeName(const LWString& strCodeName)
{
    return FindCharacterDataByNarrowName(WideToLString(strCodeName));
}

// 0x94CCA0
void CGlobalDataManager::BuildSkillAndMasteryIndexes()
{
    BuildSkillIndexes();
    PopulateMasterySkillSlots();
}

// 0x927620. Every force_addobject.txt row goes to the world (slot 45) with its ANSI code name.
void CGlobalDataManager::CreateRegisteredWorldObjects()
{
    for (LList<SForceAddObject*>::Type::iterator it = m_listForceAddObject.begin();
         it != m_listForceAddObject.end(); ++it)
    {
        SForceAddObject* pObject = *it;
        LString strCodeName = WideToLString(pObject->strCodeName);
        g_worldView.vfptr->RegisterWorldObject(&g_worldView, strCodeName.c_str(),
                                               MAKEWORD(pObject->byRegionX, pObject->byRegionZ),
                                               &pObject->vPos, pObject->fAngle, pObject->dwKey);
    }
}

// 0x936BF0. messagetipdata.txt: UTF-16 converted to ANSI first, one tip per row with a nonzero
// service column, filed under the ID Read returns. Only data type 22 files rows.
void CGlobalDataManager::LoadMessageTipData(IFileManager* pFM, const char* pszPath, int nDataType)
{
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                // slot 11
    if (hFile == INVALID_HANDLE_VALUE)
    {
        if (!BSAssertDialog(__LINE__, __FILE__, "File Not Find. (LoadData) : \"%s\"", pszPath))
            __debugbreak();
        return;
    }

    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    void* pFileData = ::operator new(dwSize);
    DWORD dwRead;
    pFM->Read(hFile, pFileData, dwSize, &dwRead);                      // slot 18
    int nLength;
    char* pszText = ConvertUtf16FileToAnsi(pFileData, dwSize, &nLength);
    free(pFileData);   // operator new is malloc in this CRT

    CStringLineReader reader(FALSE, TRUE);
    reader.Attach(pszText, nLength);
    STRING_SEPARATORS separators;
    separators.Add(0, 0);
    separators.Add('\t', 0);
    separators.Add('\r', 0);
    while (CStringProcess* pLine = reader.NextNonEmptyLine())
    {
        if (nDataType == 22 && pLine->ReadInt(NULL, true))
        {
            CMessageTipData* pTip = new CMessageTipData;
            DWORD dwID = pTip->Read(pLine, &separators);
            m_mapMessageTip.insert(std::make_pair(dwID, pTip));
        }
    }
    free(pszText);
    pFM->Close(hFile);                                                 // slot 17
}

namespace
{
    // The items of BuildSpecialItemIndex (all not bionic, TypeID1 3, TypeID2 3).
    bool IsSpecialIndexedItem(const SItemRecord* pRecord)
    {
        if (pRecord->Bionic() || pRecord->GetTID1() != 3 || pRecord->GetTID2() != 3)
            return false;
        BYTE byTID3 = pRecord->GetTID3();
        BYTE byTID4 = pRecord->GetTID4();
        if (byTID3 == 3 && byTID4 == 2)
            return true;
        if (byTID3 == 11 && (byTID4 == 3 || byTID4 == 4))
            return true;
        if (byTID3 == 1 && byTID4 == 10)
            return true;
        if (byTID3 == 13)
        {
            if (byTID4 == 1 || byTID4 == 2 || byTID4 == 3)
                return true;
            if (pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) != 0)
                return true;
        }
        return false;
    }
}

// 0x93A830. The special items (and TypeID 3/3/11/8) get the ids their records refer to
// (CItemData::CollectReferences), filed by item id at +0x638.
void CGlobalDataManager::BuildSpecialItemIndex()
{
    for (LMap<DWORD, CItemData*>::Type::iterator it = m_dsItemMap.begin(); it != m_dsItemMap.end(); ++it)
    {
        CItemData* pItem = it->second;
        SItemRecord* pRecord = pItem->GetRecord();
        if (IsSpecialIndexedItem(pRecord))
        {
            LVector<DWORD>::Type* pRefs = new LVector<DWORD>::Type;
            pItem->CollectReferences(pRefs);
            m_mapSpecialItemRefs.insert(std::make_pair(pRecord->dwID, pRefs));
        }
        if (!pRecord->Bionic() && pRecord->GetTID1() == 3 && pRecord->GetTID2() == 3
            && pRecord->GetTID3() == 11 && pRecord->GetTID4() == 8)
        {
            LVector<DWORD>::Type* pRefs = new LVector<DWORD>::Type;
            pItem->CollectReferences(pRefs);
            m_mapSpecialItemRefs.insert(std::make_pair(pRecord->dwID, pRefs));
        }
    }
}

// ================================================================================================
// Construction / release
// ================================================================================================

CGlobalDataManager g_GlobalDataManager;     // 0xEEDF08 (static initialiser 0xD75CE0, atexit 0xD7CC80)

wchar_t* CGlobalDataManager::s_pszRecordBuffer = NULL;      // 0xEEDF00
DWORD    CGlobalDataManager::s_nRecordBufferChars = 0;      // 0xEEDF04

// 0x959410. The containers construct themselves; the three code-name hashes are heap objects
// (operator new(0x28) each), the separators of the on-demand rows are 0, '\t', '\r'.
CGlobalDataManager::CGlobalDataManager()
    : m_pSeekIFileMgr(NULL)
    , m_pMasterySlotTables(NULL)
    , m_pGhachaTree(NULL)
{
    m_pCharacterIdByName = new LHashMap<LString, DWORD>::Type;
    m_pTeleportBuildingByName = new LHashMap<LWString, CTeleportBuilding*>::Type;
    m_pItemIdByName = new LHashMap<LString, DWORD>::Type;
    m_separators.Add(0, 0);
    m_separators.Add(L'\t', 0);
    m_separators.Add(L'\r', 0);
    m_mapEventData.clear();
    m_pEventGuideManager = new CEventGuideManager;
}

// 0x951B90
CGlobalDataManager::~CGlobalDataManager()
{
    ReleaseAllData();
}

namespace
{
    // Delete every value of a record map, then empty it (most tables of ReleaseAllData).
    template <class TMap>
    void DeleteMapValues(TMap& map)
    {
        for (typename TMap::iterator it = map.begin(); it != map.end(); ++it)
            delete it->second;
        map.clear();
    }

    // The same with the assert of a NULL record (skills, masteries, magic options, quests).
    template <class TMap>
    void DeleteMapValuesChecked(TMap& map, int nLine, const char* pszExpr)
    {
        for (typename TMap::iterator it = map.begin(); it != map.end(); ++it)
        {
            if (it->second)
                delete it->second;
            else if (!BSAssertDialog(nLine, __FILE__, pszExpr))
                __debugbreak();
        }
        map.clear();
    }

    // Delete every value of a hash, then empty it.
    template <class THash>
    void DeleteHashValues(THash& hash)
    {
        for (typename THash::iterator it = hash.begin(); it != hash.end(); ++it)
            delete it->second;
        hash.clear();
    }

    // Delete every element of a vector of records, then empty it.
    template <class TVector>
    void DeleteVectorElements(TVector& vec)
    {
        for (size_t i = 0; i < vec.size(); ++i)
            delete vec[i];
        vec.clear();
    }

    // 0x7453A0 (index DestroyTableEntries, on the tree): the items of every category, then the
    // categories.
    void DestroyGhachaTree(CGlobalDataManager::GhachaTree* pTree)
    {
        for (CGlobalDataManager::GhachaTree::iterator it = pTree->begin(); it != pTree->end(); ++it)
        {
            SGhachaTreeCategory* pCategory = it->second;
            for (LMap<DWORD, SGhachaTreeItem*>::Type::iterator itItem = pCategory->mapItems.begin();
                 itItem != pCategory->mapItems.end(); ++itItem)
                delete itItem->second;
            delete pCategory;
        }
    }
}

// 0x94DC00. BUG(CL-1063): the skill-id vectors of +0x190, the siege fortress rewards (+0x1F0), the
// magic option assignments (+0x620) and the maps +0x19C..+0x1B4 / +0x5xx are not released here (the
// destructor frees only their nodes).
void CGlobalDataManager::ReleaseAllData()
{
    // The mastery slot tables first: their count is the mastery map's size.
    for (size_t i = 0; i < m_mapMastery.size(); ++i)
        m_pMasterySlotTables[i].Reset();
    delete[] m_pMasterySlotTables;
    m_pMasterySlotTables = NULL;

    DeleteMapValuesChecked(m_mapSkill, 282, "pSkill");
    DeleteMapValuesChecked(m_mapMastery, 291, "pMastery");
    DeleteMapValues(m_dsItemMap);
    DeleteMapValues(m_mapWorldMapInfo);
    DeleteMapValues(m_mapWorldMapLocalInfo);
    DeleteMapValues(m_mapWorldMapInstanceInfo);
    DeleteMapValues(m_dsCharacterMap);
    DeleteMapValues(m_mapGameGuide);
    m_listGameGuide.clear();
    m_listUsableResObj.clear();
    m_vecUsableCharacterObj.clear();
    DeleteMapValues(m_mapLevel);
    DeleteMapValues(m_mapActionWnd);
    for (int i = 0; i < 4; ++i)
        DeleteMapValues(m_mapIdLists[i]);

    DeleteMapValues(m_mapRefShop);
    DeleteMapValues(m_mapRefShopGroup);
    m_mapRefShopGroupByName.clear();
    DeleteMapValues(m_mapRefShopTabGroup);
    DeleteMapValues(m_mapRefShopTab);
    DeleteMapValues(m_mapPackageItem);
    DeleteMapValues(m_mapScrapOfPackageItem);
    DeleteMapValues(m_mapPricePolicyOfItem);
    DeleteMapValues(m_mapAccessPermissionOfShop);
    DeleteMapValues(m_mapTreatItemOfShop);
    DeleteMapValues(m_mapRewardPolicyToSellPackageItem);
    DeleteMapValues(m_mapRewardPolicyToBuyScrapItem);
    DeleteMapValues(m_mapRewardPolicyToSellScrapItem);
    DeleteMapValues(m_mapConditionToSellPackageItem);
    DeleteMapValues(m_mapConditionToBuyScrapItem);
    DeleteMapValues(m_mapConditionToSellScrapItem);

    DeleteMapValues(m_mapTeleport);
    DeleteMapValues(m_mapTeleportLink);
    DeleteMapValues(m_mapTeleportBuilding);
    DeleteMapValues(m_mapNPCChat);
    DeleteMapValues(m_mapMessageTip);

    DeleteMapValues(m_mapSkillIdsByGroup);
    for (LMap<WORD, LVector<CSkillGroupData*>::Type*>::Type::iterator it = m_mapSkillGroups.begin();
         it != m_mapSkillGroups.end(); ++it)
    {
        LVector<CSkillGroupData*>::Type* pGroups = it->second;
        for (size_t i = 0; i < pGroups->size(); ++i)
            delete (*pGroups)[i];
        delete pGroups;
    }
    m_mapSkillGroups.clear();

    DeleteMapValuesChecked(m_mapMagicOption, 652, "pMagicOption");
    DeleteMapValuesChecked(m_mapQuest, 661, "pQuestData");
    DeleteMapValues(m_mapLinkedIdCounts);
    DeleteMapValues(m_mapDropGold);
    DeleteMapValues(m_mapNPCPos);
    DeleteMapValues(m_mapGhachaItemSet);
    DeleteMapValues(m_mapGhachaNpc);
    if (m_pGhachaTree)
    {
        DestroyGhachaTree(m_pGhachaTree);
        delete m_pGhachaTree;
        m_pGhachaTree = NULL;
    }
    DeleteMapValues(m_mapMallItemMenu);
    DeleteMapValues(m_mapStockPeriod);
    DeleteMapValues(m_mapMallHotItem);
    DeleteMapValues(m_mapLevelGold);
    DeleteMapValues(m_mapFmnCategoryTree);
    DeleteMapValues(m_mapSiegeFortress);
    DeleteMapValues(m_mapEventZone);
    DeleteMapValues(m_mapStructure);
    DeleteMapValues(m_mapGameWorld);
    for (LMap<DWORD, SSiegeItemForgeRecord*>::Type::iterator it = m_mapSiegeItemForge.begin();
         it != m_mapSiegeItemForge.end(); ++it)
    {
        it->second->ClearEntries();
        delete it->second;
    }
    m_mapSiegeItemForge.clear();

    if (m_pCharacterIdByName)
    {
        m_pCharacterIdByName->clear();
        delete m_pCharacterIdByName;
        m_pCharacterIdByName = NULL;
    }
    if (m_pTeleportBuildingByName)
    {
        m_pTeleportBuildingByName->clear();
        delete m_pTeleportBuildingByName;
        m_pTeleportBuildingByName = NULL;
    }
    if (m_pItemIdByName)
    {
        m_pItemIdByName->clear();
        delete m_pItemIdByName;
        m_pItemIdByName = NULL;
    }

    DeleteMapValues(m_mapEventData);
    DeleteMapValues(m_mapItemOptAbility);
    DeleteMapValues(m_mapItemOptLevel);
    m_setItemOptSkill.clear();
    DeleteHashValues(m_hashNpcCustomization);
    DeleteMapValues(m_mapOptionalTeleport);
    m_mapOptionalTeleportByRegion.clear();
    if (m_pEventGuideManager)
    {
        delete m_pEventGuideManager;
        m_pEventGuideManager = NULL;
    }
    DeleteHashValues(m_hashSetItemGroup);
    DeleteVectorElements(m_vecSpecialNpc);
    m_setSpecialNpc.clear();
    ClearEntryMap764();
    DeleteVectorElements(m_vecGameWorldConfig);
    DeleteHashValues(m_hashGuideManager);
    DeleteHashValues(m_hashMonsterGuide);
    DeleteHashValues(m_hashAreaGuide);
    DeleteVectorElements(m_vecGuideSections);
    for (LHashMap<LWString, LVector<CWorldMapGuideData*>::Type*>::Type::iterator it = m_hashQuestGuides.begin();
         it != m_hashQuestGuides.end(); ++it)
    {
        it->second->clear();
        delete it->second;
    }
    m_hashQuestGuides.clear();
    for (LHashMap<DWORD, void*>::Type::iterator it = m_hash704.begin(); it != m_hash704.end(); ++it)
        free(it->second);
    m_hash704.clear();
    DeleteMapValues(m_mapMagicOptGroup);
    DeleteHashValues(m_hashRentItem);
    DeleteMapValues(m_mapQuestReward);
    for (LMap<DWORD, LVector<SSiegeBlessBuff*>::Type>::Type::iterator it = m_mapSiegeBlessBuff.begin();
         it != m_mapSiegeBlessBuff.end(); ++it)
        DeleteVectorElements(it->second);
    m_mapSiegeBlessBuff.clear();
    DeleteMapValues(m_mapCollectionBookTheme);
    DeleteMapValues(m_mapCollectionBookItem);
    DeleteMapValues(m_mapGroupWorldConfig);
    ClearForceAddObjects();
    m_pSeekIFileMgr = NULL;
}

// 0x927740
void CGlobalDataManager::ClearForceAddObjects()
{
    for (LList<SForceAddObject*>::Type::iterator it = m_listForceAddObject.begin();
         it != m_listForceAddObject.end(); ++it)
        delete *it;
    m_listForceAddObject.clear();
}

// 0x93AFB0 (also called by 0x89A540)
void CGlobalDataManager::ClearEntryMap764()
{
    if (m_map764.empty())
        return;
    for (LMap<DWORD, void*>::Type::iterator it = m_map764.begin(); it != m_map764.end(); ++it)
        free(it->second);
    m_map764.clear();
}

// 0x925860 (CGame::ClearWorldObjects): the character, skill and item records.
void CGlobalDataManager::ClearReferenceObjects()
{
    DeleteMapValues(m_dsCharacterMap);
    DeleteMapValues(m_mapSkill);
    DeleteMapValues(m_dsItemMap);
}

// ================================================================================================
// On-demand records and the small finders
// ================================================================================================

// 0x93EF10. The row is read again from the kept file into the shared buffer; skilldataenc.txt rows
// are decoded when the file ends with the "\r\n//encrypt" marker.
BOOL CGlobalDataManager::LoadRecordOnDemand(DWORD nRecordFile, DWORD dwID)
{
    if (nRecordFile >= RECORD_FILE_COUNT
        && !BSAssertDialog(__LINE__, __FILE__, "dwLoadType < SEEKFILE_TYPE_NUM"))
        __debugbreak();

    LMap<DWORD, SRecordFileLocation>::Type::iterator it = m_mapRecordLocation[nRecordFile].find(dwID);
    if (it == m_mapRecordLocation[nRecordFile].end())
        return FALSE;
    const SRecordFileLocation& location = it->second;
    if (location.nSize == 0 && !BSAssertDialog(__LINE__, __FILE__, "info.dwSize > 0"))
        __debugbreak();

    DWORD nChars = ((DWORD)location.nSize >> 1) + 1;
    if (s_nRecordBufferChars < nChars)
    {
        if (s_pszRecordBuffer)
        {
            free(s_pszRecordBuffer);   // operator new is malloc in this CRT
            s_pszRecordBuffer = NULL;
        }
        s_pszRecordBuffer = (wchar_t*)::operator new(2 * nChars);
        s_nRecordBufferChars = nChars;
    }
    s_pszRecordBuffer[(DWORD)location.nSize >> 1] = 0;
    DWORD dwRead;
    m_pSeekIFileMgr->Seek(location.hFile, location.nOffset, FILE_BEGIN);           // slot 38
    m_pSeekIFileMgr->Read(location.hFile, s_pszRecordBuffer, location.nSize, &dwRead); // slot 18

    if (nRecordFile == RECORD_FILE_SKILL)
    {
        // The last 22 bytes of the file: the 10-character marker and its terminator.
        wchar_t szMarker[12] = { 0 };
        m_pSeekIFileMgr->Seek(location.hFile, -SKILLDATA_PLAIN_TAIL, FILE_END);
        m_pSeekIFileMgr->Read(location.hFile, szMarker, SKILLDATA_PLAIN_TAIL, &dwRead);
        if (wcscmp(szMarker, L"\r\n//encrypt") == 0)
            DecodeBuffer((BYTE*)s_pszRecordBuffer, location.nSize, SKILLDATA_KEY, location.nOffset);
    }

    CStringProcessW line;
    line.Attach(s_pszRecordBuffer);
    switch (nRecordFile)
    {
    case RECORD_FILE_CHARACTER: LoadCharacterRecord(&line);          break;
    case RECORD_FILE_SKILL:     CreateAndRegisterSkillRecord(&line); break;
    case RECORD_FILE_ITEM:      LoadItemRecord(&line);               break;
    }
    return TRUE;
}

// 0x93F2F0
CItemData* CGlobalDataManager::FindItemDataOnDemand(DWORD dwRefObjId)
{
    LMap<DWORD, CItemData*>::Type::iterator it = m_dsItemMap.find(dwRefObjId);
    if (it == m_dsItemMap.end())
    {
        if (!LoadRecordOnDemand(RECORD_FILE_ITEM, dwRefObjId))
            return NULL;
        it = m_dsItemMap.find(dwRefObjId);
    }
    return it->second;
}

// 0x93F370
CCharacterData* CGlobalDataManager::FindCharacterDataOnDemand(DWORD dwRefObjId)
{
    LMap<DWORD, CCharacterData*>::Type::iterator it = m_dsCharacterMap.find(dwRefObjId);
    if (it == m_dsCharacterMap.end())
    {
        if (!LoadRecordOnDemand(RECORD_FILE_CHARACTER, dwRefObjId))
            return NULL;
        it = m_dsCharacterMap.find(dwRefObjId);
    }
    return it->second;
}

// 0x93F3F0
CCharacterData* CGlobalDataManager::FindCharacterDataByNarrowName(const LString& strCodeName)
{
    if (!m_pCharacterIdByName)
        return NULL;
    LHashMap<LString, DWORD>::Type::iterator it = m_pCharacterIdByName->find(strCodeName);
    if (it == m_pCharacterIdByName->end())
        return NULL;
    return FindCharacterDataOnDemand(it->second);
}

// 0x93F980
CItemData* CGlobalDataManager::FindItemDataByNarrowName(const LString& strCodeName)
{
    if (!m_pItemIdByName)
        return NULL;
    LHashMap<LString, DWORD>::Type::iterator it = m_pItemIdByName->find(strCodeName);
    if (it == m_pItemIdByName->end())
        return NULL;
    return FindItemDataOnDemand(it->second);
}

// 0x946300
CItemData* CGlobalDataManager::FindItemDataByWideName(LPCWSTR pszCodeName)
{
    return FindItemDataByNarrowName(WideToLString(pszCodeName));
}

// 0x946380
DWORD CGlobalDataManager::GetItemIdByWideName(LPCWSTR pszCodeName)
{
    CItemData* pItem = FindItemDataByWideName(pszCodeName);
    if (!pItem)
        return 0;
    return pItem->GetRecord()->dwID;
}

// 0x9417F0
CWorldMapGuideData* CGlobalDataManager::FindMonsterGuideByName(LWString strName)
{
    LHashMap<LWString, CWorldMapGuideData*>::Type::iterator it = m_hashMonsterGuide.find(strName);
    if (it == m_hashMonsterGuide.end())
        return NULL;
    return it->second;
}

// 0x927350: a linear search of the fortresses by code name; 0 when none matches.
DWORD CGlobalDataManager::FindMapCategoryIdByName(LWString strCodeName)
{
    for (LMap<DWORD, SSiegeFortressRecord*>::Type::iterator it = m_mapSiegeFortress.begin();
         it != m_mapSiegeFortress.end(); ++it)
    {
        if (it->second->strCodeName == strCodeName)
            return it->second->dwID;
    }
    return 0;
}

// 0x9373B0
SGroupWorldConfig* CGlobalDataManager::FindRecordAt2132(DWORD dwId)
{
    LMap<DWORD, SGroupWorldConfig*>::Type::iterator it = m_mapGroupWorldConfig.find(dwId);
    if (it == m_mapGroupWorldConfig.end())
        return NULL;
    return it->second;
}

// 0x937410
void CGlobalDataManager::InsertRecordAt2132(DWORD dwId, SGroupWorldConfig* pRecord)
{
    m_mapGroupWorldConfig.insert(std::make_pair(dwId, pRecord));
}

// 0x946E80
void CGlobalDataManager::AppendReferenceId(DWORD dwRefObjId)
{
    m_vecMaxTradeScale.push_back(dwRefObjId);
}

// 0x945EE0. One table per mastery, in the mastery map's order: its ID and one row per UI line
// (the record's GroupNum).
void CGlobalDataManager::AllocateMasterySlotTables()
{
    if (m_pMasterySlotTables)
    {
        delete[] m_pMasterySlotTables;
        m_pMasterySlotTables = NULL;
    }
    m_pMasterySlotTables = new SMasterySlotTable[m_mapMastery.size()];
    SMasterySlotTable* pTable = m_pMasterySlotTables;
    for (LMap<DWORD, CMasteryData*>::Type::iterator it = m_mapMastery.begin(); it != m_mapMastery.end();
         ++it, ++pTable)
    {
        pTable->Reset();
        pTable->dwMasteryID = (DWORD)it->second->GetData()->nID;
        pTable->AllocateSlotGroups(it->second->GetData()->nGroupNum);
    }
}

// 0x93FB50. The OrgObjCodeName of every item (2), character (5) or teleport building (20) record
// becomes the ID of the record it names (dwOrgObjID); other data types do nothing. BUG(CL-1064): the
// on-demand record of a known name is used without a NULL check.
void CGlobalDataManager::ResolveLinkedObjectIds(int nDataType)
{
    if (nDataType == 2)
    {
        for (LMap<DWORD, CItemData*>::Type::iterator it = m_dsItemMap.begin(); it != m_dsItemMap.end(); ++it)
        {
            SObjectDefinition* pRecord = it->second->GetRecord();
            if (pRecord->strOrgObjCodeName.empty())
                continue;
            LHashMap<LString, DWORD>::Type::iterator itName =
                m_pItemIdByName->find(WideToLString(pRecord->strOrgObjCodeName));
            if (itName != m_pItemIdByName->end())
                pRecord->dwOrgObjID = FindItemDataOnDemand(itName->second)->GetRecord()->dwID;
        }
    }
    else if (nDataType == 5)
    {
        for (LMap<DWORD, CCharacterData*>::Type::iterator it = m_dsCharacterMap.begin();
             it != m_dsCharacterMap.end(); ++it)
        {
            SObjectDefinition* pRecord = it->second->GetRecord();
            if (pRecord->strOrgObjCodeName.empty())
                continue;
            LHashMap<LString, DWORD>::Type::iterator itName =
                m_pCharacterIdByName->find(WideToLString(pRecord->strOrgObjCodeName));
            if (itName != m_pCharacterIdByName->end())
                pRecord->dwOrgObjID = FindCharacterDataOnDemand(itName->second)->GetRecord()->dwID;
        }
    }
    else if (nDataType == 20)
    {
        for (LMap<DWORD, CTeleportBuilding*>::Type::iterator it = m_mapTeleportBuilding.begin();
             it != m_mapTeleportBuilding.end(); ++it)
        {
            SObjectDefinition* pRecord = it->second->GetRecord();
            if (pRecord->strOrgObjCodeName.empty())
                continue;
            LHashMap<LWString, CTeleportBuilding*>::Type::iterator itName =
                m_pTeleportBuildingByName->find(pRecord->strOrgObjCodeName);
            if (itName != m_pTeleportBuildingByName->end())
                pRecord->dwOrgObjID = itName->second->GetRecord()->dwID;
        }
    }
}

// 0x94CCB0. Rows with a nonzero service column: the object code name (its ID goes to *pdwResult),
// two ANSI values and a priority, filed by the object's ID. BUG(CL-1064): an unknown code name is
// only asserted, then dereferenced.
void CGlobalDataManager::ParseObjectVariant(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators,
                                            DWORD* pdwResult)
{
    if (!ReadIntColumn(pLine))
        return;

    LWString strToken;
    ReadTokenColumn(pLine, &strToken, pSeparators);
    SObjectDefinition* pObjData = FindObjectRecordByCodeName(strToken);
    if (!pObjData && !BSAssertDialog(__LINE__, __FILE__, "pObjData"))
        __debugbreak();
    *pdwResult = pObjData->dwID;

    SObjectVariant variant;
    ReadTokenColumn(pLine, &strToken, pSeparators);
    variant.strValue1 = WideToLString(strToken);
    ReadTokenColumn(pLine, &strToken, pSeparators);
    variant.strValue2 = WideToLString(strToken);
    DWORD dwPriority = (DWORD)ReadIntColumn(pLine);
    if (dwPriority > 255 && !BSAssertDialog(__LINE__, __FILE__, "dwPriority <= 255"))
        __debugbreak();
    variant.byPriority = (BYTE)dwPriority;
    m_mapObjectVariant.insert(std::make_pair(*pdwResult, variant));
}
