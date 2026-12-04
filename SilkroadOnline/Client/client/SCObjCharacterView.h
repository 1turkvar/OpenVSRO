#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

// SCObjCharacterView: a minimal view of CCObjCharacter (the equipment-wearing CCObjAnimation, 0x1A4
// bytes, vftable 0xDE5FD8; unported) - the model of a CICUser. Only the field CICScriptObj::
// AttachToScriptObject and EquipGearByLevelImpl write is named; no sizeof claim (reached through
// CIObject::m_pAnimation).
struct SCObjCharacterView
{
    BYTE            reserved_000[0x18C];   // +0x000 .. +0x18B
    // The animation set the model plays (an entry of the LString table 0xEC6280: the weapon stance,
    // or the rider set on a ride).
    const LString*  pAnimationSetName;     // +0x18C
};

C_ASSERT(offsetof(SCObjCharacterView, pAnimationSetName) == 0x18C);
