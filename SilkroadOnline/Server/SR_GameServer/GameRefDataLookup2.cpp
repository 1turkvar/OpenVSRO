#include "SR_GameServer/GameRefDataLookup2.h"

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataMisc.h"
#include "ServerCommon/RefDataShop.h"
#include "ServerCommon/RefDataTeleport.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "SR_GameServer/MapFind.h"

namespace
{

// The game server's reference data starts with CReferenceData.
inline CReferenceData* GameRefData_Base(CGameReferenceData* pRef)
{
    return (CReferenceData*)pRef;
}

// CompareStringA(0x400, 0x10001) == CSTR_EQUAL over the length of the constant for both
// strings: a prefix test.
inline BOOL HasPrefixNoCase(const char* psz, const char* pszPrefix)
{
    int nLength = lstrlenA(pszPrefix);
    return CompareStringA(0x400, 0x10001, psz, nLength, pszPrefix, nLength) == CSTR_EQUAL;
}

}

// sub_4CC460. The loop counts the entries itself (at most the size of the map).
const BYTE* GameReferenceData_FindEventZoneByName(CGameReferenceData* pRef,
                                                  const std::string& strName)
{
    CReferenceData::RefEventZoneMap& map = GameRefData_Base(pRef)->m_mapEventZone;
    size_t nCount = map.size();
    size_t nIndex = 0;
    CReferenceData::RefEventZoneMap::iterator it = map.begin();
    while (nIndex < nCount)
    {
        const RefEventZoneRow* pZone = it->second;
        const char* pszName = strName.c_str();
        int nNameLength = lstrlenA(pszName);
        const char* pszZone = pZone->CodeName128.c_str();
        if (CompareStringA(0x400, 0x10001, pszZone, lstrlenA(pszZone), pszName, nNameLength) ==
            CSTR_EQUAL)
        {
            return (const BYTE*)pZone;
        }
        ++nIndex;
        ++it;
    }
    return NULL;
}

// sub_4CC5A0
void InstanceQuot_SetCurStockAmount(CInstanceQuot* pRecord, int nAmount)
{
    pRecord->SetColumn(&InstanceQuotData::CurStockAmount, nAmount);
}

// sub_4CC780. BUG(GS-611): only the first four characters are compared ("LOSE..." matches).
BOOL RefGachaCode_IsLose(const RefGachaCode* pCode)
{
    return HasPrefixNoCase(pCode->CodeName128.c_str(), "LOSE");
}

// sub_4CCA10 (the constant "WIN" 0xAEFCCC). BUG(GS-611): a prefix test as RefGachaCode_IsLose.
BOOL RefGachaCode_IsWin(const RefGachaCode* pCode)
{
    return HasPrefixNoCase(pCode->CodeName128.c_str(), "WIN");
}

// sub_4CC5D0. The lookups are MapFindValue instances (sub_4CC650 the gacha codes, sub_4CC7C0 the
// reward sets).
const RefGachaItemSetRow* GameReferenceData_RollLoseReward(CGameReferenceData* pRef,
                                                           DWORD dwKey, WORD wRoll)
{
    if (wRoll >= 10000)
        BSAssertFail();
    CReferenceData* pData = GameRefData_Base(pRef);
    const RefGachaCode* pCode = MapFindValue(pData->m_mapGachaCode, dwKey);
    if (!pCode)
        return NULL;
    if (!RefGachaCode_IsLose(pCode))
        return NULL;
    CReferenceData::RefWinLoseRewardSetMap* pSet = MapFindValue(pData->m_mapWinLoseReward, dwKey);
    if (!pSet)
        return NULL;
    CReferenceData::RefWinLoseRewardSetMap::iterator it = pSet->lower_bound(wRoll);
    return it->second;
}

