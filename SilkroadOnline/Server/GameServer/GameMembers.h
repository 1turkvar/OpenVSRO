#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_set>
#include <vector>

#include "BSLib/BSDebug.h"
#include "GameServer/GameSingleton.h"
#include "GameServer/GameTime.h"
#include "GameServer/OverlappedJobMgr.h"

// The members of CGame that are classes of later parts. Only the size and the calls of the
// game are fixed here; each owner replaces its block with the class.

class CMsg;
// The timer jobs hold pointers to members of CGame, which has two bases: the pointers are
// 8 bytes (function, this adjustment), as in the binary.
class __multiple_inheritance CGame;

// ---------------------------------------------------------------------------------------------
// The game time of the server (CGame + 0x10): CGameTime of GameTime.h.

// ---------------------------------------------------------------------------------------------
// Provided by GS46: the map of the game world (CGame + 0x4C, 0x28 bytes).
class CMap
{
public:
    CMap();                                     // CMap::ctor
    ~CMap();                                    // sub_5303A0
    BOOL Initialize();                          // sub_5304E0
    BOOL InitializeStructures();                // sub_530890
    void Clear();                               // sub_530420 (the singleton in eax)
    // sub_530D60: the time of the regions changed (bForced 1 after a time command).
    void OnTimeChanged(BOOL bForced);
    // sub_530CC0 (0x3809 packets of the shard manager).
    void OnShardMsg(CMsg* pMsg);

    BYTE    m_ab[0x28];
};
C_ASSERT(sizeof(CMap) == 0x28);

// ---------------------------------------------------------------------------------------------
// The object factory (CGame + 0xA0, 0x44 bytes; GObjFactory.cpp): the game IDs of the objects
// and, with g_bGObjCountEnabled set, the object counts of the dump.

// The game ID allocator of the factory (+4, 0x2C bytes; ctor sub_489500, dtor sub_489670).
class CGObjIDAllocator
{
public:
    // sub_489500 (__stdcall): the set, then the last ID 0.
    CGObjIDAllocator()
    {
        m_dwLastID = 0;
    }
    // sub_489670 (__stdcall): the set (sub_48AE70).
    ~CGObjIDAllocator() {}

    // sub_489560 (allocator in edi): the next ID after the last one that is not in use (0
    // skipped after 0xFFFFFFFF), taken.
    DWORD Alloc();

public:
    DWORD                       m_dwLastID;     // +00
    stdext::hash_set<DWORD>     m_setID;        // +04 the IDs in use
};
C_ASSERT(sizeof(stdext::hash_set<DWORD>) == 0x28);
C_ASSERT(sizeof(CGObjIDAllocator) == 0x2C);

class CGObjFactory;
extern CGObjFactory* g_pGObjFactory;    // 0xD6A960

// The counters of the dump (+0x30): items, NPCs (NPC, monster, COS), players, structures and
// skill objects.
enum
{
    GOBJ_COUNT_ITEM = 0,
    GOBJ_COUNT_NPC,
    GOBJ_COUNT_PC,
    GOBJ_COUNT_STRUCT,
    GOBJ_COUNT_SKILLOBJ,
    GOBJ_COUNT_KINDS
};

// vftable 0xAE8228 (slot 0: the scalar deleting destructor 0x489650).
class CGObjFactory : public CGameSingletonT<CGObjFactory, &g_pGObjFactory>
{
public:
    // CGObjFactory::ctor (0x4895C0, __stdcall): the singleton, the allocator, the counters 0.
    CGObjFactory();
    // sub_4896C0: the allocator, then the singleton is cleared.
    virtual ~CGObjFactory();

    // sub_489720 (factory in eax): the last game ID back to 0; always TRUE.
    BOOL Create();

public:
    CGObjIDAllocator    m_IDAllocator;                  // +04
    int                 m_anCount[GOBJ_COUNT_KINDS];    // +30
};
C_ASSERT(sizeof(CGObjFactory) == 0x44);

// ---------------------------------------------------------------------------------------------
// The overlapped job manager of the game (CGame + 0xE4, 0x30 bytes): OverlappedJobMgr.h.

// ---------------------------------------------------------------------------------------------
// Provided by GS4 / GS5: CScheduledCallbacker<CGame> (CGame + 0x2200, 0x14 bytes), the timer
// jobs of the game. A job calls the member of the object every dwInterval milliseconds.
typedef void (CGame::*GAME_TIMER_FN)();

struct GAME_TIMER_JOB
{
    DWORD           dwElapsed;      // +00 0
    DWORD           dwInterval;     // +04 milliseconds
    CGame*          pObject;        // +08
    DWORD           dw0C;           // +0C not set by the game
    GAME_TIMER_FN   pfn;            // +10 (8 bytes: CGame has two bases)
};

class CScheduledCallbacker
{
public:
    CScheduledCallbacker();                     // sub_41BE90
    virtual ~CScheduledCallbacker();            // 0 CScheduledCallbacker_CGame_K::dtor
    // sub_41BF50 (interval in esi): a job of the object (asserts without one).
    void Register(DWORD dwInterval, CGame* pObject, GAME_TIMER_FN pfn);
    // sub_41E690 (the vector +4 in eax): appends the job.
    void AddJob(const GAME_TIMER_JOB& job);
    // CMainProcess_TickTimers (this in ebx): runs the jobs whose time passed.
    void Tick(DWORD dwElapsedMs);

    std::vector<GAME_TIMER_JOB> m_vecJob;       // +04
};
C_ASSERT(sizeof(CScheduledCallbacker) == 0x14);
