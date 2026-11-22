#pragma once

#include <windows.h>
#include <sqltypes.h>

#include "BSLib/BSDebug.h"

// The game time of the server (CGame + 0x10): a game day lasts m_dwRate real minutes (30), one
// game second is 1000 * m_dwRate / 1440 ms. The time is the base in seconds plus the game
// seconds since m_dwStartTick; m_dwWrapCount counts the wraps of GetTickCount that Restart saw.
class CGameTime
{
public:
    // sub_427630
    CGameTime();
    // GetTickCount_wrap_3 (0x427660, object in esi): starts at day 0, 00:00. Returns 1.
    BOOL Start();
    // sub_427690 (day in edi, object in esi): starts at the day / hour / minute. Returns 1.
    BOOL SetTime(WORD wDay, BYTE byHour, BYTE byMinute);
    // GetTickCount_wrap_4 (0x4276E0, object in esi): the last tick and the wrap count.
    void Restart();
    // sub_427720 (object in edi): day, hour and minute of the current tick.
    void Advance();

    WORD GetDay() const                         { return m_wDay; }
    BYTE GetHour() const                        { return m_byHour; }
    BYTE GetMinute() const                      { return m_byMinute; }
    void SetHourField(BYTE byHour)              { m_byHour = byHour; }

private:
    // The milliseconds of a game second (1000 * rate / 1440).
    DWORD GetTicksPerSecond() const             { return 1000 * m_dwRate / 1440; }

public:
    DWORD               m_dwRate;           // +00 real minutes of a game day
    DWORD               m_dwStartTick;      // +04
    DWORD               m_dwLastTick;       // +08
    DWORD               m_dwWrapCount;      // +0C
    WORD                m_wDay;             // +10
    BYTE                m_byHour;           // +12
    BYTE                m_byMinute;         // +13
    DWORD               m_dwUpdateTick;     // +14
    unsigned __int64    m_qwBaseSeconds;    // +18
};

C_ASSERT(FIELD_OFFSET(CGameTime, m_wDay) == 0x10);
C_ASSERT(FIELD_OFFSET(CGameTime, m_dwUpdateTick) == 0x14);
C_ASSERT(FIELD_OFFSET(CGameTime, m_qwBaseSeconds) == 0x18);
C_ASSERT(sizeof(CGameTime) == 0x20);

// sub_47ECA0 (first stamp in eax, unit in ebx, second stamp in edi; sub_4F9820): the time from
// the first to the second stamp (local times) in days (unit 0), total hours (1), total minutes
// (2) or seconds (3); 0 for another unit.
LONG Timestamp_GetSpan(const TIMESTAMP_STRUCT* pFrom, int nUnit, const TIMESTAMP_STRUCT* pTo);