// sub_4CC9D0 (sub_4CC650, sub_4CCA10, sub_4CC7C0, then the find sub_4CCA50 of the set)
const RefGachaItemSetRow* GameReferenceData_FindWinReward(CGameReferenceData* pRef, DWORD dwKey,
                                                          DWORD dwItemKey)
{
    CReferenceData* pData = GameRefData_Base(pRef);
    const RefGachaCode* pCode = MapFindValue(pData->m_mapGachaCode, dwKey);
    if (!pCode)
        return NULL;
    if (!RefGachaCode_IsWin(pCode))
        return NULL;
    CReferenceData::RefWinLoseRewardSetMap* pSet = MapFindValue(pData->m_mapWinLoseReward, dwKey);
    if (!pSet)
        return NULL;
    return MapFindValue(*pSet, dwItemKey);
}

// sub_4CCAA0
const BYTE* GameReferenceData_FindSilkmallEntryByNPC(CGameReferenceData* pRef,
                                                     DWORD dwRefObjID)
{
    CReferenceData::RefShopGroupMap& map = GameRefData_Base(pRef)->m_mapShopGroup;
    for (CReferenceData::RefShopGroupMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        if (it->second->RefNPCID == dwRefObjID)
            return (const BYTE*)it->second;
    }
    return NULL;
}

// sub_4CCB50
int RefTeleport_GetLinkCount(const RefTeleportRow* pTeleport)
{
    return (int)pTeleport->vecLink.size();
}

// 0x4CCB10 (j_STL_vector_Xran_59)
RefTeleLink* RefTeleport_GetLink(const RefTeleportRow* pTeleport, int nIndex)
{
    if (nIndex < 0 || (size_t)nIndex >= pTeleport->vecLink.size())
        return NULL;
    return pTeleport->vecLink[nIndex];
}

// sub_91B900 (checked iterators: find, then the value of the node).
CReferenceData::RefQuestRewardItemGroupMap* CReferenceData::FindQuestRewardItems(DWORD dwQuestID)
{
    RefQuestRewardItemsMap::iterator it = m_mapQuestRewardItems.find(dwQuestID);
    if (it == m_mapQuestRewardItems.end())
        return NULL;
    return it->second;
}

namespace
{

// sub_6BED10 / sub_6BEDB0: upper_bound of the key, one node back (checked decrement), then the
// rows of that node. The ends 0 and ~0 that LoadByItemOptLevelTables inserts keep the node
// valid, so the end branch is not reached with a loaded table.
BOOL RefData_FindItemOptLevelRows(CReferenceData::RefItemOptLevelMap& map, BYTE byOptLevel,
                                  DWORD dwRefItemID,
                                  CReferenceData::RefItemOptLevelVector& vecRow)
{
    unsigned __int64 qwKey = ((unsigned __int64)dwRefItemID << 32) | byOptLevel;
    CReferenceData::RefItemOptLevelMap::iterator it = map.upper_bound(qwKey);
    // BUG(GS-1610): a key without rows takes the rows of the nearest lower key, which can be
    // another option level or another item.
    --it;
    if (it == map.end())
    {
        BSAssertFail();
        return FALSE;
    }
    vecRow = it->second;
    return TRUE;
}

}

// sub_6BED10
BOOL CReferenceData::FindItemOptLevelRows128(BYTE byOptLevel, DWORD dwRefItemID,
                                             RefItemOptLevelVector& vecRow)
{
    return RefData_FindItemOptLevelRows(m_mapItemOptLevel128, byOptLevel, dwRefItemID, vecRow);
}

// sub_6BEDB0
BOOL CReferenceData::FindItemOptLevelRows134(BYTE byOptLevel, DWORD dwRefItemID,
                                             RefItemOptLevelVector& vecRow)
{
    return RefData_FindItemOptLevelRows(m_mapItemOptLevel134, byOptLevel, dwRefItemID, vecRow);
}

// 0x620F30
RefSiegeFortressBattleRank* CReferenceData::GetSiegeFortressBattleRank(BYTE byRank)
{
    if (byRank == 0)
        return NULL;
    return m_vecSiegeFortressBattleRank.at(byRank - 1);
}
