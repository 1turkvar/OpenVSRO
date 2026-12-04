#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SGameOptionsView: the display switches of the game options (the block at 0x00EED3C3, returned by
// the inlined accessor 0x4F9D00) that CICharactor reads to decide which names and bars to draw.
// Unported; typed view. No sizeof claim.
struct SGameOptionsView
{
    BYTE reserved_00[0x0B];
    BYTE bHidePickPets;       // +0x0B the other players' TypeID 1/2/3/4 COS are not drawn (CICCos)
    BYTE bShowOwnName;        // +0x0C
    BYTE bShowPlayerNames;    // +0x0D
    BYTE bShowMonsterNames;   // +0x0E monsters and COS
    BYTE bShowNpcNames;       // +0x0F
    BYTE bShowGuildNames;     // +0x10 players of the own guild
    BYTE bShowSiegeIcons;     // +0x11 the siege authority icons over players (CICUser::OnTransformChanged)
    BYTE reserved_12[3];
    BYTE bShowOwnBars;        // +0x15
    BYTE bShowCosBars;        // +0x16
    BYTE bShowPartyBars;      // +0x17
    BYTE bShowTargetBars;     // +0x18 the selected monster
};
C_ASSERT(offsetof(SGameOptionsView, bHidePickPets)   == 0x0B);
C_ASSERT(offsetof(SGameOptionsView, bShowOwnName)    == 0x0C);
C_ASSERT(offsetof(SGameOptionsView, bShowGuildNames) == 0x10);
C_ASSERT(offsetof(SGameOptionsView, bShowSiegeIcons) == 0x11);
C_ASSERT(offsetof(SGameOptionsView, bShowOwnBars)    == 0x15);
C_ASSERT(offsetof(SGameOptionsView, bShowTargetBars) == 0x18);
