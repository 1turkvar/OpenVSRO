#include "SClientSettings.h"
#include <string.h>   // memset

// 0x503360. The strings and timeCheck (0x8B0070) are constructed by their own constructors.
SClientSettings::SClientSettings()
{
    memset(&stGraphicDriverDate, 0, sizeof(stGraphicDriverDate));
    fLodHeightFactor = -0.09f;
    bCheckGraphicDriver = 1;
    fLodHeightBias = 1.3f;
    by12B = 1;
    by129 = 1;
    by12C = 1;
    by12D = 1;
    by12E = 1;
    dw02C = 0;
    bLodDebug = 0;
    bLodDebugTarget = 0;
    n084 = -1;
}
