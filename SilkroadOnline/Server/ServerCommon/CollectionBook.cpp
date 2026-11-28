#include "ServerCommon/CollectionBook.h"

#include <string.h>
#include <list>
#include <map>
#include <string>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/ByteStream.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"           // CDBObjectList_DetachAndClear
#include "SR_GameServer/AsyncQuery_CollectionBook.h"
#include "SR_GameServer/InstanceItem.h"             // GameDBJob_Post
#include "SR_GameServer/EventHandlers.h"
#include "SR_GameServer/GameServerExtern.h"        // GetSingleton_CGameReferenceData
#include "SR_GameServer/GameWorldExtern.h"         // CGObjPC::Disconnect
#include "SR_GameServer/GObjPC.h"

#include <stdlib.h>
#include <set>
#include "ServerCommon/RefDataDrop.h"
#include "ServerCommon/RefDataObj.h"
#include "SR_GameServer/GameExtern.h"
#include "SR_GameServer/GObj.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GObjPCTokenMap.h"
#include "SR_GameServer/MapFind.h"

namespace
{

// ---------------------------------------------------------------------------------------------
// PC_BLOCK_22C0: the collection book of the player


const int COLLECTION_BOOK_DISCONNECT_REASON = 4;

const unsigned int TABLE_COLLECTION_BOOK    = 0x37;

// ---------------------------------------------------------------------------------------------
// _AddMagicOptions (0x7276A0)


// The number of magic options to roll: the smallest of four rand() % 6 + 1 draws and the
// item's MaxMagicOptCount, kept within 1 .. 6 and 1 .. MaxMagicOptCount (the clamps of the
// original in its order).
int RollMagicOptCount(int nMax)
{
    int nNum = nMax;
    for (int k = 4; k != 0; --k)
    {
        int nDraw = rand() % 6 + 1;
        if (nNum > nDraw)
            nNum = nDraw;
    }
    if (nNum < 1)
        nNum = 1;
    else if (nNum >= 6)
        nNum = 6;
    if (nNum < 1)
        return 1;
    int nUpper = (nMax < 1) ? 1 : nMax;
    if (nNum >= nUpper)
        nNum = (nMax < 1) ? 1 : nMax;
    return nNum;
}

}  // namespace

// Obj::ZeroFirstDword
DWORD* CollectionBookValue_Init(DWORD* pValue)
{
    *pValue = 0;
    return pValue;
}

// sThemeData::vf00 (chunk 96)
void sThemeData::Release()
{
    PoolObject_Release(this, "sThemeData");
}

// sub_69E0A0 (chunk 96)
void sThemeData::Clear()
{
    m_dwThemeID = 0;
    m_nItemCount = 0;
    m_vecSlotBits.clear();
}

// 0x69ED80
void sThemeData::SetSlot(DWORD dwSlot)
{
    DWORD dwBit = dwSlot - 1;
    m_vecSlotBits.at(dwBit >> 5) |= 1 << (dwBit & 0x1F);
}

// sub_69E030
BOOL sThemeData::Init(DWORD dwThemeID)
{
    RefCollectionBookTheme* pRefTheme =
        GameReferenceData_FindCollectionBookThemeByID(GetSingleton_CGameReferenceData(), dwThemeID);
    if (!pRefTheme)
    {
        LogPrintf(0x2000001, "Can't find RefCollectionBook_Theme ID : %u", dwThemeID);
        return FALSE;
    }
    m_dwThemeID = pRefTheme->ID;
    DWORD dwWords = pRefTheme->CompleteNum >> 5;
    if (pRefTheme->CompleteNum & 0x1F)
        ++dwWords;
    DWORD dwZero;
    m_vecSlotBits.resize(dwWords, *CollectionBookValue_Init(&dwZero));
    return TRUE;
}

// sub_69E0B0
PC_BLOCK_22C0::PC_BLOCK_22C0()
{
    m_pOwner = NULL;
    m_mapTheme.clear();
}

// sub_69E190
PC_BLOCK_22C0::~PC_BLOCK_22C0()
{
    Release();
}

