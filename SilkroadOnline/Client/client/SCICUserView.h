#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LWString
#include "SGuildView.h"

// SCICUserView: the fields of the unported CICUser (other players; base of CICPlayer) that
// CICharactor-level code reads after an IsKindOf(CICUser) test; the original downcasts `this` there.
// Every field lies past CICharactor (0x78C). Replace with static_cast<CICUser*> once CICUser is
// ported. No sizeof claim.
struct SCICUserView
{
    BYTE        reserved_000[0x78C];
    DWORD       dwChatLabelLock;   // +0x78C nonzero: CICharactor::ShowChatMessage keeps the label
    BYTE        reserved_790[0x34];
    SGuildView* pGuild;            // +0x7C4 inlined getter 0x9DB0F0 (NULL without a guild)
    BYTE        reserved_7C8[0x1C];
    LWString    strAllianceName;   // +0x7E4 inlined getter 0x9DB100
    BYTE        reserved_800[0x1D];
    BYTE        byUnknown81D;      // +0x81D the client event-zone callback (OnEventZoneObject) tests it against 0xFF
    BYTE        reserved_81E[6];
    BYTE        byFaction;         // +0x824 inlined getter 0x9DB210 (0 / 0xFF = none; 5 = hostile to all)
};
C_ASSERT(offsetof(SCICUserView, dwChatLabelLock) == 0x78C);
C_ASSERT(offsetof(SCICUserView, pGuild)          == 0x7C4);
C_ASSERT(offsetof(SCICUserView, strAllianceName) == 0x7E4);
C_ASSERT(offsetof(SCICUserView, byUnknown81D)    == 0x81D);
C_ASSERT(offsetof(SCICUserView, byFaction)       == 0x824);
