#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SCICGuardView: the CICGuard field (unported) CICharactor::UpdateGuildNameColor reads after an
// IsKindOf(CICGuard) test (inlined getter 0x9C6EA0). No sizeof claim.
struct SCICGuardView
{
    BYTE  reserved_000[0x7A0];
    DWORD dwGuildId;          // +0x7A0 the guild the guard serves
};
C_ASSERT(offsetof(SCICGuardView, dwGuildId) == 0x7A0);
