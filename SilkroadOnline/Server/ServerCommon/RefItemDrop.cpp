#include "ServerCommon/RefDataDrop.h"

#include <math.h>
#include <stdlib.h>

#include <list>

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"   // InstanceItem_IsTypeID
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/ShardDB.h"           // g_pShardDB (the rent info table 0x34)
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "BSNet/NetEngineLog.h"             // NetEngineLog
#include "ServerCommon/RefDataMisc.h"       // RefTID_Is_3_1_13_4
#include "SR_GameServer/EventHandlers.h"    // ItemVariance_*
#include "SR_GameServer/GObj.h"             // TypeID_IsArmor / TypeID_IsShield / TypeID_Is3_1_6
#include "SR_GameServer/GObjPCTokenMap.h"   // ITEM_OPTION_BLOCK

// RefItemDrop.cpp: the game server's part of ServerCommon\RefItemDrop.cpp of the original
// (0x71B880 .. 0x728480 of SR_GameServer): the draws from the drop class entries. The tables
// themselves are built in RefDataDrop.cpp.

// sub_72E140. The body sits in the ShardDB.obj range of the binary (a COMDAT copy of the
// header member; both callers, 0x724120 and 0x7242E0, are in this file). The checked
// iterator's throws (STL_tree_Xinvarg_196) cannot happen.
const RefDropItemAssign* RefDropClassEntry::PickItem() const
{
    if (!dwCount || mapProb.empty())
        return NULL;
    DWORD dwRand = (DWORD)rand() % dwCount;
    std::map<DWORD, RefDropItemAssign>::const_iterator it = mapProb.lower_bound(dwRand);
    if (it == mapProb.end())
    {
        if (mapProb.begin() == mapProb.end())
            return NULL;
        --it;
    }
    return &it->second;
}

// sub_7242E0. The index is tested as a signed int; at() cannot throw inside the size check.
const RefDropItemAssign* RefDropClassEntry::PickFromList(
    const std::vector<RefDropClassEntry>& vecEntry, int nClass)
{
    if (nClass < 0 || vecEntry.empty() || (unsigned int)nClass >= vecEntry.size())
        return NULL;
    const RefDropClassEntry& entry = vecEntry.at(nClass);
    if (entry.mapProb.empty())
        return NULL;
    return entry.PickItem();
}

// sub_72E040 (entry in eax, TypeID pushed; sub_724120): a random item of the TypeID's list of
// mapItem (std::map::find, sub_666520), NULL for an unknown TypeID. rand() % the list size
// (signed); the lists are never empty.
const RefDropItemAssign* RefDropClassEntry::PickItemOfType(DWORD dwTypeID) const
{
    std::map<DWORD, std::vector<RefDropItemAssign*> >::const_iterator it = mapItem.find(dwTypeID);
    if (it == mapItem.end())
        return NULL;
    const std::vector<RefDropItemAssign*>& vecItem = it->second;
    int nCount = (int)vecItem.size();
    unsigned int nIndex = (unsigned int)(rand() % nCount);
    return vecItem.at(nIndex);
}

