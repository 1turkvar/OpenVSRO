#include "GameServer/GameWorldMgr.h"

#include <hash_map>
#include <map>

#include "GameServer/GameExtern.h"          // g_wGameServerIndex

namespace
{

typedef stdext::hash_map<std::string, CGameWorld*> GameWorldByCodeNameMap;    // +0x10
typedef std::map<DWORD, void*> GameWorldMap48;                                // +0x48

inline GameWorldByCodeNameMap& GameWorldMgr_CodeNameMap(CGameWorldMgr* pMgr)
{
    return *(GameWorldByCodeNameMap*)((BYTE*)pMgr + 0x10);
}

inline GameWorldMap48& GameWorldMgr_Map48(CGameWorldMgr* pMgr)
{
    return *(GameWorldMap48*)((BYTE*)pMgr + 0x48);
}

inline CBoxOffice* GameWorldMgr_BoxOffice(CGameWorldMgr* pMgr)
{
    return (CBoxOffice*)((BYTE*)pMgr + 0x38);
}

} // namespace

CGameWorld* GameWorldMgr_FindByCodeName(const std::string& strCodeName, CGameWorldMgr* pMgr)
{
    GameWorldByCodeNameMap& map = GameWorldMgr_CodeNameMap(pMgr);
    GameWorldByCodeNameMap::iterator it = map.find(strCodeName);
    if (it == map.end())
        return NULL;
    return it->second;
}

BOOL GameWorldMgr_HasWorld48(CGameWorldMgr* pMgr, WORD wWorldID)
{
    GameWorldMap48& map = GameWorldMgr_Map48(pMgr);
    return map.find((DWORD)wWorldID) != map.end();
}

void* GameWorldMgr_Sub5F8F90(CGameWorldMgr* pMgr, const DWORD* pdwKey)
{
    return BoxOffice_vf06(GameWorldMgr_BoxOffice(pMgr), pdwKey, 0);
}

BOOL Wicket_IsOnThisServer(CWicket* pWicket)
{
    const BYTE* pObj = *(const BYTE**)((const BYTE*)pWicket + 8);
    return pObj && *(const WORD*)(pObj + 8) == g_wGameServerIndex;
}
