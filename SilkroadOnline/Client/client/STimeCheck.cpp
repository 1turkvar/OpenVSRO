#include "STimeCheck.h"

// 0x8B0070
STimeCheck::STimeCheck()
{
    dwStartTick = 0;
    dwCount = 0;
    dwInterval = 0;
    dw0C = 0;
    dw10 = 0;
    dw14 = 0;
}

// 0x8B00A0
BOOL STimeCheck::Start(DWORD dwNewInterval)
{
    DWORD dwTick = GetTickCount();
    dwInterval = dwNewInterval;
    dwStartTick = dwTick;
    dwCount = 0;
    if ( 1000 * dwNewInterval / 1440 == 0 )
        return FALSE;
    dw0C = 0;
    dwArmed = 1;
    return TRUE;
}
