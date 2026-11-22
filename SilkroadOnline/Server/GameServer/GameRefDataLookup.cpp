#include "GameServer/GameRefDataLookup.h"

#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataDrop.h"
#include "ServerCommon/ReferenceData.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameInstance.h"
#include "GameServer/MapFind.h"

namespace
{

typedef std::map<std::string, const BYTE*> RefByNameMap;
typedef std::map<DWORD, const BYTE*> RefByIDMap;
typedef std::multimap<DWORD, const BYTE*> RefByIDMultiMap;
typedef std::map<int, std::vector<DWORD>*> RefListByIDMap;
typedef std::vector<const BYTE*> RefVector;
// The parameters of the world references: group name -> parameter record (std::string name
// +0x20, value +0x3C, type +0x58).
typedef std::multimap<std::string, const BYTE*> RefParamMap;

// The records of the map +0xAA4 (0x4C bytes, a code name at +4).
struct REF_AA4_RECORD
{
    DWORD           dw00;           // +00
    std::string     strCodeName;    // +04
    BYTE            ab20[0x2C];     // +20
};
C_ASSERT(sizeof(REF_AA4_RECORD) == 0x4C);
typedef std::map<std::string, std::vector<REF_AA4_RECORD> > RefAA4Map;

template <class T>
inline T& RefData_Member(CGameReferenceData* pRef, DWORD dwOffset)
{
    return *(T*)((BYTE*)pRef + dwOffset);
}

inline const std::string& RefData_String(const BYTE* p, DWORD dwOffset)
{
    return *(const std::string*)(p + dwOffset);
}

// CompareStringA(0x400, dwFlags) == CSTR_EQUAL, the length of psz2 taken first.
inline BOOL IsSameString(const char* psz1, const char* psz2, DWORD dwFlags)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, dwFlags, psz1, n1, psz2, n2) == CSTR_EQUAL;
}

}

// sub_4A1D30
const BYTE* GameReferenceData_FindQuestByName(CGameReferenceData* pRef,
                                              const std::string& strName)
{
    return MapFindValue(RefData_Member<RefByNameMap>(pRef, 0xB7C), strName);
}

// sub_5991A0
const BYTE* GameReferenceData_FindAA4ByName(CGameReferenceData* pRef, const std::string& strName)
{
    RefAA4Map& map = RefData_Member<RefAA4Map>(pRef, 0xAA4);
    RefAA4Map::iterator it = map.find(strName);
    if (it == map.end())
        return NULL;
    return (const BYTE*)&it->second;
}

// sub_5990F0
const BYTE* GameReferenceData_FindAA4Record(CGameReferenceData* pRef, const std::string& strGroup,
                                            const std::string& strName)
{
    const std::vector<REF_AA4_RECORD>* pVec =
        (const std::vector<REF_AA4_RECORD>*)GameReferenceData_FindAA4ByName(pRef, strGroup);
    if (!pVec)
        return NULL;
    for (std::vector<REF_AA4_RECORD>::const_iterator it = pVec->begin(); it != pVec->end(); ++it)
    {
        if (IsSameString(it->strCodeName.c_str(), strName.c_str(), 0x10001))
            return (const BYTE*)&*it;
    }
    return NULL;
}

// sub_4A1F00
const BYTE* GameReferenceData_FindOptionalTeleport(CGameReferenceData* pRef, DWORD dwID)
{
    return MapFindValue(RefData_Member<RefByIDMap>(pRef, 0xA8C), dwID);
}

// sub_4A1ED0
BOOL RefOptionalTeleport_IsLevelInRange(const BYTE* pTeleport, BYTE byLevel)
{
    WORD wMin = *(const WORD*)(pTeleport + 0x2E);
    if (wMin)
    {
        WORD wMax = *(const WORD*)(pTeleport + 0x30);
        if (wMax && (byLevel < wMin || byLevel > wMax))
            return FALSE;
    }
    return TRUE;
}

// sub_4A2030
const BYTE* GameReferenceData_FindA34ByName(CGameReferenceData* pRef, const std::string& strName)
{
    RefVector& vec = RefData_Member<RefVector>(pRef, 0xA34);
    for (RefVector::iterator it = vec.begin(); it != vec.end(); ++it)
    {
        const BYTE* pEntry = *it;
        if (IsSameString(RefData_String(pEntry, 0x04).c_str(), strName.c_str(), 0x10001))
            return pEntry;
    }
    return NULL;
}

// sub_4A21E0
DWORD GameReferenceData_FindFortressIDOfWorld(CGameReferenceData* pRef,
                                              const std::string& strWorldCodeName)
{
    const BYTE* pWorld = GameReferenceData_FindWorldByCodeName(strWorldCodeName, pRef);
    if (!pWorld)
        return 0;
    std::string strFortress("");
    if (!GameReferenceData_GetParamString("REF_SIEGE_FORTRESS", pRef,
                                          RefData_String(pWorld, 0x34), strFortress))
    {
        return 0;
    }
    RefVector& vec = RefData_Member<RefVector>(pRef, 0x9FC);
    for (RefVector::iterator it = vec.begin(); it != vec.end(); ++it)
    {
        const BYTE* pFortress = *it;
        if (IsSameString(RefData_String(pFortress, 0x08).c_str(), strFortress.c_str(), 0x10001))
            return *(const DWORD*)(pFortress + 4);
    }
    return 0;
}