// sub_724120: the index checks of the fall-back steps are at() (out_of_range for a class that
// steps below 0 inside the first loop, as STL_vector_Xran_250 of the original).
const RefDropItemAssign* RefDropClassSlot::PickItem(int nCountry, int nClass, int nMaxReqLevel,
                                                    int bFallback)
{
    if (nCountry < 0)
    {
        BSAssertFail();
        return NULL;
    }
    if (nCountry >= 3)
    {
        if (nCountry != 3)
        {
            BSAssertFail();
            return NULL;
        }
        nCountry = rand() % 2;
    }
    if (nClass < 0)
        return NULL;
    std::vector<RefDropClassEntry>& vecEntry = aEntry[nCountry];
    if (vecEntry.empty() || (unsigned int)nClass >= vecEntry.size())
        return NULL;
    RefDropClassEntry* pEntry = &vecEntry.at(nClass);
    if (!pEntry->mapProb.size())
    {
        if (bFallback != 1 || nClass <= 0)
            return NULL;
        // BUG(GS-2290): the index can step below 0 (at() throws); a step of 0 never ends.
        while (nClass > 0)
        {
            nClass -= b30;
            if (vecEntry.at(nClass).mapProb.size())
            {
                pEntry = &vecEntry.at(nClass);
                break;
            }
        }
    }
    if (!pEntry || !pEntry->mapProb.size())
        return NULL;
    // Equipment above the level limit makes the next step draw an item of the same TypeID.
    const RefDropItemAssign* pResult = NULL;
    DWORD dwTypeID = 0;
    if (nClass < 0)
        return NULL;
    for (;;)
    {
        if (vecEntry.at(nClass).mapProb.size())
        {
            RefDropClassEntry& entry = vecEntry.at(nClass);
            if (dwTypeID)
                pResult = entry.PickItemOfType(dwTypeID);
            else
                pResult = entry.PickItem();
            if (!pResult)
                return NULL;
            const RefObjCommon* pItem = pResult->pItem;
            WORD wTypeID = pItem->TypeID;
            if (!InstanceItem_IsTypeID(wTypeID, 1) ||
                (int)pItem->ReqLevel[0].Level <= nMaxReqLevel)
            {
                break;
            }
            dwTypeID = wTypeID;
        }
        nClass -= b30;
        if (nClass < 0)
            break;
    }
    if (pResult && (unsigned int)(rand() % 100) <= pResult->dw08)
        return pResult;
    return NULL;
}

// sub_724330 (level in eax, this pushed; sub_6E46F0 is the map's find): the row of the level;
// rand() % 101 above Prob gives 0. The fraction rand() / 32767.0 is stored as a float; the
// span and GoldMin are loaded as unsigned values (x87, rounded by __ftol2_sse).
int RefMagicOptTables::PickDropGold(DWORD dwLevel)
{
    DropGoldMap::iterator it = m_mapDropGold.find(dwLevel);
    if (it == m_mapDropGold.end() || !it->second)
        return 0;
    const RefDropGold* pRow = it->second;
    if ((DWORD)(rand() % 101) > pRow->Prob)
        return 0;
    float fRand = (float)((double)rand() / 32767.0);
    if (pRow->GoldMax < pRow->GoldMin)
        BSAssertFail();
    return (int)((double)(DWORD)(pRow->GoldMax - pRow->GoldMin) * fRand + (double)pRow->GoldMin);
}

// sub_7244F0: the draw's two rand() values are locals (g_nRandLow / g_nRandHigh are not
// written); the rate test is made on floats.
int RefMagicOptTables::PickDropClass(int nSel, DWORD dwKey, float fRate, DWORD dwDivisor)
{
    if (nSel < 0 || nSel >= REF_DROP_CLASS_SEL_COUNT)
        BSAssertFail();
    DropClassSelMap::iterator itSel = m_amapDropClassSel[nSel].find(dwKey);   // sub_6E4810
    if (itSel == m_amapDropClassSel[nSel].end() || !itSel->second)
        return -1;
    const RefDropClassSel* pSel = itSel->second;
    int nLow = rand();
    int nHigh = rand();
    DWORD dwDraw = ((DWORD)(nHigh << 15) | (DWORD)nLow) % (1000000 / dwDivisor);
    float fDiff = (float)(fRate - 1.0);
    fDiff = (float)fabs(fDiff);
    DWORD dwValue;
    if (fDiff <= 0.000001f)
        dwValue = dwDraw;
    else
        dwValue = (DWORD)(__int64)((double)(int)dwDraw / fRate);
    RefDropClassSel::const_iterator it = pSel->lower_bound(dwValue);  // STL_tree_LowerBound_26
    if (it == pSel->end())
        return -1;
    return (int)it->second;
}

// sub_72DF10 (group in eax, object in ecx, kind pushed; sub_7245C0, sub_725990, sub_726900,
// sub_726A70)
const RefCustomizingReservedItemDropEntry* RefObjChar::FindCustomizingDrop(int nGroup,
                                                                           BYTE byKind) const
{
    const RefObjCustomizingDropVector& vecDrop = m_avecCustomizingReservedItemDrop[nGroup];
    int nCount = (int)vecDrop.size();
    for (int i = 0; i < nCount; ++i)
    {
        if ((byKind & 0x0F) == vecDrop.at(i).b00)
            return &vecDrop.at(i);
    }
    return NULL;
}

