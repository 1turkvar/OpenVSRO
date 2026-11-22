#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <vector>

#include "SR_GameServer/GameSingleton.h"

class CMsg;
class CRegion;
class CWorldMap;
struct GOBJ_PLACE;

// Map.cpp: CMap, the map of the game world (CGame + 0x4C, g_pMap 0xD6A968): the world maps of
// the game worlds (CWorldMap, one per world, also set into the world by its slot 9), the load
// of the navigation data through the object 0xCC387C and the round of the region times. The
// free functions of the part: the region of a place, the place fitting, the cells around a
// place, the online state of the regions of a game server.

// ---------------------------------------------------------------------------------------------
// CMap (vftable 0xAF7F88, 0x28 bytes)

typedef std::map<DWORD, CWorldMap*>     WorldMapMap;
typedef std::map<DWORD, CRegion*>       RegionMap;

// The regions by climate ID (CWorldMap +0x20; CMap +0x10 is the same type, sub_531460 /
// sub_530350, not used by CMap).
typedef std::map<DWORD, std::vector<CRegion*> >  ClimateRegionMap;

class CMap;
extern CMap* g_pMap;        // 0xD6A968

// The singleton base sits at +4 (the constructor stores this + 4 - 4); its destructor clears
// g_pMap after the members are destroyed.
class CMap : public CGameSingletonT<CMap, &g_pMap>
{
public:
    // CMap::ctor (0x530240): g_pMap (asserted when already set), then the members.
    CMap();
    // sub_5303A0 (deleting CMap::vf00 0x5302E0): Clear, the members, then g_pMap NULL.
    virtual ~CMap();

    // sub_5304E0 (path in eax): the navigation data of the path, the world maps, the region
    // round from world 1 and the objects of the event zones ("GATE", "OBJECT").
    BOOL Initialize(const char* pszPath);
    // sub_530890 (in eax): slot ... of each world map (sub_53B670); FALSE at the first failure.
    BOOL InitializeStructures();
    // sub_530420 (in eax): the world maps leave their worlds and are released, the data
    // 0xCD7DF0 is cleared, then the navigation data (0xCC387C slot 2).
    void Clear();
    // sub_530D60: the time of the regions of world 1 to their users (0x3027); bForced: all
    // regions (after a time command), else the next region of the round.
    void OnTimeChanged(BOOL bForced);
    // sub_530CC0 (in eax, message in edi; 0x3809 packets of the shard manager): each world map
    // reads the message from the same position.
    void OnShardMsg(CMsg* pMsg);
    // sub_530C10 (world ID in ax, in ecx): the world map, NULL without one.
    CWorldMap* FindWorldMap(WORD wWorldID);

protected:
    // sub_530720 (__stdcall): a world map for each game world (at least two worlds).
    BOOL CreateWorldMaps();

public:
    WorldMapMap                     m_mapWorld;     // +04 by world ID
    ClimateRegionMap                m_map10;        // +10
    RegionMap::iterator             m_itRegion;     // +1C the round of OnTimeChanged (world 1)
    DWORD                           m_dw24;         // +24
};

C_ASSERT(sizeof(WorldMapMap) == 0xC);
C_ASSERT(sizeof(RegionMap::iterator) == 8);
C_ASSERT(sizeof(CMap) == 0x28);

// ---------------------------------------------------------------------------------------------
// The data 0xCD7DF0 (dynamic initializer sub_5301F0, exit sub_530020): entries by region ID,
// each a vector of items with a buffer. Cleared with the map (sub_530070, also by sub_556610).
// Filled from the SimpleDungeonData files by CAINavDataManager::LoadSimpleDungeonData.

struct MAP_DATA_ITEM
{
    DWORD   dw00;           // +00 the count of 12-byte items
    BYTE*   pBuffer;        // +04 delete[]
};

struct MAP_DATA_ENTRY
{
    // sub_555DD0 (__stdcall; AINavDataManager.cpp): the vector, then the region ID.
    MAP_DATA_ENTRY();
    // sub_52FF00 (__stdcall): the items, then the vector.
    ~MAP_DATA_ENTRY() { FreeItems(); }
    // sub_52FF70 (__stdcall): every item and its buffer deleted, the vector emptied.
    void FreeItems();
    // sub_555E20 (entry in ecx, index in edi; AINavDataManager.cpp): a new item for a free
    // index; for a taken one 0 after an assert.
    MAP_DATA_ITEM* SetItem(DWORD dwIndex, DWORD dwCount, BYTE* pBuffer);

