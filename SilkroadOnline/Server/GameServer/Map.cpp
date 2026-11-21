#include "GameServer/Map.h"

#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/MassiveMsg.h"         // g_pBSNet
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/RefDataTeleport.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"
#include "GameServer/Game.h"
#include "GameServer/GameExtern.h"              // g_wGameServerIndex
#include "GameServer/GameMath.h"
#include "GameServer/GameNet.h"                 // GameMsg_Alloc
#include "GameServer/GameServerExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/GObj.h"
#include "GameServer/GObjPC_TailHelpers.h"      // Msg_WriteWordByteByte
#include "GameServer/MapFind.h"

// ---------------------------------------------------------------------------------------------
// Provided by the owner of 0xCC387C (g_pCC387C, GameWorldExtern.h; the navigation data):
// slots 1 (+4, the load of the path), 2 (+8, clear), 3 (+0xC), 7 (+0x1C, the event zone
// callback), 9 (+0x24, the object of an event zone: ID, code name, 1) and 26 (+0x68).
// Provided by GS76 (CGameWorld slot 9, +0x24: the world map of the world) and GS10x
// (sub_6A2E20 RefRegionRow::AddEventZone, defined below: the "OBJECT" event zone joins its
// reference region).

BOOL GameObjIDAllocator_Load(CGameObjIDAllocator* pAlloc, int nZero, const char* pszPath,
                             int nOne, int nZero2);
void GameObjIDAllocator_Clear(CGameObjIDAllocator* pAlloc);
void GameObjIDAllocator_Slot3(CGameObjIDAllocator* pAlloc);
void GameObjIDAllocator_SetZoneCallback(CGameObjIDAllocator* pAlloc,
                                        int (__cdecl* pfn)(void*, DWORD, void*));
BYTE* GameObjIDAllocator_CreateZoneObject(CGameObjIDAllocator* pAlloc, DWORD dwZoneID,
                                          std::string* pCodeName, int nOne);
void GameObjIDAllocator_Slot26(CGameObjIDAllocator* pAlloc, int nZero);
void GameWorld_SetWorldMap(CGameWorld* pWorld, CWorldMap* pMap);