// sub_72DF90 (the same registers): the group has an entry of the kind.
BOOL RefObjChar::HasCustomizingDrop(int nGroup, BYTE byKind) const
{
    const RefObjCustomizingDropVector& vecDrop = m_avecCustomizingReservedItemDrop[nGroup];
    int nCount = (int)vecDrop.size();
    for (int i = 0; i < nCount; ++i)
    {
        if ((byKind & 0x0F) == vecDrop.at(i).b00)
            return TRUE;
    }
    return FALSE;
}

// sub_72DEE0 (object in ebx, kind pushed): one of the 16 groups has an entry of the kind.
BOOL RefObjChar::HasAnyCustomizingDrop(BYTE byKind) const
{
    for (int nGroup = 0; nGroup < REF_CUSTOMIZING_DROP_GROUP_COUNT; ++nGroup)
    {
        if (HasCustomizingDrop(nGroup, byKind) == TRUE)
            return TRUE;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// CRefDropData

// The draw globals of the drop code (0xC82580 / 0xC82584; defined in CollectionBook.cpp).
extern int g_nRandLow;
extern int g_nRandHigh;

// sub_724A00
void CRefDropData::AddAssignedItemDrop(RefMagicOptTables* pTables, CDBTable* pItemTable,
                                       const RefObjChar* pMonster,
                                       std::list<CInstanceItem*>* pList, unsigned int nMax)
{
    const RefObjAssignedDropVector& vecDrop = pMonster->m_vecAssignedItemDrop;
    int nEntries = (int)vecDrop.size();
    for (int i = 0; i < nEntries; ++i)
    {
        const RefMonsterAssignedItemDropEntry& entry = vecDrop.at(i);
        if (!entry.RefItemID)
            continue;
        int nDraws = entry.DropAmountMin + rand() % (entry.DropAmountMax - entry.DropAmountMin + 1);
        for (int nDraw = 0; nDraw < nDraws; ++nDraw)
        {
            if (pList->size() >= nMax)
                break;
            g_nRandLow = rand();
            g_nRandHigh = rand();
            DWORD dwDraw = ((DWORD)g_nRandLow | (DWORD)(g_nRandHigh << 15)) % 1000000;
            if (entry.DropRatio * 1000000.0 < (double)dwDraw)
                continue;

            CInstanceItem* pItem = (CInstanceItem*)pItemTable->CreateRecord();
            if (!pItem)
                BSAssertFail();
            pItem->InitData();
            DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->RefItemID,
                               (int)entry.RefItemID, 0);
            DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, 1, 2);
            DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->OptLevel,
                               entry.OptLevel, 3);

            // MagParamNum is read once: every option of the entry goes to the same slot.
            BYTE byFirst = pItem->MagParamNum;
            for (unsigned int nOpt = 0; nOpt < entry.vecMagicOptID.size(); ++nOpt)
            {
                if (!entry.vecMagicOptID.at(nOpt))
                    continue;
                const RefMagicOptLevel* pLevel =
                    pTables->FindMagicOptLevelEntry(entry.vecMagicOptID.at(nOpt));
                if (!pLevel)
                {
                    BSAssertFail();
                    continue;
                }
                __int64 nParam = ((__int64)entry.vecMagicOptValue.at(nOpt) << 32) | pLevel->ID;
                if (byFirst >= 12)
                    BSAssertFail();
                // BUG(GS-2930): byFirst is not advanced, so each option overwrites the slot of
                // the previous one; MagParamNum stays the old count + 1.
                DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->MagParam[byFirst],
                                   nParam, 5);
                DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->MagParamNum,
                                   (BYTE)(byFirst + 1), 5);
            }

            if (entry.pRentItem)
            {
                if (!g_pShardDB)
                    BSAssertFail();
                if (!pItem->CreatePackedRentInfo(g_pShardDB->GetTable(0x34), entry.pRentItem))
                {
                    LogPrintf(0x2000000,
                              "###%s%s%d### Insert RentItemData Fail!(RefMonID:%d,RefItemID:%d)",
                              "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\ServerCommon\\RefItemDrop.cpp",
                              "CRefDropData::AddAssignedItemDrop", 675, pMonster->ID,
                              entry.RefItemID);
                }
            }
            pItem->m_qwDirty = 0;
            pList->push_back(pItem);
        }
    }
}

