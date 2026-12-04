#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

#include "BSLib/PoolStl.h"   // LWString

struct SEventZoneAnchorView;   // SEventZoneAnchorView.h

// SEventZoneRuleView: a minimal view of the record CGlobalDataManager::FindRecordAt1364 (0x9383E0) returns
// for an event zone (unported record type; the caller passes it through the identity cast 0x750040).
// Only the entry rule and the anchor are named. The strings are those its destructor 0x7500D0 (via
// 0x750180) releases (CGlobalDataManager::ReleaseAllData deletes the records); sizeof 0xE0 from the
// operator new of LoadData's data type 55.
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

    DWORD    dwValue00;        // +0x00
    LWString strText04;        // +0x04
    LWString strText20;        // +0x20
    DWORD nEntryRule;          // +0x3C RULE_*
    BYTE  reserved_40[0x10];   // +0x40 .. +0x4F
    LWString astrText50[5];    // +0x50 .. +0xDB
    SEventZoneAnchorView* pAnchor;   // +0xDC the anchor of the zone (CICATStruct::ReadSpawnData)
};

C_ASSERT(offsetof(SEventZoneRuleView, nEntryRule) == 0x3C);
C_ASSERT(offsetof(SEventZoneRuleView, astrText50) == 0x50);
C_ASSERT(offsetof(SEventZoneRuleView, pAnchor) == 0xDC);
C_ASSERT(sizeof(SEventZoneRuleView) == 0xE0);
