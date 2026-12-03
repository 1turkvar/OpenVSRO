#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SPartyMemberView: the fields of a party member record (CCharacterDependentData::
// FindPartyPlayerByName 0x992260) that CICharactor::DrawStatusBars reads. Unported; typed view.
// No sizeof claim.
struct SPartyMemberView
{
    BYTE reserved_00[0x44];
    int  nHealth;             // +0x44
    int  nMaxHealth;          // +0x48
    int  nMana;               // +0x4C
    int  nMaxMana;            // +0x50
};
C_ASSERT(offsetof(SPartyMemberView, nHealth)  == 0x44);
C_ASSERT(offsetof(SPartyMemberView, nMaxMana) == 0x50);
