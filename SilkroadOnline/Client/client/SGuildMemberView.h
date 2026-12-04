#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SGuildMemberView: the guild member record CCharacterDependentData::FindGuildMember (0x996040,
// unported) / FindGuildMemberByName (0x9960A0) return. Read: the name (CIFMessageBox::SetupMessageBox,
// the name-grant question) and the authority bits (CSOItem::CanUseFortressItem). Typed view; no
// sizeof claim.
struct SGuildMemberView
{
    DWORD    dwMemberId;        // +0x00
    LWString strName;           // +0x04
    BYTE     reserved_20[0x3C]; // +0x20 .. +0x5B
    BYTE     byAuthority;       // +0x5C authority bits (tested against the item's fortress param)
};
C_ASSERT(offsetof(SGuildMemberView, strName) == 0x04);
C_ASSERT(offsetof(SGuildMemberView, byAuthority) == 0x5C);
