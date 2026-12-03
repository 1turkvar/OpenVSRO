#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SCICCosView: the CICCos field (unported) CICharactor::ShouldDrawStatusBars reads after an
// IsKindOf(CICCos) test. No sizeof claim.
struct SCICCosView
{
    BYTE  reserved_000[0x7B0];
    DWORD dwOwnerGID;         // +0x7B0 GID of the owning player
};
C_ASSERT(offsetof(SCICCosView, dwOwnerGID) == 0x7B0);