namespace
{

// The game worlds of the manager (the map +4, by ID).
typedef std::map<DWORD, CGameWorld*> GameWorldMap;

inline GameWorldMap& GameWorldMgr_GetWorlds(CGameWorldMgr* pMgr)
{
    return *(GameWorldMap*)((BYTE*)pMgr + 4);
}

// The regions of a game world (the object +8 of the world, its map +0xC): the CWorldMap.
inline RegionMap* GameWorld_GetRegionMap(CGameWorld* pWorld)
{
    BYTE* pObj = *(BYTE**)((BYTE*)pWorld + 8);
    return (RegionMap*)(pObj + 0xC);
}

// The server body ID (WORD +8) and the online state (+0xC) of a region.
inline WORD Region_GetBodyID(const CRegion* pRegion)
{
    return *(const WORD*)((const BYTE*)pRegion + 8);
}

inline void Region_SetOnline(CRegion* pRegion, BOOL bOnline)
{
    *(BOOL*)((BYTE*)pRegion + 0xC) = bOnline;
}

// The region data of a world (+0xC set: its server is up).
inline BOOL RegionData_IsOnline(const BYTE* pRegion)
{
    return pRegion && *(const DWORD*)(pRegion + 0xC) == 1;
}

inline BOOL IsEqualNoCase(const char* psz, const char* pszWith)
{
    return CompareStringA(0x400, 0x10001, psz, lstrlenA(psz), pszWith, lstrlenA(pszWith)) ==
           CSTR_EQUAL;
}

// The message 0x3027 of one region: the time of the game (+0x20), then the region's part;
// released (the region only copies it).
void SendRegionTime(CRegion* pRegion, CGame* pGame)
{
    CMsg* pMsg = GameMsg_Alloc(0x3027);
    Msg_WriteWordByteByte((const BYTE*)pGame + 0x20, pMsg);
    Region_WriteTime(pRegion, 1, pMsg);
    pMsg->m_wReadPos = pMsg->m_wWritePos;
    g_pBSNet->ReleaseMsg(pMsg);
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The data 0xCD7DF0

MapDataMap g_mapMapData;

void MAP_DATA_ENTRY::FreeItems()
{
    size_t nCount = vecItem.size();
    for (size_t i = 0; i < nCount; ++i)
    {
        MAP_DATA_ITEM* pItem = vecItem[i];
        if (pItem)
        {
            if (pItem->pBuffer)
            {
                delete[] pItem->pBuffer;
                pItem->pBuffer = NULL;
            }
            delete pItem;
        }
    }
    vecItem.clear();
}

void MapData_Clear()
{
    for (MapDataMap::iterator it = g_mapMapData.begin(); it != g_mapMapData.end(); ++it)
    {
        MAP_DATA_ENTRY* pEntry = it->second;
        pEntry->FreeItems();
        if (pEntry)
            delete pEntry;
    }
    g_mapMapData.clear();
}

MAP_DATA_ENTRY* MapData_Find(WORD wRegionID)
{
    return MapFindValue(g_mapMapData, wRegionID);
}

// The exit function sub_530020: cleared, then the map destroyed.
namespace
{
struct MapDataCleaner
{
    ~MapDataCleaner() { MapData_Clear(); }
};
MapDataCleaner s_MapDataCleaner;
} // namespace

// ---------------------------------------------------------------------------------------------
// CMap

CMap* g_pMap = NULL;

CMap::CMap()
{
}

CMap::~CMap()
{
    Clear();
}

void CMap::Clear()
{
    for (WorldMapMap::iterator it = m_mapWorld.begin(); it != m_mapWorld.end(); ++it)
    {
        CWorldMap* pMap = it->second;
        WORD wWorldID = WorldMap_GetWorldID(pMap);
        CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), wWorldID);
        if (pWorld)
            GameWorld_SetWorldMap(pWorld, NULL);
        else
            BSAssertFail();
        WorldMap_Release(pMap);
    }
    MapData_Clear();
    GameObjIDAllocator_Clear(g_pCC387C);
}

BOOL CMap::Initialize(const char* pszPath)
{
    if (lstrlenA(pszPath) <= 0)
        BSAssertFail();
    GameObjIDAllocator_SetZoneCallback(g_pCC387C, Map_OnEventZoneObject);
    if (!GameObjIDAllocator_Load(g_pCC387C, 0, pszPath, 1, 0) || !CreateWorldMaps())
        return 0;
    GameObjIDAllocator_Slot3(g_pCC387C);
    if (!GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), 1))
        BSAssertFail();
    CWorldMap* pWorld1 = FindWorldMap(1);
    if (!pWorld1)
        BSAssertFail();
    m_itRegion = WorldMap_GetRegions(pWorld1)->begin();
    LogPrintf(0, "Creating Map is completed!!");
    GameObjIDAllocator_Slot26(g_pCC387C, 0);

    // The objects of the event zones (counted, the map is walked in step).
    CReferenceData* pRef = reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData());
    CReferenceData::RefEventZoneMap& zones = pRef->m_mapEventZone;
    size_t nCount = zones.size();
    CReferenceData::RefEventZoneMap::iterator it = zones.begin();
    if (!nCount)
        return 1;
    for (size_t i = 0;;)
    {
        RefTeleportLinkedEvent* pZone = it->second;
        BYTE* pObj = GameObjIDAllocator_CreateZoneObject(g_pCC387C, it->first,
                                                         &pZone->CodeName128, 1);
        pZone->dwDC = (DWORD)pObj;
        if (IsEqualNoCase(pZone->str20.c_str(), "GATE"))
            *(DWORD*)((BYTE*)pZone->dwDC + 44) = 1;
        if (IsEqualNoCase(pZone->str20.c_str(), "OBJECT"))
        {
            CReferenceData* pRef2 =
                reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData());
            RefRegionRow* pRegion = MapFindValue(pRef2->m_mapRegion,
                                                 (DWORD)*(WORD*)((BYTE*)pZone->dwDC + 12));
            if (pRegion)
                pRegion->AddEventZone(pZone);
        }
        ++i;
        ++it;
        if (i >= nCount)
            break;
    }
    return 1;
}

