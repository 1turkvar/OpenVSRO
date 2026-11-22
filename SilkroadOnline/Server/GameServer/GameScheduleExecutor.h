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