// sub_726900
int CRefDropData::SetDropGold(const RefObjChar* pMonster, DWORD dwLevel, BYTE byKind,
                              RefMagicOptTables* pTables, CInstanceItem* pItem)
{
    int nGold = pTables->PickDropGold(dwLevel);
    if (nGold <= 0)
        return 0;
    switch (byKind >> 4)
    {
    case 0:
        nGold = (int)(double)nGold;
        break;
    case 1:
        nGold = (int)((double)nGold * 9.0);
        break;
    default:
        BSAssertFail();
        break;
    }
    BYTE byRarity = byKind & 0x0F;
    if (byRarity == 7)
        nGold *= 4;
    if (pMonster->HasAnyCustomizingDrop(byKind) == TRUE)
    {
        if (pMonster->HasCustomizingDrop(11, byKind) == TRUE)
        {
            const RefCustomizingReservedItemDropEntry* pEntry =
                pMonster->FindCustomizingDrop(11, byKind);
            if (pEntry)
                nGold *= (int)pEntry->adw0C[0];
            if (!nGold)
                return 0;
        }
    }
    else if (byRarity == 3 || byRarity == 8)
    {
        nGold *= 30;
    }
    else if (byRarity == 4)
    {
        nGold *= 4;
    }

    int nSize;
    if (nGold >= 10000)
        nSize = 3;
    else if (nGold >= 1000)
        nSize = 2;
    else
        nSize = 1;
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->RefItemID, nSize, 0);
    if (nGold >= 0x7FFFFFFF)
        BSAssertFail();
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, nGold, 2);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// The white stats of a dropped item (chunk 97; the leaves ItemVariance_RandLow / ScaleRange /
// InitTwoStats and ItemOptionBlock_CheckNoVariance are in CollectionBook.cpp). The column
// setters: Data group 2 (dirty bit 4), Variance group 4 (dirty bit 0x10).

namespace
{

inline void ItemVariance_SetVariance(CInstanceItem* pItem, __int64 nVariance)
{
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Variance, nVariance, 4);
}

inline void ItemVariance_SetData(CInstanceItem* pItem, int nData)
{
    DBRecord_SetColumn(pItem, CInstanceItem::s_TableInfo, pItem->Data, nData, 2);
}

// The stat of the durability in the first five bits (rewrite helper; inlined twice in sub_7286C0
// / sub_7289E0): the variance of the block (Data from its stat), the block's Data, or nStats
// random stats (all drawn first; the first one also gives the Data, unclamped).
int ItemVariance_InitStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                           const RefObjItem* pRef, int nStats)
{
    BYTE byFlags = 0;
    if (pBlock)
        byFlags = (BYTE)pBlock->dwFlags;
    if (byFlags & 1)
    {
        ItemVariance_SetVariance(pItem, pBlock->nVariance);
        float fLow = pRef->Dur.L;
        float fScale = ItemVariance_ScaleRange((BYTE)(pItem->Variance & 0x1F), &pRef->Dur);
        ItemVariance_SetDurability(pRef, pItem, (DWORD)(__int64)(fScale + fLow));
        return 1;
    }
    if (byFlags & 8)
    {
        ItemVariance_SetDurability(pRef, pItem, pBlock->dwData);
        return 1;
    }
    int anStat[7];
    for (int i = 0; i < nStats; ++i)
        anStat[i] = (int)(ItemVariance_RandLow() * 31.0);
    for (int i = 0; i < nStats; ++i)
        ItemVariance_SetVariance(pItem, pItem->Variance | ((__int64)(anStat[i] & 0x1F) << (5 * i)));
    float fLow = pRef->Dur.L;
    ItemVariance_SetData(pItem, (int)(__int64)(ItemVariance_ScaleRange((BYTE)anStat[0],
                                                                       &pRef->Dur) + fLow));
    return 1;
}

}  // namespace

