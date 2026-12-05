#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SFriendInfoView: the friend (messenger contact) record CCharacterDependentData::FindFriend (0x997510,
// unported) returns. Read by CNIFFriendSlot::SetFriend: the name, the character model (its country
// picks the kindred icon) and the online state. Typed view; no sizeof claim.
struct SFriendInfoView
{
    DWORD    dwFriendId;        // +0x00
    LWString strName;           // +0x04
    DWORD    dwRefObjId;        // +0x20 the character model (CGlobalDataManager::FindCharacterDataOnDemand)
    BYTE     byStatus;          // +0x24 0 online ("gil_contact_on"), 1 offline ("gil_contact_off")
};
C_ASSERT(offsetof(SFriendInfoView, strName)    == 0x04);
C_ASSERT(offsetof(SFriendInfoView, dwRefObjId) == 0x20);
C_ASSERT(offsetof(SFriendInfoView, byStatus)   == 0x24);
