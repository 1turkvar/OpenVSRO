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
    BYTE                     reserved_000[0x34];   // +0x000 .. +0x033
    // The party sub-object at +0x20 (inlined accessor 0x986F50) starts here; its fields keep the
    // offsets of this object.
    DWORD                    dwPartyMasterId;      // +0x034 (sub-object +0x14) the party master (FindPartyPlayerById key)
    BYTE                     reserved_038[0x04];   // +0x038 .. +0x03B
    LList<LWString>::Type    listedNames;          // +0x03C character names (sub-object +0x20, its +0x1C)
    BYTE                     reserved_048[0x34];   // +0x048 .. +0x07B
    DWORD                    dwPartyId;            // +0x07C (sub-object +0x5C) the local party (CITeleportGate owner test)
    BYTE                     reserved_080[0xC8];   // +0x080 .. +0x147
    DWORD                    dwLocalGuildId;       // +0x148 the local guild (0 = none)
    BYTE                     reserved_14C[0x10];   // +0x14C .. +0x15B
    DWORD                    dwLocalGuildFortressId; // +0x15C (guild block +0x14) the guild's siege fortress
                                                   //        (CSOItem::CanUseFortressItem)
    LWString                 strLocalGuildName;    // +0x160
    BYTE                     reserved_17C[0x9C];   // +0x17C .. +0x217
    // The local character's derived stats: the block the inlined accessor 0x987090 returns (+0x200),
    // read by CICPlayer::LoadReferenceData.
    DWORD                    dwMaxHealth;          // +0x218
    DWORD                    dwMaxMana;            // +0x21C
    WORD                     wStrength;            // +0x220
    WORD                     wIntellect;           // +0x222
    LWString                 strLocalName;         // +0x224
    DWORD                    dwGuildId240;         // +0x240 (inlined accessor 0x987110) a guild id: the alliance row of
                                                   //        that guild is drawn in orange (CNIFAllianceSlot)
    BYTE                     reserved_244[0xC8];   // +0x244 .. +0x30B
    DWORD                    dwUnknown30C;         // +0x30C 0: the siege attachment is 0 (CICUser::UpdateEquipmentColor)
};
C_ASSERT(sizeof(LList<LWString>::Type) == 0x0C);
C_ASSERT(offsetof(SCharDependentDataView, dwPartyMasterId)   == 0x034);
C_ASSERT(offsetof(SCharDependentDataView, listedNames)       == 0x03C);
C_ASSERT(offsetof(SCharDependentDataView, dwPartyId)         == 0x07C);
C_ASSERT(offsetof(SCharDependentDataView, dwLocalGuildId)    == 0x148);
C_ASSERT(offsetof(SCharDependentDataView, dwLocalGuildFortressId) == 0x15C);
C_ASSERT(offsetof(SCharDependentDataView, strLocalGuildName) == 0x160);
C_ASSERT(offsetof(SCharDependentDataView, dwMaxHealth)       == 0x218);
C_ASSERT(offsetof(SCharDependentDataView, wIntellect)        == 0x222);
C_ASSERT(offsetof(SCharDependentDataView, strLocalName)      == 0x224);
C_ASSERT(offsetof(SCharDependentDataView, dwGuildId240)      == 0x240);
C_ASSERT(offsetof(SCharDependentDataView, dwUnknown30C)      == 0x30C);
extern SCharDependentDataView g_charDependentDataView;   // 0x00EEEBD8