// sub_4A23D0 / sub_4A2490
BOOL GameReferenceData_GetParamString(const char* pszGroup, CGameReferenceData* pRef,
                                      const std::string& strName, std::string& strOut)
{
    std::string strGroup(pszGroup, strlen(pszGroup));
    RefParamMap& params = RefData_Member<RefParamMap>(pRef, 0xABC);
    RefParamMap::iterator itEnd = params.upper_bound(strGroup);
    for (RefParamMap::iterator it = params.lower_bound(strGroup); it != itEnd; ++it)
    {
        const BYTE* pParam = it->second;
        if (IsSameString(RefData_String(pParam, 0x20).c_str(), strName.c_str(), 0) &&
            IsSameString(RefData_String(pParam, 0x58).c_str(), "STRING", 0))
        {
            strOut.assign(RefData_String(pParam, 0x3C), 0, std::string::npos);
            return TRUE;
        }
    }
    return FALSE;
}

// sub_4A25C0
DWORD GameReferenceData_GetObjListValue(const std::string& strCodeName, CGameReferenceData* pRef,
                                        BYTE byIndex)
{
    if (!strCodeName.size() || (BYTE)(byIndex - 1) > 0x6D)
        return 0;
    const BYTE* pObj = GameReferenceData_FindObjByCodeName(pRef, strCodeName);
    if (!pObj)
        return 0;
    RefListByIDMap& lists = RefData_Member<RefListByIDMap>(pRef, 0xA44);
    RefListByIDMap::iterator it = lists.find(*(const int*)(pObj + 0x0C));
    if (it == lists.end() || !it->second)
        return 0;
    return it->second->at(byIndex - 1);
}

// sub_4A2B00
BOOL GameReferenceData_HasA0CValue(CGameReferenceData* pRef, DWORD dwValue, DWORD dwKey)
{
    RefByIDMultiMap& entries = RefData_Member<RefByIDMultiMap>(pRef, 0xA0C);
    std::pair<RefByIDMultiMap::iterator, RefByIDMultiMap::iterator> range =
        entries.equal_range(dwKey);
    for (RefByIDMultiMap::iterator it = range.first; it != range.second; ++it)
    {
        if (*(const DWORD*)(it->second + 8) == dwValue)
            return TRUE;
    }
    return FALSE;
}

// sub_4A2CE0
DWORD RefValueListMap_Get(const std::string& strKey, RefValueListMap* pMap, BYTE byIndex)
{
    RefValueListMap::iterator it = pMap->find(strKey);
    if (it == pMap->end())
        return 0;
    std::vector<DWORD>* pList = it->second;
    // BUG(GS-471): the size is checked against byIndex, the entry read is byIndex - 1: the last
    // entry is never returned and byIndex 0 throws out_of_range.
    if (pList->size() <= byIndex)
        return 0;
    return pList->at(byIndex - 1);
}

// sub_63BBC0
BOOL GameReferenceData_IsFortressRequestNPC(CGameReferenceData* pRef, DWORD dwFortressID,
                                            const std::string& strName)
{
    RefVector& vec = RefData_Member<RefVector>(pRef, 0x9FC);
    RefVector::iterator itEnd = vec.end();
    for (RefVector::iterator it = vec.begin(); it != itEnd; ++it)
    {
        const BYTE* pFortress = *it;
        if (*(const DWORD*)(pFortress + 4) != dwFortressID)
            continue;
        // RefSiegeFortress::RequestNPCName128 (+0xA0)
        if (IsSameString(RefData_String(pFortress, 0xA0).c_str(), strName.c_str(), 0x10001))
            return TRUE;
    }
    return FALSE;
}

// sub_63BCA0
const BYTE* GameReferenceData_FindItemForge(CGameReferenceData* pRef, DWORD dwRefItemID,
                                            DWORD dwFortressID)
{
    RefByIDMultiMap& forges = RefData_Member<RefByIDMultiMap>(pRef, 0xA18);
    std::pair<RefByIDMultiMap::iterator, RefByIDMultiMap::iterator> range =
        forges.equal_range(dwFortressID);
    for (RefByIDMultiMap::iterator it = range.first; it != range.second; ++it)
    {
        if (*(const DWORD*)(it->second + 8) == dwRefItemID)
            return it->second;
    }
    return NULL;
}

// sub_63C1B0
DWORD GameReferenceData_IsSiegeBlessBuff(CGameReferenceData* pRef, DWORD dwRefBuffID)
{
    RefByIDMap& buffs = RefData_Member<RefByIDMap>(pRef, 0xA5C);
    for (RefByIDMap::iterator it = buffs.begin(); it != buffs.end(); ++it)
    {
        if (*(const DWORD*)(it->second + 0xC) == dwRefBuffID)
            return ((DWORD)(DWORD_PTR)it->second & ~0xFFu) | 1;
    }
    return (DWORD)(DWORD_PTR)&buffs & ~0xFFu;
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
    return RefMagicOpt_CountApplicableParams(*pLevel, pObj);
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
