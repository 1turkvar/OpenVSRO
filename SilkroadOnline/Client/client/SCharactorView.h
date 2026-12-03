#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "SCharLodData.h"

// SCharactorView: the parts of the unported character classes (CICharactor 0x78C and its CICMonster
// descendant) that the entity layer reads or writes after an IsKindOf(CICharactor) /
// IsExactKindOf(CICMonster) check; the original downcasts `this` there. The CIGIDObject base fields
// (+0xF8 GID, +0x110 name, ...) are read through the real CIGIDObject (static_cast), not through this
// view. Replace the view with static_cast<CICharactor*> / <CICMonster*> once those classes are ported.
// No sizeof claim (used only through a pointer).
struct SCharactorView
{
    // The CICharactor vtable slots the entity layer calls (typed-vtable view idiom).
    struct Vtbl
    {
        void* reserved_00_42[43];                                              // slots 0..42
        // slot 43 (+0xAC): the character's object kind; 4 = the kind whose title stays visible
        // (CIGIDObject::SetTitle blanks the title of every other kind).
        BYTE (__thiscall* GetObjectKind)(SCharactorView* pChar);
    };

    const Vtbl*    vfptr;                          // +0x000
    BYTE           reserved_004[0x664 - 0x004];    // +0x004 .. +0x663
    DWORD          dwExtraRefData;                 // +0x664  CICharactor: the +4 word of the global-id
                                                   //         record of the ref object (ChangeReferenceObject)
    BYTE           reserved_668[0x728 - 0x668];    // +0x668 .. +0x727
    SCharLodData*  pLodData;                       // +0x728  CICharactor record (NULL when none)
    BYTE           reserved_72C[0x7AC - 0x72C];    // +0x72C .. +0x7AB
    BYTE           byMonsterRarity;                // +0x7AC  CICMonster: 3 and 8 render at full detail
    BYTE           reserved_7AD[3];                // +0x7AD .. +0x7AF
    DWORD          dwMonsterDeathState;            // +0x7B0  CICMonster: nonzero -> Despawn fades in 0 s
};
C_ASSERT(offsetof(SCharactorView, dwExtraRefData)      == 0x664);
C_ASSERT(offsetof(SCharactorView, pLodData)            == 0x728);
C_ASSERT(offsetof(SCharactorView, byMonsterRarity)     == 0x7AC);
C_ASSERT(offsetof(SCharactorView, dwMonsterDeathState) == 0x7B0);
