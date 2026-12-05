#include "SGameOptions.h"
#include "CICPlayer.h"      // g_pLocalPlayer (its name effects)
#include "CGInterface.h"   // g_pCGInterface

// 0x78F700 (CGInterface, index SendPacket7402Byte; unported): send the name effect flags byNameEffects.
extern void (__thiscall* CGInterface_SendNameEffects)(CGInterface* pInterface, BYTE byNameEffects); // 0x78F700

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

// 0x5016D0
void SGameOptions::SetBeginnerMark(BYTE bOn)
{
    if ( g_pLocalPlayer->HasNameFlag() == bOn )
        return;
    BYTE byNameEffects = g_pLocalPlayer->GetNameEffects();
    if ( bOn )
        byNameEffects |= CICUser::NAME_FLAG;
    else
        byNameEffects &= ~CICUser::NAME_FLAG;
    CGInterface_SendNameEffects(g_pCGInterface, byNameEffects);
}
