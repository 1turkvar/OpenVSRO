#include <winsock2.h>
#include <windows.h>
#include <stdlib.h>
#include <hash_map>
#include <map>
#include <string>

#include "GameServer/GameExtern.h"
#include "GameServer/GameInstance.h"
#include "GameServer/GameWorldExtern.h"

// The lookups of the game server's reference data (CGameReferenceData, GS121) that the game
// uses: the maps are reached by their offsets until the class is ported.

namespace
{

typedef std::map<DWORD, const BYTE*> RefByIDMap;
typedef stdext::hash_map<std::string, const BYTE*> RefByNameMap;
// The parameters of the world references: group name -> parameter record (name +0x24, value
// +0x40, type +0x5C, std::string each).
typedef std::multimap<std::string, const BYTE*> RefParamMap;

inline const std::string& RefParam_Name(const BYTE* pParam)
{
    return *(const std::string*)(pParam + 0x24);
}

inline const std::string& RefParam_Value(const BYTE* pParam)
{
    return *(const std::string*)(pParam + 0x40);
}

inline const std::string& RefParam_Type(const BYTE* pParam)
{
    return *(const std::string*)(pParam + 0x5C);
}

// CompareStringA(0x400, 0) == CSTR_EQUAL, the length of psz2 taken first.
inline BOOL IsSameString(const char* psz1, const char* psz2)
{
    int n2 = lstrlenA(psz2);
    int n1 = lstrlenA(psz1);
    return CompareStringA(0x400, 0, psz1, n1, psz2, n2) == CSTR_EQUAL;
}

// The body of sub_425370 / sub_4256B0: the first parameter of the group with the name and the
// type; NULL when there is none.
const BYTE* FindParam(CGameReferenceData* pRef, const std::string& strGroup,
                      const std::string& strName, const char* pszType)
{
    RefParamMap& params = *(RefParamMap*)((BYTE*)pRef + 0xABC);
    RefParamMap::iterator itEnd = params.upper_bound(strGroup);
    for (RefParamMap::iterator it = params.lower_bound(strGroup); it != itEnd; ++it)
    {
        const BYTE* pParam = it->second;
        if (IsSameString(RefParam_Name(pParam).c_str(), strName.c_str())
            && IsSameString(RefParam_Type(pParam).c_str(), pszType))
            return pParam;
    }
    return NULL;
}

inline const BYTE* FindByID(CGameReferenceData* pRef, int nOffset, DWORD dwID)
{
    RefByIDMap& map = *(RefByIDMap*)((BYTE*)pRef + nOffset);
    RefByIDMap::iterator it = map.find(dwID);
    if (it == map.end())
        return NULL;
    return it->second;
}

} // namespace

// sub_4252B0 / sub_425370
BOOL GameReferenceData_GetParamFloat(const char* pszName, CGameReferenceData* pRef,
                                     const BYTE* pParams, float* pfValue)
{
    std::string strName(pszName);
    const BYTE* pParam = FindParam(pRef, *(const std::string*)pParams, strName, "FLOAT32");
    if (!pParam)
        return FALSE;
    *pfValue = (float)atof(RefParam_Value(pParam).c_str());
    return TRUE;
}

// sub_4255F0 / sub_4256B0
BOOL GameReferenceData_GetParamInt(const char* pszName, CGameReferenceData* pRef,
                                   const BYTE* pParams, int* pnValue)
{
    std::string strName(pszName);
    const BYTE* pParam = FindParam(pRef, *(const std::string*)pParams, strName, "INT32");
    if (!pParam)
        return FALSE;
    *pnValue = atol(RefParam_Value(pParam).c_str());
    return TRUE;
}

// sub_4257E0 (the map +0x92C)
const BYTE* GameReferenceData_FindWorldRef(CGameReferenceData* pRef, DWORD dwWorldID)
{
    return FindByID(pRef, 0x92C, dwWorldID);
}

// sub_425CD0 (the map +0xD0)
const BYTE* GameReferenceData_Find0D0(CGameReferenceData* pRef, DWORD dwID)
{
    return FindByID(pRef, 0xD0, dwID);
}

// sub_425E30 (the map +0xC3C)
const BYTE* GameReferenceData_FindWorld(CGameReferenceData* pRef, WORD wWorldID)
{
    return FindByID(pRef, 0xC3C, wWorldID);
}

// sub_425E10
DWORD GameReferenceData_GetWorldRefID(WORD wWorldID, CGameReferenceData* pRef)
{
    const BYTE* pWorld = GameReferenceData_FindWorld(pRef, wWorldID);
    if (!pWorld)
        return 0;
    return *(const DWORD*)(pWorld + 8);
}

// sub_426760 (the hash map +0x90 of the code names)
const BYTE* GameReferenceData_FindObjByCodeName(CGameReferenceData* pRef,
                                                const std::string& strCodeName)
{
    RefByNameMap& map = *(RefByNameMap*)((BYTE*)pRef + 0x90);
    RefByNameMap::iterator it = map.find(strCodeName);
    if (it == map.end())
        return NULL;
    return it->second;
}
