#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LWString
#include "SCharLodData.h"

// SCharactorLodView: the fields of the unported character classes that CIObject::Render reads after its
// IsKindOf(CICharactor) check (the original downcasts `this`). +0xF8 / +0x110 belong to CIGIDObject,
// +0x728 to CICharactor, +0x7AC to CICMonster (read only after IsExactKindOf(CICMonster)). Replace the
// view with static_cast<CICharactor*>(this) / <CICMonster*> once those classes are ported. No sizeof
// claim (used only through a pointer).
struct SCharactorLodView
{
    BYTE           reserved_000[0xF8];             // +0x000 .. +0x0F7
    DWORD          dwGID;                          // +0x0F8  CIGIDObject global id
    BYTE           reserved_0FC[0x110 - 0xFC];     // +0x0FC .. +0x10F
    LWString       strName;                        // +0x110  CIGIDObject name
    BYTE           reserved_12C[0x728 - 0x12C];    // +0x12C .. +0x727
    SCharLodData*  pLodData;                       // +0x728  CICharactor record (NULL when none)
    BYTE           reserved_72C[0x7AC - 0x72C];    // +0x72C .. +0x7AB
    BYTE           byMonsterRarity;                // +0x7AC  CICMonster: 3 and 8 render at full detail
};
C_ASSERT(offsetof(SCharactorLodView, dwGID)           == 0x0F8);
C_ASSERT(offsetof(SCharactorLodView, strName)         == 0x110);
C_ASSERT(offsetof(SCharactorLodView, pLodData)        == 0x728);
C_ASSERT(offsetof(SCharactorLodView, byMonsterRarity) == 0x7AC);
