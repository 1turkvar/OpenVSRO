#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/GameWorld_Siege.h"

// GameWorldSiege.cpp: the members of CGameWorld_Siege (GameWorld.h) ported so far.

// GetTickCount_wrap_7 (0x600D70)
DWORD CGameWorld_Siege::ResetTimers()
{
    for (int i = 0; i < 6; ++i)
    {
        m_aTimer[i].bSet = 0;
        m_aTimer[i].dwTick = 0;
    }
    DWORD dwTick = GetTickCount();
    m_aTimer[0].bSet = 1;
    m_aTimer[0].dwTick = dwTick;
    return dwTick;
}
