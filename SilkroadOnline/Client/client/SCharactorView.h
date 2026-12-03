#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SCharactorView: the fields of the unported CICharactor descendants (CICMonster, CICPlayer) that
// CICharactor-level code reads after an IsExactKindOf / IsKindOf test; the original downcasts `this`
// there. CICharactor itself is ported (CICharactor.h, sizeof 0x78C); every field below lies past it.
// Replace the view with static_cast<CICMonster*> / <CICPlayer*> once those classes are ported.
// No sizeof claim (used only through a pointer).
struct SCharactorView
{
    BYTE           reserved_000[0x7AC];            // +0x000 .. +0x7AB (CICharactor and below)
    BYTE           byMonsterRarity;                // +0x7AC  CICMonster: 3 and 8 render at full detail,
                                                   //         7 gets a rank prefix on its name
    BYTE           reserved_7AD[3];                // +0x7AD .. +0x7AF
    DWORD          dwMonsterDeathState;            // +0x7B0  CICMonster: nonzero -> Despawn fades in 0 s
};
C_ASSERT(offsetof(SCharactorView, byMonsterRarity)     == 0x7AC);
C_ASSERT(offsetof(SCharactorView, dwMonsterDeathState) == 0x7B0);
