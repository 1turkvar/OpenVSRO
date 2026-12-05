#pragma once

#include <windows.h>

// SPartyMemberExtra: the 0x1C-byte value of SPartyInfo::mapMemberExtra (keyed by the player id).
// CCharacterDependentData::AddPartyMember (0x99A2E0) fills it from the member packet (the id, the
// low byte and the two nibbles of byte 2 of one argument, two further arguments);
// RemovePartyMember erases it. The field order inside the value is not pinned yet.
struct SPartyMemberExtra
{
    DWORD dwField00;
    DWORD dwField04;
    DWORD dwField08;
    DWORD dwField0C;
    DWORD dwField10;
    DWORD dwField14;
    DWORD dwField18;
};
C_ASSERT(sizeof(SPartyMemberExtra) == 0x1C);
