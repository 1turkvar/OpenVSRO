#pragma once

#include <windows.h>
#include <map>
#include <vector>

#include "SR_GameServer/GameSingleton.h"

class CRefDungeon;
class CAINavDataManager;

extern CAINavDataManager* g_pAINavDataManager;      // 0xD6A974

// The dungeons by region ID (the key is the region ID widened to a DWORD).
typedef std::map<DWORD, CRefDungeon*> RefDungeonMap;

// CAINavDataManager (vftable 0xAF996C, 0x10 bytes; the global object 0xCE21E0, built by the
// dynamic initializer sub_555F80 and destroyed by sub_AD1FA0): the AI navigation data of the
// dungeons (DATA\navmesh\AINavData*.*) and the SimpleDungeonData files of the object regions.
class CAINavDataManager : public CGameSingletonT<CAINavDataManager, &g_pAINavDataManager>
{
public:
    CAINavDataManager();
    // sub_556070 (deleting destructor vf00 0x556000): Release, then the map.
    virtual ~CAINavDataManager();                                                   // 0

    // sub_556550 (thunk sub_556230; manager in eax): every dungeon released and deleted, the
    // map emptied.
    void Release();
    // sub_5560E0 (manager in ebx): every AINavData*.* file of DATA\navmesh; 1 also without
    // files, 0 when a file fails.
    BYTE LoadNavData();
    // sub_556240 (name in ecx; manager pushed): one navigation data file (version 1, the
    // region ID, the block count, the dungeon, a 0 end marker).
    BYTE LoadNavDataFile(const char* pszFileName);
    // sub_556400 (thiscall): a new dungeon for the region; NULL when the region has one.
    CRefDungeon* CreateDungeon(WORD wRegionID, DWORD dwBlockCount);
    // sub_5564F0 (region in ax, manager in ecx): the dungeon of the region, NULL without one.
    CRefDungeon* FindDungeon(WORD wRegionID);
    // sub_556610 (thiscall on the vector; the callers assert the manager before): the
    // AINavData_<region>.DAT file of every region that has no entry in the data 0xCD7DF0 yet,
    // from the offset in its header. 0 on a failure (after an invalid end marker the data
    // 0xCD7DF0 is cleared).
    BYTE LoadSimpleDungeonData(std::vector<WORD>& vecRegionID);

public:
    RefDungeonMap   m_mapDungeon;       // +04
};

C_ASSERT(FIELD_OFFSET(CAINavDataManager, m_mapDungeon) == 0x04);
C_ASSERT(sizeof(CAINavDataManager) == 0x10);

extern CAINavDataManager g_AINavDataManager;        // 0xCE21E0
