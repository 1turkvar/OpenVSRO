#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/NewSchedule/ScheduleExecutor.h"

// GameScheduleExecutor.cpp: CGame_ScheduleExecutor (vftable 0xB07340, 1 slot, 0x18 bytes), the
// game server's schedule executor, the static object g_GameScheduleExecutor (0xD161F4). Its
// dynamic initializer is sub_674D70 (the base constructor sub_674CB0 with the object as a
// constant); the atexit destructor sub_975750 is ~CScheduleExecutor (DeleteAllJobs sub_975890).
// The slot and the other members come with chunk 60 (0x676C90 .. 0x676E30, 0x975B10).

class CGame_ScheduleExecutor : public NewSchedule::CScheduleExecutor
{
public:
    // sub_674D70: the base, then the DWORD +0x14 is cleared.
    CGame_ScheduleExecutor() { m_dw14 = 0; }

    // CGame_ScheduleExecutor::vf00 (0x676C90, chunk 60).
    virtual void Dispatch(NewSchedule::sScheduleInfo& info);                    // 0

public:
    DWORD   m_dw14;         // +14
};

C_ASSERT(sizeof(CGame_ScheduleExecutor) == 0x18);

extern CGame_ScheduleExecutor g_GameScheduleExecutor;

class CMsg;

// ---------------------------------------------------------------------------------------------
// IGame_ScheduleJob (vftable 0xB07310, 11 slots; ctor 0x674ED0, chunk 95): the base of the game
// server's schedule jobs. Slots 0 / 1 are IScheduleJob's, 2 .. 7 pure; 8 .. 10 are empty
// (nullsub_2 0x9371F0, ret 8). Slot 8 gets the start message of the shard manager.

class IGame_ScheduleJob : public NewSchedule::IScheduleJob
{
public:
    IGame_ScheduleJob();                                                        // 0x674ED0

    // 8: the start message of the job (NULL when there is none) and a second value. The base
    // does not set eax; 0 here.
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2)                           // 8
    {
        return 0;
    }
    virtual void OnTickParam(DWORD dwArg1, DWORD dwArg2) {}                     // 9
    virtual void OnEndParam(DWORD dwArg1, DWORD dwArg2) {}                      // 10
};

// ---------------------------------------------------------------------------------------------
// CGameSJ_ChinsTomb (vftable 0xB07438, 11 slots, 0x74 bytes; ctor 0x675430, chunk 95): the
// schedule job of Chin's tomb. The start message carries its two WORDs.

class CGameSJ_ChinsTomb : public IGame_ScheduleJob
{
public:
    CGameSJ_ChinsTomb();                                                        // 0x675430

    // CGameSJ_ChinsTomb::vf02 (0x6754C0): a new job (operator new 0x74), kept in m_pInstance
    // (NULL when new fails). Returns it.
    virtual IScheduleJob* CreateInstance();                                     // 2
    // 0x675400 (folded with SR_ShardManager's IShard_ScheduleJob::DeleteInstance): the running
    // copy is deleted.
    virtual void DeleteInstance()                                               // 3
    {
        NewSchedule::IScheduleJob* pInstance = m_pInstance;
        if (pInstance)
        {
            delete pInstance;
            m_pInstance = NULL;
        }
    }
    virtual BOOL CanBegin() { return TRUE; }                                    // 4 (0x5ECFD0)
    virtual BOOL OnBegin();                                                     // 5 (0x677CF0)
    virtual BOOL OnTick(CDateTime& now) { return TRUE; }                        // 6 (0x677A00)
    virtual void OnEnd(CDateTime& now);                                         // 7 (0x678210)
    // CGameSJ_ChinsTomb::vf08 (0x678590): the two WORDs of the message (CMsg::Read, which pops
    // them from the end when the message reads backwards); without a message the log
    // "ScheduleJob : Msg is NULL - Start(State) %s(Define)" with the code name of the info.
    // Returns the second read's / the log's al.
    virtual BOOL OnBeginMsg(CMsg* pMsg, DWORD dwArg2);                          // 8

public:
    WORD    m_w70;      // +70
    WORD    m_w72;      // +72
};

C_ASSERT(sizeof(CGameSJ_ChinsTomb) == 0x74);
