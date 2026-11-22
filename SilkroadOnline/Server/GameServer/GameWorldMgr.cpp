#include "GameServer/GameWorldMgr.h"

#include <hash_map>
#include <map>

#include "BSLib/BSDebug.h"
#include "GameServer/GameExtern.h"          // g_wGameServerIndex, GameWorldMgr_Update
#include "GameServer/GameServerExtern.h"    // GameWorldMgr_FindWorld
#include "GameServer/GItemExpendableUse.h"  // GameWorldMgr_Sub5F6C90

namespace
{

typedef stdext::hash_map<std::string, CGameWorld*> GameWorldByCodeNameMap;    // +0x10
typedef std::map<DWORD, void*> GameWorldMap48;                                // +0x48
typedef std::map<DWORD, CGameWorld*> GameWorldByIDMap;                        // +0x04

inline GameWorldByIDMap& GameWorldMgr_WorldMap(CGameWorldMgr* pMgr)
{
    return *(GameWorldByIDMap*)((BYTE*)pMgr + 0x04);
}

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

// sub_5F6B80: an ID 0 or above the world count (+0x0C, the map's size) is asserted like a
// missing world.
CGameWorld* GameWorldMgr_FindWorld(CGameWorldMgr* pMgr, WORD wWorldID)
{
    GameWorldByIDMap& map = GameWorldMgr_WorldMap(pMgr);
    if (wWorldID && (DWORD)wWorldID <= (DWORD)map.size())
    {
        GameWorldByIDMap::iterator it = map.find((DWORD)wWorldID);
        if (it != map.end())
            return it->second;
    }
    BSAssertFail();
    return NULL;
}

// sub_5F6C90: only the low WORD of the position is the world ID.
BOOL GameWorldMgr_Sub5F6C90(CGameWorldMgr* pMgr, DWORD dwWorldRegion)
{
    CGameWorld* pWorld = GameWorldMgr_FindWorld(pMgr, (WORD)dwWorldRegion);
    if (!pWorld)
    {
        BSAssertFail();
        return FALSE;
    }
    return GameWorld_Slot30(pWorld);
}

// sub_5F7390: slot 16 of every world of the map +0x04 (a NULL entry is skipped). eax: the
// iterator's container; the caller ignores it.
void GameWorldMgr_Update(CGameWorldMgr* pMgr)
{
    GameWorldByIDMap& map = GameWorldMgr_WorldMap(pMgr);
    for (GameWorldByIDMap::iterator it = map.begin(); it != map.end(); ++it)
    {
        if (it->second)
            GameWorld_Update(it->second);
    }
}

BOOL Wicket_IsOnThisServer(CWicket* pWicket)
{
    const BYTE* pObj = *(const BYTE**)((const BYTE*)pWicket + 8);
    return pObj && *(const WORD*)(pObj + 8) == g_wGameServerIndex;
}
