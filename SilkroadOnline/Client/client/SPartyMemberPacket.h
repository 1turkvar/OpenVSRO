#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString

// SPartyMemberPacket: one party member as the party packet handlers (0x883CC0, 0x886B10) hand it to
// CCharacterDependentData::AddPartyMember (0x99A2E0), passed by value (retn 6Ch). The names are
// narrow; AddPartyMember converts them. Destructor 0x65FE90 (the two strings). 0x6C bytes.
struct SPartyMemberPacket
{
    DWORD    dwPlayerId;       // +0x00
    LString  strName;          // +0x04
    LString  strGuildName;     // +0x20
    DWORD    dw3C;             // +0x3C (not read by AddPartyMember)
    BYTE     byLevel;          // +0x40
    BYTE     by41;             // +0x41
    BYTE     byHealthMana;     // +0x42 low nibble the health, high nibble the mana gauge
    BYTE     by43;             // +0x43
    WORD     wRegionId;        // +0x44
    WORD     wReserved46;      // +0x46
    int      nPosX;            // +0x48
    int      nPosY;            // +0x4C
    int      nPosZ;            // +0x50
    DWORD    dwPositionExtra;  // +0x54
    DWORD    dwState1;         // +0x58
    DWORD    dwState2;         // +0x5C
    DWORD    dw60;             // +0x60 (not read by AddPartyMember)
    int      nMaxHealth;       // +0x64
    int      nMaxMana;         // +0x68
};
C_ASSERT(sizeof(SPartyMemberPacket) == 0x6C);
C_ASSERT(offsetof(SPartyMemberPacket, strName)         == 0x04);
C_ASSERT(offsetof(SPartyMemberPacket, strGuildName)    == 0x20);
C_ASSERT(offsetof(SPartyMemberPacket, byLevel)         == 0x40);
C_ASSERT(offsetof(SPartyMemberPacket, byHealthMana)    == 0x42);
C_ASSERT(offsetof(SPartyMemberPacket, wRegionId)       == 0x44);
C_ASSERT(offsetof(SPartyMemberPacket, nPosX)           == 0x48);
C_ASSERT(offsetof(SPartyMemberPacket, dwPositionExtra) == 0x54);
C_ASSERT(offsetof(SPartyMemberPacket, dwState1)        == 0x58);
C_ASSERT(offsetof(SPartyMemberPacket, nMaxHealth)      == 0x64);
C_ASSERT(offsetof(SPartyMemberPacket, nMaxMana)        == 0x68);
