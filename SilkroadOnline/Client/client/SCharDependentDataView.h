#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LList, LWString

// SCharDependentDataView: the client data object 0xEEEBD8 (CCharacterDependentData, unported). Named:
// the name list of its sub-object +0x20 (that object's +0x1C; CICUser's name-colour refreshers walk it),
// the local guild (inlined accessor 0x9870D0 returns +0x148: its id, the name at +0x18 of it), the local
// character's name (inlined accessor 0x9870F0 returns +0x224) and the dword of the inlined getter
// 0x988A90 (+0x30C; CICUser::UpdateEquipmentColor) and the derived stats +0x218 .. +0x223. Typed
// view; no sizeof claim.
struct SCharDependentDataView
{
    BYTE                     reserved_000[0x3C];   // +0x000 .. +0x03B
    LList<LWString>::Type    listedNames;          // +0x03C character names (sub-object +0x20, its +0x1C)
    BYTE                     reserved_048[0x100];  // +0x048 .. +0x147
    DWORD                    dwLocalGuildId;       // +0x148 the local guild (0 = none)
    BYTE                     reserved_14C[0x14];   // +0x14C .. +0x15F
    LWString                 strLocalGuildName;    // +0x160
    BYTE                     reserved_17C[0x9C];   // +0x17C .. +0x217
    // The local character's derived stats: the block the inlined accessor 0x987090 returns (+0x200),
    // read by CICPlayer::LoadReferenceData.
    DWORD                    dwMaxHealth;          // +0x218
    DWORD                    dwMaxMana;            // +0x21C
    WORD                     wStrength;            // +0x220
    WORD                     wIntellect;           // +0x222
    LWString                 strLocalName;         // +0x224
    BYTE                     reserved_240[0xCC];   // +0x240 .. +0x30B
    DWORD                    dwUnknown30C;         // +0x30C 0: the siege attachment is 0 (CICUser::UpdateEquipmentColor)
};
C_ASSERT(sizeof(LList<LWString>::Type) == 0x0C);
C_ASSERT(offsetof(SCharDependentDataView, listedNames)       == 0x03C);
C_ASSERT(offsetof(SCharDependentDataView, dwLocalGuildId)    == 0x148);
C_ASSERT(offsetof(SCharDependentDataView, strLocalGuildName) == 0x160);
C_ASSERT(offsetof(SCharDependentDataView, dwMaxHealth)       == 0x218);
C_ASSERT(offsetof(SCharDependentDataView, wIntellect)        == 0x222);
C_ASSERT(offsetof(SCharDependentDataView, strLocalName)      == 0x224);
C_ASSERT(offsetof(SCharDependentDataView, dwUnknown30C)      == 0x30C);
extern SCharDependentDataView g_charDependentDataView;   // 0x00EEEBD8