BOOL CMap::CreateWorldMaps()
{
    CGameWorldMgr* pMgr = g_pGameWorldMgr;
    if (!pMgr)
    {
        BSAssertFail();
        pMgr = g_pGameWorldMgr;
    }
    GameWorldMap& worlds = GameWorldMgr_GetWorlds(pMgr);
    WORD wCount = (WORD)worlds.size();
    GameWorldMap::iterator it = worlds.begin();
    if (wCount < 2)
    {
        BSAssertFail();
        return 0;
    }
    for (WORD i = 0;;)
    {
        CGameWorld* pWorld = it->second;
        if (pWorld)
        {
            const RefGameWorld* pRefWorld = (const RefGameWorld*)GameWorld_GetRef(pWorld);
            WORD wWorldID = (WORD)pRefWorld->ID;
            CWorldMap* pMap = WorldMap_New();
            GameWorld_SetWorldMap(pWorld, pMap);
            m_mapWorld.insert(WorldMapMap::value_type(wWorldID, pMap));    // sub_531570
            if (!WorldMap_Create(pMap, wWorldID, (WORD)pRefWorld->WorldMaxCount))
            {
                LogPrintf(0x2000000, "Create Game World Map Failed!!! GAMEWORLDID[%d]",
                          wWorldID);
                return 0;
            }
        }
        ++i;
        ++it;
        if (i >= wCount)
            return 1;
    }
}

BOOL CMap::InitializeStructures()
{
    for (WorldMapMap::iterator it = m_mapWorld.begin(); it != m_mapWorld.end(); ++it)
    {
        if (!WorldMap_InitializeStructures(it->second))
            return 0;
    }
    return 1;
}

CWorldMap* CMap::FindWorldMap(WORD wWorldID)
{
    WorldMapMap::iterator it = m_mapWorld.find(wWorldID);              // sub_5A2090
    if (it == m_mapWorld.end())
        return NULL;
    return it->second;
}

void CMap::OnShardMsg(CMsg* pMsg)
{
    WORD wReadPos = pMsg->m_wReadPos;
    for (WorldMapMap::iterator it = m_mapWorld.begin(); it != m_mapWorld.end(); ++it)
    {
        CWorldMap* pMap = it->second;
        if (!pMap)
        {
            BSAssertFail();
            return;
        }
        if (wReadPos >= 6 && wReadPos <= pMsg->m_nCapacity)
            pMsg->m_wReadPos = wReadPos;
        WorldMap_OnShardMsg(pMap, pMsg);
    }
}

void CMap::OnTimeChanged(BOOL bForced)
{
    CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), 1);
    if (!*(void**)((BYTE*)pWorld + 8))
        BSAssertFail();
    RegionMap* pRegions = GameWorld_GetRegionMap(pWorld);
    if (pRegions->empty())
    {
        LogPrintf(0x2000000, "NO Loaded Region!!!!");
        return;
    }
    if (bForced)
    {
        CMsg* pMsg = GameMsg_Alloc(0x3027);
        if (!g_pGame)
            BSAssertFail();
        Msg_WriteWordByteByte((const BYTE*)g_pGame + 0x20, pMsg);
        for (RegionMap::iterator it = pRegions->begin(); it != pRegions->end(); ++it)
            Region_WriteTime(it->second, 1, pMsg);
        pMsg->m_wReadPos = pMsg->m_wWritePos;
        g_pBSNet->ReleaseMsg(pMsg);
        // BUG(GS-910): the reference count is read after the message went back to the pool.
        if (pMsg->m_lRefCount)
            BSAssertFail();
        return;
    }

    // The next region of the round (the iterator of another map is a checked iterator error).
    if (m_itRegion == pRegions->end())
        m_itRegion = pRegions->begin();
    if (m_itRegion != pRegions->end())
    {
        CRegion* pRegion = m_itRegion->second;
        if (GameRegion_Slot11(pRegion) && Region_IsState4ZeroOrOne(pRegion))
            SendRegionTime(pRegion, GetSingleton_CGame());
    }
    ++m_itRegion;
}

