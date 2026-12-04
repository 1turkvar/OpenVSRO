#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SEventZoneAnchorView: the sub-record SEventZoneRuleView::pAnchor points at (unported). Only the
// height CICATStruct::ReadSpawnData puts into the structure's server position is named; no sizeof
// claim.
struct SEventZoneAnchorView
{
    BYTE  reserved_00[0x14];   // +0x00 .. +0x13
    float fHeight;             // +0x14 the y of the structure's place
};

C_ASSERT(offsetof(SEventZoneAnchorView, fHeight) == 0x14);
