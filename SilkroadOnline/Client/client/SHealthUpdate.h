#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SHealthUpdate (no RTTI; name ours): a pooled pending health change of a character. The skill-result
// code hands it to CICharactor::QueueHealthUpdate (0x9D1A50) while hits are still to be shown
// (nPendingHits > 0); once they have played, the character applies dwHealth and returns the record
// to its pool (PoolReleaseHandle 0xA560B0). Only the two fields the character reads are named; the
// record is pool-owned (a pool header sits in front of it), so no sizeof claim.
struct SHealthUpdate
{
    int   nPendingHits;   // +0x00 > 0 while hits of the update are still to be shown
    DWORD dwHealth;       // +0x04 the health after the update
};
C_ASSERT(offsetof(SHealthUpdate, dwHealth) == 0x04);
