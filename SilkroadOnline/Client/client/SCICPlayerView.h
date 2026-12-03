#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <utility>           // std::pair
#include "BSLib/PoolStl.h"   // LList

class CQuestManager;
class CCOSDataMgr;

// SCICPlayerView: the fields of the unported CICPlayer (the local character, g_pLocalPlayer) that
// CICharactor reads. Every field lies past CICharactor (0x78C). Replace with the real CICPlayer once
// it is ported. No sizeof claim.
struct SCICPlayerView
{
    BYTE                                   reserved_0000[0x204C];
    LList<std::pair<DWORD, DWORD> >::Type  buffTokens;      // +0x204C (skill, token) of the own buffs
    BYTE                                   reserved_2058[0x5C];
    // Three dwords of the user spawn block (CICUser::ReadSpawnPosition; inlined setters 0x9D4CF0 /
    // 0x9D4D00 / 0x9D4D10).
    DWORD                                  dwUnknown20B4;   // +0x20B4
    DWORD                                  dwUnknown20B8;   // +0x20B8
    DWORD                                  dwUnknown20BC;   // +0x20BC
    BYTE                                   reserved_20C0[0x10];
    CQuestManager*                         pQuestManager;   // +0x20D0 inlined getter 0x9D4C60
    CCOSDataMgr*                           pCosDataMgr;     // +0x20D4 inlined getter 0x9D4C70
};
C_ASSERT(offsetof(SCICPlayerView, buffTokens)    == 0x204C);
C_ASSERT(offsetof(SCICPlayerView, dwUnknown20B4) == 0x20B4);
C_ASSERT(offsetof(SCICPlayerView, dwUnknown20BC) == 0x20BC);
C_ASSERT(offsetof(SCICPlayerView, pQuestManager) == 0x20D0);
C_ASSERT(offsetof(SCICPlayerView, pCosDataMgr)   == 0x20D4);
