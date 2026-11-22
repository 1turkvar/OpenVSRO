#include "GameServer/GameWorldMgr.h"

#include <hash_map>
#include <map>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"     // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/InstanceRecords.h"   // InstanceRecord_IsCOSTypeID4_3or4
#include "ServerCommon/RefDataObj.h"
#include "GameServer/GameExtern.h"          // g_wGameServerIndex, GameWorldMgr_Update
#include "GameServer/GameServerExtern.h"    // GameWorldMgr_FindWorld, GetSingleton_CMap
#include "GameServer/GameWorldExtern.h"     // GameWorldMgr_SpawnMonster, g_pCC387C, GObj_Place
#include "GameServer/GItem.h"               // Map_FitPlace
#include "GameServer/GItemExpendableUse.h"  // GameWorldMgr_Sub5F6C90
#include "GameServer/GObj.h"                // GameObjIDAllocator_ResolveMove
#include "GameServer/Map.h"                 // Map_RandomOffset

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

namespace
{

// The two monsters whose spawns are traced (CompareStringA, case-insensitive).
const char SPAWN_TRACE_NAME1[] = "MOB_RM_WINGTRIBEKNIGHT";
const char SPAWN_TRACE_NAME2[] = "MOB_RM_TAHOMET_ROC";

inline BOOL IsSameName(const char* pszName, const char* pszConst)
{
    int nConst = lstrlenA(pszConst);
    int nName = lstrlenA(pszName);
    return CompareStringA(0x400, 0x10001, pszName, nName, pszConst, nConst) == CSTR_EQUAL;
}

} // namespace

// sub_5F6EB0: byFlags goes to the world slot as the DWORD the callers push (the rewrite's callers
// pass a BYTE). nResultPtr is a DWORD* (1: the place collides).
void* GameWorldMgr_SpawnMonster(GOBJ_PLACE* pPlace, CGameWorldMgr* pMgr, DWORD dwWorldRegion,
                                int nOwner, const BYTE* pRefObj, int nArg6, int nAI,
                                float fAngle, float fRadius, BYTE byFlags, int nArg11,
                                int nResultPtr, float f3, int bNotify)
{
    DWORD* pdwResult = (DWORD*)(INT_PTR)nResultPtr;
    const RefObjCommon* pRef = (const RefObjCommon*)pRefObj;
    if (pdwResult)
        *pdwResult = 0;
    GOBJ_PLACE place = *pPlace;
    GetSingleton_CMap();
    Map_RandomOffset(&place.x, fRadius, &place.wRegionID, 0.0f);
    GetSingleton_CMap();
    Map_FitPlace(&place, &dwWorldRegion, 0, *pPlace);
    BS_ASSERT(place.wRegionID);
    if (!nOwner && !nArg6
        && (!GameObjIDAllocator_Assign(g_pCC387C, pPlace, 0)
            || !GameObjIDAllocator_Assign(g_pCC387C, &place, 0)))
    {
        return NULL;
    }
    if (pRef)
    {
        const char* pszName = pRef->CodeName128.c_str();
        if (IsSameName(pszName, SPAWN_TRACE_NAME1)
            || IsSameName(pRef->CodeName128.c_str(), SPAWN_TRACE_NAME2))
        {
            LogPrintf(0x3000000, "SpawnNPC Skill Engaged [%s]", pRef->CodeName128.c_str());
        }
    }
    DWORD dwMove = GameObjIDAllocator_ResolveMove(g_pCC387C, 0, 1, pPlace, &place, 0, NULL);
    if (dwMove & 0x10000000)
    {
        // The place was refused: only a monster with flags (or a COS of TypeID 1-2-3-3 / 4)
        // stays at the given place.
        if (!(byFlags & 0x0F) && !InstanceRecord_IsCOSTypeID4_3or4(pRef->TypeID))
        {
            // pRef is not checked on this path (the TypeID read above neither).
            if (!Util_StrCmpNoCase(pRef->CodeName128.c_str(), SPAWN_TRACE_NAME1)
                || !Util_StrCmpNoCase(pRef->CodeName128.c_str(), SPAWN_TRACE_NAME2))
            {
                LogPrintf(0x3000000, "Invalid Region at SpanwatNPC [%s]",
                          pRef->CodeName128.c_str());
            }
            return NULL;
        }
        place = *pPlace;
    }
    if (pdwResult && (dwMove & 1))
    {
        *pdwResult = 1;
        return NULL;
    }
    CGameWorld* pWorld = GameWorldMgr_FindWorld(pMgr, (WORD)dwWorldRegion);
    if (!pWorld)
    {
        BSAssertFail();
        return NULL;
    }
    CGObj* pObj = (CGObj*)GameWorld_SpawnObject(pWorld, dwWorldRegion, nOwner, pRefObj, nArg6,
                                                nAI, &place, fAngle, byFlags, nArg11, f3);
    if (pObj && pObj->IsMonster() && bNotify == 1 && pObj->GetMonsterClass() == 3)
    {
        // The spawn notice of a unique monster to the shard manager.
        CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
        pMsg->SetOpcode(0x7808);
        DWORD dwRefObjID = pObj->GetRefObjID();
        WORD wKind = 0x0C05;
        WORD wOpcode = 0x300C;
        pMsg->WriteBytes(&wOpcode, 2);
        pMsg->WriteBytes(&wKind, 2);
        pMsg->WriteBytes(&dwRefObjID, 4);
        GOBJ_PLACE placeObj = GObj_Place(pObj);                     // sub_4115D0
        pMsg->WriteBytes(&placeObj.wRegionID, 2);
        pMsg->WriteBytes(&placeObj.x, 4);
        pMsg->WriteBytes(&placeObj.y, 4);
        pMsg->WriteBytes(&placeObj.z, 4);
        MainProcess_SendToShardManager(pMsg);
    }
    if (pRef)
    {
        if (IsSameName(pRef->CodeName128.c_str(), SPAWN_TRACE_NAME1)
            || !Util_StrCmpNoCase(pRef->CodeName128.c_str(), SPAWN_TRACE_NAME2))
        {
            LogPrintf(0x3000000, "SpawnNPC Skill Done [%s]", pRef->CodeName128.c_str());
        }
    }
    return pObj;
}

BOOL Wicket_IsOnThisServer(CWicket* pWicket)
{
    const BYTE* pObj = *(const BYTE**)((const BYTE*)pWicket + 8);
    return pObj && *(const WORD*)(pObj + 8) == g_wGameServerIndex;
}

// sub_5F8A20: the key goes whole to the siege test and as its low WORD to FindWorld (ax).
DWORD GameWorldMgr_GetSiegeWorldSlot45(CGameWorldMgr* pMgr, DWORD dwWorldKey)
{
    if (GameWorldMgr_IsSiegeWorld(pMgr, (WORD)dwWorldKey) != 1)
        return 0;
    CGameWorld* pWorld = GameWorldMgr_FindWorld(pMgr, (WORD)dwWorldKey);
    if (!pWorld)
    {
        BSAssertFail();
        return 0;
    }
    return GameWorld_Slot45(pWorld);
}