// sub_69E1F0
BOOL PC_BLOCK_22C0::Init(CGObjPC* pOwner, std::list<CDBRecord*>* pList)
{
    if (!pOwner)
        return FALSE;
    m_pOwner = pOwner;
    return Load(pList);
}

// sub_69E2D0
BOOL PC_BLOCK_22C0::Load(std::list<CDBRecord*>* pList)
{
    for (std::list<CDBRecord*>::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CInstanceCollectionBook* pRecord = (CInstanceCollectionBook*)*it;
        if (!pRecord)
        {
            LogPrintf(0x2000001, "pInstanceCB is NULL!!!");
            return FALSE;
        }
        RefCollectionBookTheme* pRefTheme = GameReferenceData_FindCollectionBookThemeByID(
            GetSingleton_CGameReferenceData(), (DWORD)pRecord->ThemeID);
        if (!pRefTheme)
        {
            LogPrintf(0x1000000,
                      "Can't find ReferenceData. Why have this CollectionBook_Theme ID? "
                      "ThemeID : %u, Character : %s",
                      pRecord->ThemeID, m_pOwner->GetCharName());
            continue;
        }

        sThemeData* pTheme;
        CollectionBookThemeMap::iterator itTheme = m_mapTheme.find((DWORD)pRecord->ThemeID);
        if (itTheme == m_mapTheme.end())
        {
            pTheme = PoolObject_Alloc<sThemeData>();
            if (!pTheme->Init((DWORD)pRecord->ThemeID))
            {
                pTheme->Release();
                LogPrintf(0x2000001, "Failed insert new sThemeData!!!");
                return FALSE;
            }
            m_mapTheme.insert(CollectionBookThemeMap::value_type((DWORD)pRecord->ThemeID, pTheme));
        }
        else
        {
            pTheme = itTheme->second;
        }

        if ((DWORD)pRecord->SlotIndex <= pRefTheme->CompleteNum)
        {
            pTheme->SetSlot((DWORD)pRecord->SlotIndex);
            ++pTheme->m_nItemCount;
        }
        else
        {
            LogPrintf(0x1000000,
                      "SlotIndex is larger than ReferenceData. Why have this Data? ThemeID : %u, "
                      "SlotIndex : %u Character : %s",
                      pRecord->ThemeID, pRecord->SlotIndex, m_pOwner->GetCharName());
        }
    }

    CDBTable* pTable = GetSingleton_CShardDB()->GetTable(TABLE_COLLECTION_BOOK);
    if (pTable)
        CDBObjectList_DetachAndClear(pList, pTable);
    return TRUE;
}

// sub_69E210
void PC_BLOCK_22C0::Release()
{
    m_pOwner = NULL;
    for (CollectionBookThemeMap::iterator it = m_mapTheme.begin(); it != m_mapTheme.end(); ++it)
    {
        if (it->second)
            it->second->Release();
    }
    m_mapTheme.clear();
}

// sub_69E530
void PC_BLOCK_22C0::WriteToStream(CByteStream* pStream, int nMode)
{
    if (nMode != 1)
    {
        BSAssertFail();
        return;
    }
    pStream->Write<DWORD>((DWORD)m_mapTheme.size());
    for (CollectionBookThemeMap::iterator it = m_mapTheme.begin(); it != m_mapTheme.end(); ++it)
    {
        sThemeData* pTheme = it->second;
        if (!pTheme)
        {
            LogPrintf(0x2000001, "ThemeData is NULL! ThemeID : %u, Character : %s", it->first,
                      m_pOwner->GetCharName());
            BSAssertFail();
            m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
            return;
        }
        if (pTheme->m_vecSlotBits.empty())
        {
            LogPrintf(0x2000001, "Size of SlotData is 0! ThemeID : %u, Character : %s", it->first,
                      m_pOwner->GetCharName());
            BSAssertFail();
            m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
            return;
        }
        for (DWORD i = 0; i < pTheme->m_vecSlotBits.size(); ++i)
        {
            if (!pTheme->m_vecSlotBits[i])
                continue;
            DWORD dwBits = pTheme->m_vecSlotBits.at(i);
            pStream->Write<DWORD>(it->first);
            pStream->Write<DWORD>(i);
            pStream->Write<DWORD>(dwBits);
        }
    }
}