// ---------------------------------------------------------------------------------------------
// The free functions

int __cdecl Map_OnEventZoneObject(void* pZone, DWORD dwArg, void* pObj)
{
    if (!pZone || !pObj)
        return 0;
    if (!g_pGame)
        BSAssertFail();
    return Game_ApplyRef0D0((CGObjChar*)pObj, *(DWORD*)((BYTE*)pZone + 4), dwArg);
}

BOOL Region_IsState4ZeroOrOne(const CRegion* pRegion)
{
    DWORD dwState = *(const DWORD*)((const BYTE*)pRegion + 4);
    if (dwState == 0xFFFFFFFF)
        BSAssertFail();
    dwState = *(const DWORD*)((const BYTE*)pRegion + 4);
    return dwState == 0 || dwState == 1;
}

int Map_SetGameServerOnline(WORD wBodyID, BOOL bOnline)
{
    if (!GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), 1))
        BSAssertFail();
    CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), 1);
    if (!pWorld)
        return 0;
    pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(), 1);
    if (!*(void**)((BYTE*)pWorld + 8))
        BSAssertFail();
    RegionMap* pRegions = GameWorld_GetRegionMap(pWorld);
    int nCount = 0;
    for (RegionMap::iterator it = pRegions->begin(); it != pRegions->end(); ++it)
    {
        CRegion* pRegion = it->second;
        if (Region_GetBodyID(pRegion) == wBodyID)
        {
            Region_SetOnline(pRegion, bOnline);
            ++nCount;
        }
    }
    return nCount;
}

void* Map_FindRegion(DWORD* pdwWorldLayer, WORD wRegionID)
{
    CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(),
                                                *(WORD*)pdwWorldLayer);
    if (!pWorld)
        BSAssertFail();
    void* pRegions = *(void**)((BYTE*)pWorld + 8);
    if (!pRegions)
        BSAssertFail();
    return (void*)GameWorld_FindRegion(pRegions, wRegionID);
}

void Map_FitPlace(GOBJ_PLACE* pPlace2, DWORD* pdwWorldRegion, int nOne, GOBJ_PLACE place)
{
    CGameWorld* pWorld = GameWorldMgr_FindWorld(GetSingleton_CGameWorldMgr(),
                                                *(WORD*)pdwWorldRegion);
    if (!pWorld)
    {
        BSAssertFail();
        return;
    }
    void* pRegions = *(void**)((BYTE*)pWorld + 8);
    if (!pRegions)
        BSAssertFail();
    if (!RegionData_IsOnline(GameWorld_FindRegion(pRegions, place.wRegionID)))
        BSAssertFail();
    // A place on the other side of the dungeon bit is taken as it is.
    if ((pPlace2->wRegionID ^ place.wRegionID) & 0x8000)
    {
        *pPlace2 = place;
        return;
    }
    if (RegionData_IsOnline(GameWorld_FindRegion(pRegions, pPlace2->wRegionID)))
        return;
    if (nOne == 1)
    {
        *pPlace2 = place;
        return;
    }
    // Eight directions at the distance between the two places, from the second place.
    float vOffset[3];
    Region_GetOffsetXZ(vOffset, &place.x, &pPlace2->x, &place.wRegionID, &pPlace2->wRegionID);
    float fDist = Vec3_Length(vOffset);
    for (int i = 0; i < 8; ++i)
    {
        float fAngle = (float)((double)i * 0.7853981852531433);
        GOBJ_PLACE test = *pPlace2;
        test.x = (float)(cos((double)fAngle) * fDist + test.x);
        test.z = (float)(sin((double)fAngle) * fDist + test.z);
        Region_Normalize(&test.x, &test.wRegionID);
        if (RegionData_IsOnline(GameWorld_FindRegion(pRegions, test.wRegionID)))
        {
            *pPlace2 = test;
            return;
        }
    }
    *pPlace2 = place;
    BSAssertFail();
}

