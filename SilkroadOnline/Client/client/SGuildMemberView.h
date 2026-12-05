#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SGuildMemberView: the guild member record CCharacterDependentData::FindGuildMember (0x996040,
// unported) / FindGuildMemberByName (0x9960A0) return. Read: the name (CIFMessageBox::SetupMessageBox,
// the name-grant question), the authority bits (CSOItem::CanUseFortressItem) and the two numbers
// CIFContributionSlot::SetMember shows. Typed view; no
// sizeof claim.
struct SGuildMemberView
{
    DWORD    dwMemberId;        // +0x00
    LWString strName;           // +0x04
    DWORD    dwRefObjId;        // +0x20 the character model (CNIFMultiLetterSlot: its country's kindred icon)
    BYTE     reserved_24[0x0C]; // +0x24 .. +0x2F
    DWORD    dwDonatedPoints;   // +0x30 the second number of CIFContributionSlot (its 112-pixel column; CNIFContributionSlot control 505)
    BYTE     reserved_34[0x08]; // +0x34 .. +0x3B
    DWORD    dwLevel;           // +0x3C the first number of CIFContributionSlot (its 34-pixel column; CNIFContributionSlot control 504)
    BYTE     reserved_40[0x1C]; // +0x40 .. +0x5B
    BYTE     byAuthority;       // +0x5C authority bits (tested against the item's fortress param)
};
C_ASSERT(offsetof(SGuildMemberView, strName) == 0x04);
C_ASSERT(offsetof(SGuildMemberView, dwRefObjId) == 0x20);
C_ASSERT(offsetof(SGuildMemberView, dwDonatedPoints) == 0x30);
C_ASSERT(offsetof(SGuildMemberView, dwLevel) == 0x3C);
C_ASSERT(offsetof(SGuildMemberView, byAuthority) == 0x5C);
