#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

struct SEventZoneAnchorView;   // SEventZoneAnchorView.h

// SEventZoneRuleView: a minimal view of the record CGlobalDataManager::FindRecordAt1364 (0x9383E0) returns
// for an event zone (unported record type; the caller passes it through the identity cast 0x750040).
// Only the entry rule and the anchor are named; no sizeof claim.
struct SEventZoneRuleView
{
    // Values of nEntryRule (OnEventZoneObject).
    enum
    {
        RULE_CLOSED      = 0,   // never enterable
        RULE_OPEN        = 1,   // always enterable
        RULE_CONDITION_A = 2,   // closed while the stage conditions A (0x531750) hold
        RULE_CONDITION_AB = 3,  // closed while the stage conditions A or B (0x5317F0) hold
    };

    BYTE  reserved_00[0x3C];   // +0x00 .. +0x3B
    DWORD nEntryRule;          // +0x3C RULE_*
    BYTE  reserved_40[0x9C];   // +0x40 .. +0xDB
    SEventZoneAnchorView* pAnchor;   // +0xDC the anchor of the zone (CICATStruct::ReadSpawnData)
};

C_ASSERT(offsetof(SEventZoneRuleView, nEntryRule) == 0x3C);
C_ASSERT(offsetof(SEventZoneRuleView, pAnchor) == 0xDC);