// sub_69E790
BOOL PC_BLOCK_22C0::RegisterItem(const char* pszCodeName)
{
    std::string strCodeName(pszCodeName, strlen(pszCodeName));
    const RefCollectionBookItem* pRefItem = (const RefCollectionBookItem*)
        GameReferenceData_FindQuestByName(GetSingleton_CGameReferenceData(), strCodeName);
    strCodeName.clear();
    if (!pRefItem)
    {
        LogPrintf(0x2000001, "Can't find RefCollectionBook_Item CodeName : %s", pszCodeName);
        return FALSE;
    }

    DWORD dwThemeID = pRefItem->ThemeID;
    DWORD dwSlot = pRefItem->SlotIndex;
    sThemeData* pTheme;
    CollectionBookThemeMap::iterator it = m_mapTheme.find(dwThemeID);
    if (it == m_mapTheme.end())
    {
        pTheme = PoolObject_Alloc<sThemeData>();
        if (pTheme->Init(dwThemeID))
            m_mapTheme.insert(CollectionBookThemeMap::value_type(dwThemeID, pTheme));
        else
            pTheme->Release();      // BUG(GS-2053): and used below all the same
    }
    else
    {
        pTheme = it->second;
        if (!pTheme)
        {
            LogPrintf(0x2000001, "Registered instance CollectionBook_Theme is NULL! ThemeID : %u",
                      dwThemeID);
            m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
            return FALSE;
        }
    }

    if (IsSlotSet(dwSlot, &pTheme->m_vecSlotBits))
        return FALSE;
    pTheme->SetSlot(dwSlot);
    ++pTheme->m_nItemCount;

    AQ_CollectionBook* pJob = AQ_CollectionBook::Alloc();
    if (!pJob->Init(GObj_Cast(m_pOwner)->m_dwGameID, (DWORD)m_pOwner->GetID64(), dwThemeID, dwSlot,
                    pRefItem->ItemCodeName.c_str()))
    {
        pJob->ReturnToPool();
        return FALSE;
    }
    return GameDBJob_Post(pJob, 1) != FALSE;
}

// sub_69E9B0
BOOL PC_BLOCK_22C0::IsThemeAccomplishedByName(const char* pszTheme)
{
    std::string strTheme(pszTheme, strlen(pszTheme));
    RefCollectionBookTheme* pRefTheme =
        GameReferenceData_FindCollectionBookTheme(GetSingleton_CGameReferenceData(), strTheme);
    strTheme.clear();
    if (pRefTheme)
        return IsThemeComplete(pRefTheme);
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Theme CodeName! : %s", pszTheme);
    return FALSE;
}

// sub_69EAA0
BOOL PC_BLOCK_22C0::IsThemeAccomplished(DWORD dwThemeID)
{
    RefCollectionBookTheme* pRefTheme =
        GameReferenceData_FindCollectionBookThemeByID(GetSingleton_CGameReferenceData(), dwThemeID);
    if (pRefTheme)
        return IsThemeComplete(pRefTheme);
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Theme ID! : %u", dwThemeID);
    return FALSE;
}

// sub_69EB00
BOOL PC_BLOCK_22C0::IsItemRegisteredByName(const char* pszCodeName)
{
    std::string strCodeName(pszCodeName, strlen(pszCodeName));
    const RefCollectionBookItem* pRefItem = (const RefCollectionBookItem*)
        GameReferenceData_FindQuestByName(GetSingleton_CGameReferenceData(), strCodeName);
    strCodeName.clear();
    if (pRefItem)
        return IsItemSlotRegistered(pRefItem);
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Item CodeName! : %s", pszCodeName);
    return FALSE;
}

