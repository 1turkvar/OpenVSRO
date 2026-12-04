#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SGuildMemberView: the guild member record CCharacterDependentData::FindGuildMember (0x996040,
// unported) returns. Only the name is read (CIFMessageBox::SetupMessageBox, the name-grant question).
// Typed view; no sizeof claim.
struct SGuildMemberView
{
    DWORD    dwMemberId;   // +0x00
    LWString strName;      // +0x04
};
C_ASSERT(offsetof(SGuildMemberView, strName) == 0x04);
