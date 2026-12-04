#pragma once

// SEnvironmentObjectEntry: one object placed by SWorld::RegisterWorldObject (0xA284D0) in the list of
// its region's SEnvironmentGroup (no RTTI, the name is ours). 36 bytes (list node 44 bytes, buy-node
// 0xA04FD0), packed like SWorld. RegisterWorldObject fills the fields below; the words at +0x10,
// +0x1A and +0x22 are not written there (the stack copy leaves them undefined; the port zeroes them).

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#pragma pack(push, 1)

struct SEnvironmentObjectEntry
{
    int         nNameIndex;     // +0x00 index in SWorld::m_vecModelNames
    D3DXVECTOR3 vPosition;      // +0x04 in the region
    WORD        w10;            // +0x10
    float       fAngle;         // +0x12
    DWORD       dwLow    : 10;  // +0x16 bits 0..9 (not written by RegisterWorldObject)
    DWORD       dwCell   : 6;   //       bits 10..15: (z / 320 & 7) * 8 + (x / 320 & 7)
    DWORD       dwHigh   : 16;  //       bits 16..31 (not written by RegisterWorldObject)
    WORD        w1A;            // +0x1A
    WORD        wRegionId;      // +0x1C
    DWORD       dwKey;          // +0x1E the caller's key (-1 for 0)
    WORD        w22;            // +0x22
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SEnvironmentObjectEntry, fAngle)    == 0x12);
C_ASSERT(FIELD_OFFSET(SEnvironmentObjectEntry, w1A)       == 0x1A);
C_ASSERT(FIELD_OFFSET(SEnvironmentObjectEntry, wRegionId) == 0x1C);
C_ASSERT(FIELD_OFFSET(SEnvironmentObjectEntry, dwKey)     == 0x1E);
C_ASSERT(sizeof(SEnvironmentObjectEntry) == 0x24);