// sub_69EC00
BOOL PC_BLOCK_22C0::IsItemRegistered(DWORD dwSlot, DWORD dwThemeID)
{
    RefCollectionBookItem* pRefItem = GameReferenceData_FindCollectionBookItem(
        GetSingleton_CGameReferenceData(), dwThemeID, dwSlot);
    if (pRefItem)
        return IsItemSlotRegistered(pRefItem);
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Item ThemeID : %u, SlotIndex : %u",
              dwThemeID, dwSlot);
    return FALSE;
}

// sub_69EC50
BOOL PC_BLOCK_22C0::IsThemeComplete(const RefCollectionBookTheme* pRefTheme)
{
    if (!pRefTheme)
    {
        LogPrintf(0x2000001, "RefCollectionBook_Theme is NULL!!");
        return FALSE;
    }
    CollectionBookThemeMap::iterator it = m_mapTheme.find(pRefTheme->ID);
    if (it == m_mapTheme.end())
        return FALSE;
    sThemeData* pTheme = it->second;
    if (!pTheme)
    {
        LogPrintf(0x2000001, "Theme Data is NULL!!");
        return FALSE;
    }
    return pTheme->m_nItemCount == pRefTheme->CompleteNum;
}

// sub_69ECE0
BOOL PC_BLOCK_22C0::IsItemSlotRegistered(const RefCollectionBookItem* pRefItem)
{
    if (!pRefItem)
    {
        LogPrintf(0x2000001, "RefCollectionBook_Item is NULL!!");
        BSAssertFail();
        m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
        return FALSE;
    }
    CollectionBookThemeMap::iterator it = m_mapTheme.find(pRefItem->ThemeID);
    if (it == m_mapTheme.end())
        return FALSE;
    // A NULL theme is not checked here.
    return IsSlotSet(pRefItem->SlotIndex, &it->second->m_vecSlotBits);
}

// sub_69EDC0
BOOL PC_BLOCK_22C0::IsSlotSet(DWORD dwSlot, const std::vector<DWORD>* pvecBits)
{
    DWORD dwWord = (dwSlot - 1) >> 5;
    DWORD dwBit = (dwSlot - 1) & 0x1F;
    if (dwWord + 1 <= pvecBits->size())
        return (pvecBits->at(dwWord) & (1 << dwBit)) != 0;
    LogPrintf(0x2000001, "Requested invalid CollectionBook_Item SlotIndex! CharName : %s",
              m_pOwner->GetCharName());
    BSAssertFail();
    m_pOwner->Disconnect(COLLECTION_BOOK_DISCONNECT_REASON);
    return FALSE;
}

// sub_7243E0 (sub_6E46F0 is the map's find: MapFindValue).
int RefMagicOptTables::GetDropGoldMin(DWORD dwLevel)
{
    RefDropGold* pRow = MapFindValue(m_mapDropGold, dwLevel);
    if (!pRow)
        return 0;
    return (int)pRow->GoldMin;
}

int g_nRandLow = 0;

int g_nRandHigh = 0;

// sub_727EF0: FindMagicOptByCodeName, then MagOptEachLevel_FindByID (sub_492730, level 1).
BOOL RefMagicOptTables::IsApplicableByName(const std::string& strName, const RefObjCommonRow* pObj)
{
    RefMagicOptGroupByName* pGroup = FindMagicOptByCodeName(strName);
    if (!pGroup)
        return FALSE;
    RefMagicOptLevel* pLevel = MagOptEachLevel_FindByID(pGroup, 1);
    if (!pLevel)
        return FALSE;
    return pLevel->CountApplicableParams(pObj);
}

// sub_72F410: the draw is made once; vecLevel.at() (loc_492770 throws out_of_range) cannot fail
// inside the size check.
RefMagicOptLevel* RefMagicOptGroupByName::PickLevelByProb() const
{
    g_nRandLow = rand();
    g_nRandHigh = rand();
    DWORD dwDraw = ((DWORD)(g_nRandHigh << 15) | (DWORD)g_nRandLow) % 1000000;
    DWORD dwTotal = 0;
    for (unsigned int i = 0; i < vecLevel.size(); ++i)
    {
        RefMagicOptLevel* pLevel = vecLevel.at(i);
        dwTotal += pLevel->dwProb;
        if (dwDraw <= dwTotal)
            return pLevel;
    }
    return NULL;
}