// sub_728470 (reference in eax; record, durability pushed; sub_7286C0, sub_7289E0)
void ItemVariance_SetDurability(const RefObjItem* pRef, CInstanceItem* pItem,
                                DWORD dwDurability)
{
    if (!pRef->IsValidDurability(dwDurability))
        BSAssertFail();
    int nMin = 0;
    int nMax = 0;
    pRef->GetDurabilityRange(nMin, nMax);
    float fMin = (float)(unsigned int)nMin;
    float fMax = (float)(unsigned int)nMax;
    DWORD dwMax = (DWORD)(__int64)fMax;
    DWORD dwMin = (DWORD)(__int64)fMin;
    DWORD dwValue = dwDurability;
    if (dwMin > dwMax)
    {
        NetEngineLog(0x2000001, "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                     (double)dwMin, (double)dwMax,
                     "D:\WORK2005\Source\SilkroadOnline\Server\ServerCommon\RefItemDrop.cpp",
                     3592);
        dwValue = (DWORD)(__int64)fMin;
    }
    if (dwValue >= dwMin)
    {
        if (dwValue >= dwMax)
            dwValue = dwMax;
    }
    else
    {
        dwValue = (DWORD)(__int64)fMin;
    }
    ItemVariance_SetData(pItem, (int)dwValue);
    int nStat = (int)(((double)(unsigned int)pItem->Data - fMin) / (fMax - fMin) * 31.0);
    WORD wTypeID = pRef->TypeID;
    if (TypeID_IsArmor(&wTypeID))
    {
        ItemVariance_SetVariance(pItem, pItem->Variance | (__int64)(nStat & 0x1F));
        return;
    }
    wTypeID = pRef->TypeID;
    if ((!(wTypeID & 2) && (wTypeID & 0x1C) == 0xC && (wTypeID & 0x60) == 0x20
         && (wTypeID & 0x780) == 0x300)
        || TypeID_IsShield(&wTypeID))
    {
        ItemVariance_SetVariance(pItem, pItem->Variance | (__int64)(nStat & 0x1F));
    }
}

// sub_7286C0 (block in eax, record in edi, reference pushed; sub_727590: armors and shields)
int ItemVariance_InitSixStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                              const RefObjItem* pRef)
{
    return ItemVariance_InitStats(pBlock, pItem, pRef, 6);
}

// sub_7289E0 (the same registers; sub_727590: weapons, TypeID 3-1-6)
int ItemVariance_InitSevenStats(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                                const RefObjItem* pRef)
{
    return ItemVariance_InitStats(pBlock, pItem, pRef, 7);
}

// sub_727590 (block in eax, record in ecx, reference pushed; sub_4ED910, sub_6BEA80,
// sub_724E30, sub_725720, sub_726A70)
int ItemVariance_Init(const ITEM_OPTION_BLOCK* pBlock, CInstanceItem* pItem,
                      const RefObjItem* pRef)
{
    if (!pRef)
        return 0;
    WORD wTypeID = pRef->TypeID;
    if ((wTypeID & 2) || (wTypeID & 0x1C) != 0xC || (wTypeID & 0x60) != 0x20)
        return 0;
    ItemVariance_SetVariance(pItem, 0);
    wTypeID = pRef->TypeID;
    if (TypeID_IsArmor(&wTypeID))
        return ItemVariance_InitSixStats(pBlock, pItem, pRef);
    if (TypeID_Is3_1_6(&wTypeID))
        return ItemVariance_InitSevenStats(pBlock, pItem, pRef);
    if (TypeID_IsShield(&wTypeID))
        return ItemVariance_InitSixStats(pBlock, pItem, pRef);
    if (RefObj_IsAccessoryType(wTypeID))
        return ItemVariance_InitTwoStats(pBlock, pItem);
    if (RefTID_Is_3_1_13_4(wTypeID))
        return ItemOptionBlock_CheckNoVariance(pBlock);
    BSAssertFail();
    return 0;
}
