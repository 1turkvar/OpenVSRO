#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

// SCObjCharacterView: a minimal view of CCObjCharacter (the equipment-wearing CCObjAnimation, 0x1A4
// bytes, vftable 0xDE5FD8; unported) - the model of a CICUser. Only the field CICScriptObj::
// AttachToScriptObject writes is named; no sizeof claim (reached through CIObject::m_pAnimation).
struct SCObjCharacterView
{
    BYTE            reserved_000[0x18C];   // +0x000 .. +0x18B
    const LString*  pRideAnimationName;    // +0x18C the animation the model plays on a ride
};

C_ASSERT(offsetof(SCObjCharacterView, pRideAnimationName) == 0x18C);