BOOL __stdcall AddMagicOptions(const RefObjItem* pRefItem, CInstanceItem* pItem,
                               const ITEM_OPTION_BLOCK* pBlock)
{
    if (!pRefItem)
    {
        LogPrintf(0x2000000, "_AddMagicOptions() pRefItem is Null Pointer Error");
        BSAssertFail();
    }
    if (!pItem)
    {
        LogPrintf(0x2000000, "_AddMagicOptions() pItem is Null Pointer Error");
        BSAssertFail();
    }
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->MagParamNum, (BYTE)0, 5);

    DWORD dwFlags = 0;
    if (pBlock)
        dwFlags = pBlock->dwFlags;
    WORD wTypeID = pRefItem->TypeID;
    BOOL bEquip = (wTypeID & 2) == 0 && (wTypeID & 0x1C) == 0x0C && (wTypeID & 0x60) == 0x20;
    if (!(bEquip && pRefItem->Rarity == 2) && !(dwFlags & 2))
    {
        // Without given parameters about 70 % of the other items get no magic option.
        if (rand() % 101 > 30)
            return FALSE;
    }

    int nMax = pRefItem->MaxMagicOptCount;
    int nNum = RollMagicOptCount(nMax);

    // g_aMagOptEachLevelTable[Country].find(TID3 | TID4 << 16)
    DWORD dwKey = ((wTypeID & 0xF800) << 5) | ((wTypeID >> 7) & 0x0F);
    if (pRefItem->Country >= MAGOPT_EACH_LEVEL_TABLE_COUNT)
        BSAssertFail();
    MagOptEachLevelTable& table = g_aMagOptEachLevelTable[pRefItem->Country];
    MagOptEachLevelTable::iterator itSlots = table.find(dwKey);
    if (itSlots == table.end())
        return FALSE;
    MagOptEachLevelSlots* pSlots = &itSlots->second;
    if (!pSlots)
        return FALSE;

    // The slots already used; only the first set is used (the original constructs and
    // destroys an array of two).
    std::set<int> asetUsed[2];
    BOOL bFromBlock = dwFlags & 2;
    int nAdded = 0;
    if (bFromBlock)
        nNum = pBlock->byMagParamNum;
    if (nNum < 0 || nNum > 12)
    {
        LogPrintf(0x2000001, "Item's MagParamNum(%d) is out of range!", nNum);
        BSAssertFail();
    }

    for (int i = 0; i < nNum; ++i)
    {
        std::vector<RefMagicOptGroupByName*>& vecGroup = pSlots->avecGroup[0];
        if (vecGroup.empty())
            continue;
        DWORD dwSize = (DWORD)vecGroup.size();

        DWORD dwIndex = 0;
        RefMagicOptGroupByName* pGroup = NULL;
        RefMagicOptLevel* pLevel = NULL;
        DWORD dwBlockValue = 0;
        if (bFromBlock)
        {
            // The given parameter: ID in the low, value in the high DWORD.
            __int64 nParam = pBlock->anMagParam[i];
            dwBlockValue = (DWORD)(nParam >> 32);
            if (!RefData_FindAssignedMagicOptEntry((WORD)nParam, pRefItem, pGroup, pLevel,
                                                   dwIndex))
                continue;
        }
        else
        {
            dwIndex = rand() % dwSize;
        }

        if (asetUsed[0].find((int)dwIndex) != asetUsed[0].end())
            continue;
        if (!bFromBlock)
        {
            pGroup = vecGroup.at(dwIndex);
            pLevel = pGroup->PickLevelByProb();
        }
        if (!pLevel)
            continue;
        if (pLevel->pDesc->m_dwCode == 'nrep')
        {
            // BUG(GS-1670): the slot is retried; with given parameters the same 'pern' entry is
            // read again and the loop never ends.
            --i;
            continue;
        }
        if (!pLevel->CountApplicableParams(pRefItem))
            continue;
        if ((int)pLevel->MLevel >= 0xFFFF)
            BSAssertFail();
        WORD wID = pLevel->ID;
        DWORD dwValue;
        if (bFromBlock)
        {
            if (!MagOptEachLevel_IsValueInRange(pGroup, dwBlockValue, pLevel->MLevel))
            {
                // The parameters set so far stay; MagParamNum stays 0.
                BSAssertFail();
                return FALSE;
            }
            dwValue = dwBlockValue;
        }
        else
        {
            dwValue = pLevel->pDesc->Random();
        }
        pItem->SetMagParam(nAdded, ((__int64)dwValue << 32) | wID);
        ++nAdded;
        asetUsed[0].insert((int)dwIndex);
    }

    if (nAdded > 12)
        BSAssertFail();
    int nLimit = nMax;
    if (bFromBlock && pBlock)
        nLimit = pBlock->byMagParamNum;
    if (nAdded > nLimit)
    {
        BSAssertFail();
        nAdded = nLimit;
    }
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->MagParamNum, (BYTE)nAdded, 5);
    return TRUE;
}

