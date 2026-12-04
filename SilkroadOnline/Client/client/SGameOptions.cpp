#include "SGameOptions.h"

// 0x7776C0
SGameOptions::SGameOptions()
{
    for ( int i = 0; i < 9; ++i )
        abOption00[i] = 1;
    bShowOwnName = 1;
    bShowPlayerNames = 1;
    bShowGuildNames = 1;
    bShowNpcNames = 1;
    bShowMonsterNames = 1;
    bWindowed = 0;
    byOption0A = 1;
    bShowSiegeIcons = 1;
    bHidePickPets = 0;
    byOption12 = 0;
    byOption13 = 0;
    bShowOwnBars = 0;
    bShowCosBars = 0;
    bShowPartyBars = 0;
    bShowTargetBars = 0;
    byOption19 = 1;
    byOption1A = 0;
    byOption1B = 1;
    byOption1C = 0;
}
