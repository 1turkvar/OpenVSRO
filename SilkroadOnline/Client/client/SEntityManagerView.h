#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SEntityManagerView: the CEntityManager field (instance pointer 0x0110F7D8; unported) that
// CICharactor::SpawnPendingHitEffects tests. Typed view. No sizeof claim.
struct SEntityManagerView
{
    BYTE reserved_00[0x3C];
    BYTE bUnknown3C;          // +0x3C set: no pending hit effects are spawned
};
C_ASSERT(offsetof(SEntityManagerView, bUnknown3C) == 0x3C);