void Map_CollectCells(std::vector<void*>* pVec, const GOBJ_PLACE* pPlace,
                      const DWORD* pdwWorldLayer, float fRadius)
{
    pVec->clear();
    if (fRadius >= 1.0f)
    {
        if (fRadius >= 320.0f)
            fRadius = 320.0f;
    }
    else
    {
        fRadius = 1.0f;
    }
    GetSingleton_CMap();
    void* pRegion = Map_FindRegion((DWORD*)pdwWorldLayer, pPlace->wRegionID);
    if (pRegion && *(DWORD*)((BYTE*)pRegion + 0xC) && GameRegion_Slot11(pRegion))
        Region_CollectCells(pRegion, (DWORD*)pdwWorldLayer, pPlace, fRadius, pVec);
}

void Map_RandomOffset(float* pPos, float fRadius, WORD* pwRegionID, float fMin)
{
    if (!(fRadius > 0.000001f))
        return;
    if (fRadius <= 1.0f)
        fRadius = 1.0f;
    float fThird = (float)(fRadius / 3.0);
    int nRoll = rand() % 101;
    float fBase;
    if (nRoll < 70)
        fBase = fThird + fThird;
    else if (nRoll >= 90)
        fBase = 0.0f;
    else
        fBase = fThird;
    float fRand = (float)((double)rand() / 32767.0);
    fRand = fRand * fThird;
    float fDist = fRand + fBase;
    if (fMin > fDist)
        fDist = fMin;
    float fAngle = (float)((double)rand() / 32767.0);
    fAngle = (float)(fAngle * 6.283185482025146 + 0.0);
    pPos[0] = (float)(cos((double)fAngle) * fDist + pPos[0]);
    pPos[2] = (float)(sin((double)fAngle) * fDist + pPos[2]);
    Region_Normalize(pPos, pwRegionID);
}

int GameReferenceData_GetServerRegions(std::vector<DWORD>* pVec, void* pRefData,
                                       int nServerIndex)
{
    if (!pVec->empty())
        BSAssertFail();
    pVec->clear();
    CReferenceData::RefRegionMap& regions = ((CReferenceData*)pRefData)->m_mapRegion;
    size_t nCount = regions.size();
    CReferenceData::RefRegionMap::iterator it = regions.begin();
    for (size_t i = 0; i < nCount; ++it)
    {
        RefRegionRow* pRegion = it->second;
        if (pRegion->AssocServer == nServerIndex)
            pVec->push_back(pRegion->wRegionID);
        ++i;
    }
    return (int)pVec->size();
}

int Map_GetServerRegionsOfWorld(WORD wWorldID, std::vector<DWORD>* pVec)
{
    if (!g_wGameServerIndex)
        BSAssertFail();
    std::vector<DWORD> vecWorld;
    CGameReferenceData* pRefData = GetSingleton_CGameReferenceData();
    if (!GameReferenceData_GetServerRegions(pVec, pRefData, g_wGameServerIndex))
        pVec->clear();
    CReferenceData* pRef = reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData());
    CReferenceData::RefInstanceWorldRegionVector& vecRegion = pRef->m_vecInstanceWorldRegion;
    for (CReferenceData::RefInstanceWorldRegionVector::iterator it = vecRegion.begin();
         it != vecRegion.end(); ++it)
    {
        if ((DWORD)(*it)->WorldID == wWorldID)
            vecWorld.push_back((WORD)(*it)->RegionID);
    }
    // Only the regions of the world stay.
    std::vector<DWORD>::iterator itRegion = pVec->begin();
    while (itRegion != pVec->end())
    {
        if (std::find(vecWorld.begin(), vecWorld.end(), *itRegion) == vecWorld.end())
            itRegion = pVec->erase(itRegion);
        else
            ++itRegion;
    }
    return (int)pVec->size();
}

// sub_6A2E20 (RefRegionRow, ServerCommon/ReferenceData.h; only the game server has it)
void RefRegionRow::AddEventZone(RefTeleportLinkedEvent* pZone)
{
    vecEventZone.push_back(pZone);
}
