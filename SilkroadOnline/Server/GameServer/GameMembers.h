#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"

// The members of CGame that are classes of later parts. Only the size and the calls of the
// game are fixed here; each owner replaces its block with the class.

class CMsg;
// The timer jobs hold pointers to members of CGame, which has two bases: the pointers are
// 8 bytes (function, this adjustment), as in the binary.
class __multiple_inheritance CGame;

// ---------------------------------------------------------------------------------------------
// Provided by GS6: the game time of the server (CGame + 0x10, 0x20 bytes).
class CGameTime
{
public:
    CGameTime();                                // sub_427630
    void Start();                               // GetTickCount_wrap_3 (0x427660, in esi)
    void Restart();                             // GetTickCount_wrap_4 (in esi)
    void Advance();                             // sub_427720 (in edi)
    // sub_427690 (edi: the WORD +0x10, esi: the object): sets the hour.
    void SetTime(WORD wValue10, BYTE byHour, BYTE byValue13);

    WORD GetValue10() const                     { return *(const WORD*)(m_ab + 0x10); }
    BYTE GetHour() const                        { return m_ab[0x12]; }
    void SetHourField(BYTE byHour)              { m_ab[0x12] = byHour; }
    BYTE GetValue13() const                     { return m_ab[0x13]; }

    BYTE    m_ab[0x20];
};
C_ASSERT(sizeof(CGameTime) == 0x20);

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
// Provided by GS20: the object factory (CGame + 0xA0, 0x44 bytes).
class CGObjFactory
{
public:
    CGObjFactory();                             // CGObjFactory::ctor
    ~CGObjFactory();                            // sub_4896C0
    BOOL Create();                              // sub_489720 (in eax)

    BYTE    m_ab[0x44];
};
C_ASSERT(sizeof(CGObjFactory) == 0x44);

// ---------------------------------------------------------------------------------------------
// Provided by GS16: the overlapped job manager of the game (CGame + 0xE4, 0x30 bytes).
class COverlappedJobMgr
{
public:
    COverlappedJobMgr();                        // COverlappedJobMgr::ctor
    virtual ~COverlappedJobMgr();               // 0 sub_46F0C0
    void Update();                              // sub_46F1E0 (in edi)
    // sub_46F2D0 (the manager in edi): the answer of the overlapped job with the ID.
    void OnJobResult(DWORD dwJobID, CMsg* pMsg);

    BYTE    m_ab[0x2C];
};
C_ASSERT(sizeof(COverlappedJobMgr) == 0x30);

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
