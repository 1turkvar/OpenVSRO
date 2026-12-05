#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "SEffectInstanceView.h"

// SActiveEffect (no RTTI; name ours): one running engine effect of a decoration, the 0x3C-byte element of
// the effect list of CIDecoDamageEffect (+0x54) and CIDecoSkill (+0x90); a list node is 0x44 bytes.
// The named fields are the ones the two decorations write or read; the rest is never touched by them.
struct SActiveEffect
{
    SEffectInstanceView* pEffect;          // +0x00 the running effect (the effect manager's CreateEffect output)
    DWORD                dwHandle04;       // +0x04 CIDecoSkill: an object with a per-frame slot 14 (not set by
                                           //       CIDecoDamageEffect)
    DWORD                dw08;             // +0x08 CIDecoSkill tests it (not set by CIDecoDamageEffect)
    DWORD                dw0C;             // +0x0C 0
    WORD                 awParam[4];       // +0x10 255, 255, 255, 0; the byte at +0x10 is the argument of the
                                           //       effect's slot 9 (SetAlpha) in CIDecoSkill::UpdateActiveEffects
    DWORD                dwFlag18;         // +0x18 1 (CIDecoSkill tests it)
    float                fValue1C;         // +0x1C 1.0
    BYTE                 abyReserved20[0x10];   // +0x20 never touched by CIDecoDamageEffect
    BYTE                 byFlag30;         // +0x30 0 (CIDecoSkill tests it)
    BYTE                 abyReserved31[0x0B];   // +0x31
};
C_ASSERT(sizeof(SActiveEffect) == 0x3C);
C_ASSERT(offsetof(SActiveEffect, pEffect)      == 0x00);
C_ASSERT(offsetof(SActiveEffect, dwHandle04)   == 0x04);
C_ASSERT(offsetof(SActiveEffect, dw08)         == 0x08);
C_ASSERT(offsetof(SActiveEffect, dw0C)         == 0x0C);
C_ASSERT(offsetof(SActiveEffect, awParam)      == 0x10);
C_ASSERT(offsetof(SActiveEffect, dwFlag18)     == 0x18);
C_ASSERT(offsetof(SActiveEffect, fValue1C)     == 0x1C);
C_ASSERT(offsetof(SActiveEffect, abyReserved20) == 0x20);
C_ASSERT(offsetof(SActiveEffect, byFlag30)     == 0x30);
C_ASSERT(offsetof(SActiveEffect, abyReserved31) == 0x31);