    WORD                            wRegionID;      // +00
    WORD                            w02;            // +02 never set
    std::vector<MAP_DATA_ITEM*>     vecItem;        // +04
};

// The key is a WORD (the region ID; the lookup sub_53C210 compares WORDs).
typedef std::map<WORD, MAP_DATA_ENTRY*> MapDataMap;

// sub_530070: every entry (its items first) deleted, the map emptied.
void MapData_Clear();
// sub_53B220 (__stdcall; also inlined in CWorldMap::LoadRegions): the entry of the region ID,
// NULL without one.
MAP_DATA_ENTRY* MapData_Find(WORD wRegionID);
extern MapDataMap g_mapMapData;     // 0xCD7DF0

// ---------------------------------------------------------------------------------------------
// The free functions

// sub_530C70 (__stdcall; g_pMap asserted by the caller): the region of the world / layer, NULL
// without one (GObj.h). sub_530A00: Map_FitPlace (GItem.h). sub_531180: Map_CollectCells
// (GSkillObject.h). sub_530910: Map_SetGameServerOnline (GameServerExtern.h).

// sub_530F40 (__cdecl): the regions of the server (g_wGameServerIndex) in *pVec, then only those
// of the instance world wWorldID are kept; the count.
int Map_GetServerRegionsOfWorld(WORD wWorldID, std::vector<DWORD>* pVec);
// sub_533030 (vector in eax): the IDs of the reference regions of the server index; the count
// (a vector that is not empty is asserted).
int GameReferenceData_GetServerRegions(std::vector<DWORD>* pVec, void* pRefData,
                                       int nServerIndex);
// sub_531240 (position in esi; __stdcall): the position moved by a random distance up to
// fRadius (at least fMin) in a random direction, the region normalized.
void Map_RandomOffset(float* pPos, float fRadius, WORD* pwRegionID, float fMin);
// sub_530180 (region in esi): TRUE when the DWORD +4 of the region is 0 or 1 (-1 asserted).
BOOL Region_IsState4ZeroOrOne(const CRegion* pRegion);
// sub_5301B0 (__cdecl; the callback of 0xCC387C slot 7): an object entered the event zone
// pZone (its +4 the reference ID); Game_ApplyRef0D0.
int __cdecl Map_OnEventZoneObject(void* pZone, DWORD dwArg, void* pObj);

// ---------------------------------------------------------------------------------------------
// CWorldMap (WorldMap.h): these calls of CMap are defined in WorldMap.cpp. The region wrappers
// below are defined in Region.cpp.

CWorldMap* WorldMap_New();                                              // new + sub_53B280
// sub_53B4B0 (map in esi, world ID in eax, WorldMaxCount in ecx): creates the regions; FALSE on
// failure.
BOOL WorldMap_Create(CWorldMap* pMap, WORD wWorldID, WORD wMaxCount);
void WorldMap_Release(CWorldMap* pMap);                                 // sub_53B3E0
BOOL WorldMap_InitializeStructures(CWorldMap* pMap);                    // sub_53B670
void WorldMap_OnShardMsg(CWorldMap* pMap, CMsg* pMsg);                  // sub_53BDB0
WORD WorldMap_GetWorldID(CWorldMap* pMap);                              // WORD +4
RegionMap* WorldMap_GetRegions(CWorldMap* pMap);                        // +0xC
// The region slots 7 (+0x1C: CRegion::SendToLayer, layer 1, the 0x3027 message), 8 (+0x20:
// CRegion::CollectBlocks, the blocks around the place); slot 11 is GameRegion_Slot11 (GObj.h).
void Region_WriteTime(CRegion* pRegion, int nOne, CMsg* pMsg);
void* Region_CollectCells(void* pRegion, DWORD* pdwWorldLayer, const GOBJ_PLACE* pPlace,
                          float fRadius, std::vector<void*>* pVec);
