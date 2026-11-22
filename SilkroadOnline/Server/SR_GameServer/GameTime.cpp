#include "SR_GameServer/GameTime.h"

#include "BSLib/Util/TimeSpan.h"

// sub_427630
CGameTime::CGameTime()
{
    m_wDay = 0;
    m_byHour = 0;
    m_byMinute = 0;
    m_dwUpdateTick = 0;
    m_dwStartTick = 0;
    m_dwLastTick = 0;
    m_dwRate = 0;
    m_dwWrapCount = 0;
    m_qwBaseSeconds = 0;
}

// GetTickCount_wrap_3 (0x427660)
BOOL CGameTime::Start()
{
    m_dwStartTick = GetTickCount();
    m_dwLastTick = 0;
    m_dwWrapCount = 0;
    m_qwBaseSeconds = 0;
    m_dwRate = 30;
    return TRUE;
}

// sub_427690: the base is computed in 32 bits and sign-extended.
BOOL CGameTime::SetTime(WORD wDay, BYTE byHour, BYTE byMinute)
{
    m_dwStartTick = GetTickCount();
    m_dwLastTick = 0;
    m_dwWrapCount = 0;
    int nSeconds = 60 * (byMinute + 60 * (byHour + 24 * wDay));
    m_qwBaseSeconds = (unsigned __int64)(__int64)nSeconds;
    m_dwRate = 30;
    return TRUE;
}

// GetTickCount_wrap_4 (0x4276E0)
void CGameTime::Restart()
{
    DWORD dwNow = GetTickCount();
    if (m_dwStartTick == dwNow)
    {
        if (m_dwLastTick != 0 && m_dwLastTick < m_dwStartTick)
        {
            ++m_dwWrapCount;
            m_dwLastTick = dwNow;
            return;
        }
    }
    else if (m_dwStartTick > dwNow && m_dwLastTick != 0 && m_dwLastTick >= m_dwStartTick)
    {
        dwNow += 0xFFFFFFFF - m_dwLastTick;
        ++m_dwWrapCount;
    }
    m_dwLastTick = dwNow;
}

// sub_427720
void CGameTime::Advance()
{
    DWORD dwNow = GetTickCount();
    DWORD dwSeconds;
    if (m_dwWrapCount != 0)
    {
        if (dwNow == m_dwStartTick && m_dwLastTick < m_dwStartTick)
            dwSeconds = (0xFFFFFFFF / GetTicksPerSecond()) * m_dwWrapCount;
        else if (dwNow > m_dwStartTick)
            dwSeconds = (dwNow - m_dwStartTick) / GetTicksPerSecond()
                        + (0xFFFFFFFF / GetTicksPerSecond()) * m_dwWrapCount;
        else
            dwSeconds = (dwNow - m_dwLastTick - m_dwStartTick - 1) / GetTicksPerSecond()
                        + (0xFFFFFFFF / GetTicksPerSecond()) * m_dwWrapCount;
    }
    else
    {
        if (dwNow == m_dwStartTick && m_dwLastTick < m_dwStartTick)
            dwSeconds = 0xFFFFFFFF / GetTicksPerSecond();
        else if (dwNow >= m_dwStartTick)
            dwSeconds = (dwNow - m_dwStartTick) / GetTicksPerSecond();
        else
            dwSeconds = (dwNow - m_dwLastTick - m_dwStartTick - 1) / GetTicksPerSecond();
    }
    unsigned __int64 qwSeconds = (unsigned __int64)dwSeconds + m_qwBaseSeconds;
    m_byMinute = (BYTE)(qwSeconds / 60 % 60);
    m_byHour = (BYTE)(qwSeconds / 3600 % 24);
    m_wDay = (WORD)(qwSeconds / 86400);
    m_dwUpdateTick = GetTickCount();
}

LONG Timestamp_GetSpan(const TIMESTAMP_STRUCT* pFrom, int nUnit, const TIMESTAMP_STRUCT* pTo)
{
    CDateTime dtFrom(pFrom->year, pFrom->month, pFrom->day, pFrom->hour, pFrom->minute,
                     pFrom->second);
    CDateTime dtTo(pTo->year, pTo->month, pTo->day, pTo->hour, pTo->minute, pTo->second);
    CTimeSpan span = dtTo - dtFrom;
    switch (nUnit)
    {
    case 0:
        return span.GetDays();
    case 1:
        return span.GetTotalHours();
    case 2:
        return span.GetTotalMinutes();
    case 3:
        return span.GetTotalSeconds();
    default:
        return 0;
    }
}