// sub_6A0C30
RefCollectionBookTheme* GameReferenceData_FindCollectionBookTheme(CGameReferenceData* pRef,
                                                                  const std::string& strName)
{
    CReferenceData::RefCollectionBookThemeMap& map =
        ((CReferenceData*)pRef)->m_mapCollectionBookTheme;
    CReferenceData::RefCollectionBookThemeMap::iterator it = map.find(strName);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_6A0DD0
RefCollectionBookTheme* GameReferenceData_FindCollectionBookThemeByID(CGameReferenceData* pRef,
                                                                      DWORD dwThemeID)
{
    CReferenceData::RefCollectionBookThemeByIDMap& map =
        ((CReferenceData*)pRef)->m_mapCollectionBookThemeByID;
    CReferenceData::RefCollectionBookThemeByIDMap::iterator it = map.find(dwThemeID);
    if (it == map.end())
        return NULL;
    return it->second;
}

// sub_6A0B30
RefCollectionBookItem* GameReferenceData_FindCollectionBookItem(CGameReferenceData* pRef,
                                                                DWORD dwThemeID, DWORD dwSlot)
{
    RefCollectionBookTheme* pTheme = GameReferenceData_FindCollectionBookThemeByID(pRef, dwThemeID);
    if (!pTheme)
        return NULL;
    if ((DWORD)(pTheme->vecItem.size() - 1) < dwSlot || dwSlot < 1)
        return NULL;
    return pTheme->vecItem.at(dwSlot);
}

// ---------------------------------------------------------------------------------------------
// The draws of the drop tables and the item variance (RefItemDrop.obj of the game server)

// sub_724400: the inlined (rand2 << 15 | rand1) % 1000000 draw (g_nRandLow / g_nRandHigh),
// then the rows in key order: the first row whose Prob is not below the draw gives its Level
// (clamped to 1 .. 8) - 1. A missing row value, a Prob of 1000000 or more before the draw is
// reached and the end of the map give 0.
int RefMagicOptTables::PickDropOptLevel()
{
    g_nRandLow = rand();
    g_nRandHigh = rand();
    DWORD dwDraw = ((DWORD)g_nRandLow | (DWORD)(g_nRandHigh << 15)) % 1000000;
    for (DropOptLevelSelMap::iterator it = m_mapDropOptLevelSel.begin();
         it != m_mapDropOptLevelSel.end(); ++it)
    {
        const RefDropOptLevelSel* pRow = it->second;
        if (!pRow)
            return 0;
        if (dwDraw <= pRow->Prob)
        {
            int nLevel = pRow->Level;
            if (nLevel < 1)
                return 0;
            if (nLevel >= 8)
                nLevel = 8;
            return nLevel - 1;
        }
        if ((double)pRow->Prob >= 1000000.0)
            return 0;
    }
    return 0;
}

// sub_725820 (__cdecl; sub_725990, sub_726020): the return scroll ITEM_ETC_SCROLL_RETURN_02
// (when it is an item of TypeID2 3) as a new item record of the table (InitData, RefItemID,
// Data 1) at the end of the list. Nothing without the reference object.
void ItemDrop_AddReturnScroll(CDBTable* pTable, CDBRecordList* pList)
{
    const BYTE* pRef;
    {
        std::string strCodeName("ITEM_ETC_SCROLL_RETURN_02");
        pRef = GameReferenceData_FindObjByCodeName(GetSingleton_CGameReferenceData(),
                                                    strCodeName);
    }
    if (!pRef)
        return;
    const RefObjCommon* pRefObj = (const RefObjCommon*)pRef;
    WORD wTypeID = pRefObj->TypeID;
    if ((wTypeID & 2) || (wTypeID & 0x1C) != 0x0C || (wTypeID & 0x60) != 0x60)
        return;
    CInstanceItem* pItem = static_cast<CInstanceItem*>(pTable->CreateRecord());
    pItem->InitData();
    pItem->SetColumn(&InstanceItemData::RefItemID, pRefObj->ID);
    pItem->SetColumn(&InstanceItemData::Data, 1);
    pList->push_back(pItem);
}

// sub_728EB0 (__thiscall block; sub_727590): 1 when the block gives no variance (bit 0 of the
// flags; no block counts as none), else 0 after an assert.
int ItemOptionBlock_CheckNoVariance(const ITEM_OPTION_BLOCK* pBlock)
{
    DWORD dwFlags = 0;
    if (pBlock)
        dwFlags = pBlock->dwFlags;
    if (!(dwFlags & 1))
        return 1;
    BSAssertFail();
    return 0;
}

// sub_729280 (sub_7286C0, sub_7289E0, sub_728D50): the smallest of three rand() / 32767 draws
// (starting from 1.0); a result above 1.0 asserts.
float ItemVariance_RandLow()
{
    float fMin = 1.0f;
    for (int i = 3; i != 0; --i)
    {
        float fDraw = (float)((double)rand() / 32767.0);
        if (fMin > fDraw)
            fMin = fDraw;
    }
    if (fMin > 1.0)
        BSAssertFail();
    return fMin;
}

// sub_728ED0 (stat in al, range in esi; sub_7286C0, sub_7289E0): the part byStat / 31 of the
// range's width; the width goes through __int64 and unsigned int (truncated). A range with L
// above U asserts and is used anyway.
float ItemVariance_ScaleRange(BYTE byStat, const RefObjItemRange* pRange)
{
    float fScale = (float)((double)byStat / 31.0);
    if (pRange->L > (double)pRange->U)
        BSAssertFail();
    return (float)((double)(unsigned int)(__int64)(pRange->U - pRange->L) * fScale);
}

// sub_728D50 (block in eax, record in esi; sub_727590): the variance of an item with two
// stats: the block's variance when its bit 0 is set, else the two 5-bit stats from
// ItemVariance_RandLow * 31 ORed into bits 0 .. 4 and 5 .. 9 (both draws are made first). Then
// Data 1. Returns 1.
int ItemVariance_InitTwoStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem)
{
    DWORD dwFlags = 0;
    if (pBlock)
        dwFlags = pBlock->dwFlags;
    if (dwFlags & 1)
    {
        pItem->SetColumn(&InstanceItemData::Variance, pBlock->nVariance);
    }
    else
    {
        BYTE byStat1 = (BYTE)(int)(ItemVariance_RandLow() * 31.0);
        double dDraw2 = ItemVariance_RandLow();
        pItem->SetColumn(&InstanceItemData::Variance,
                         pItem->Variance | (__int64)(byStat1 & 0x1F));
        BYTE byStat2 = (BYTE)(int)(dDraw2 * 31.0);
        pItem->SetColumn(&InstanceItemData::Variance,
                         pItem->Variance | ((__int64)(byStat2 & 0x1F) << 5));
    }
    pItem->SetColumn(&InstanceItemData::Data, 1);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// The pool of the themes (LINKGAP pass; no init function, 500 per block, the name from its
// SetName instance 0x69F6C0). Only the game server links this file.
CChunkAllocatorST<sThemeData> sThemeData::s_Pool(NULL, 0, 500,
    "sThemeData");                                                  // 0xD16BD0, initializer 0x69EFF0
