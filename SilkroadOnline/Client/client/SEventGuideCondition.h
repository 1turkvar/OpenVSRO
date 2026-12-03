#pragma once

#include <windows.h>    // DWORD
#include <stddef.h>     // offsetof

// SEventGuideCondition (no RTTI; name is ours). One parsed gameguidedata.txt row: the condition that
// gates a single event-guide entry. Allocated raw with operator new(0x18) by ReadCondition and owned
// by CEventGuideManagerCore's condition map (freed in the manager dtor). POD, size 0x18.
struct SEventGuideCondition
{
    DWORD            dwCategory;    // +0x00  guide category (outer map key; CheckContext special-cases 4)
    DWORD            dwCondition;   // +0x04  condition id (inner map key)
    DWORD            dwGuideId;     // +0x08  guide id to show (returned by GetGuideForCondition)
    DWORD            dwRepeatable;  // +0x0C  0 = one-time (IsUnconditional); non-zero = repeatable
    unsigned __int64 qwMask;        // +0x10  bit for this guide id: dwGuideId>50000 ? 1<<(dwGuideId-50001) : 0
};

C_ASSERT(offsetof(SEventGuideCondition, dwCategory)   == 0x00);
C_ASSERT(offsetof(SEventGuideCondition, dwCondition)  == 0x04);
C_ASSERT(offsetof(SEventGuideCondition, dwGuideId)    == 0x08);
C_ASSERT(offsetof(SEventGuideCondition, dwRepeatable) == 0x0C);
C_ASSERT(offsetof(SEventGuideCondition, qwMask)       == 0x10);
C_ASSERT(sizeof(SEventGuideCondition) == 0x18);
