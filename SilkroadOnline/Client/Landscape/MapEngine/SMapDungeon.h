#pragma once

// SMapDungeon: one dungeon placed on the outdoor map (the value of SWorld's dungeon cache "m_Dungeon"
// at +0x240B; no vftable, no RTTI, the name is ours). 223 bytes, packed like SWorld, plain heap:
// SWorld::CreateMapDungeon (0xA335B0) makes it with operator new(0xDF) and the constructor 0xA390D0
// (both bounds empty), clears the two links (0xA38E40), copies the placement record and links the
// name entry; SWorld::ReleaseMapDungeon (0xA306C0) deletes the dungeon object and frees it.
// EnsureResource (0xA39240, unported) acquires the dungeon object of the name from the resource
// manager and finds its block.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#include "SMapObjectRecord.h"

class IDungeonObj;
class CRTDunBlock;
struct SModelNameEntry;

#pragma pack(push, 1)

struct SMapDungeon
{
    // 0xA390D0 (InitBoundsMinMax): both boxes empty (min +1e38, max -1e38); nothing else is set.
    SMapDungeon();
    // 0xA38E40: no dungeon object, no block.
    void ClearLinks();

    SMapObjectRecord    record;         // +0x00 the placement (SWorld::CreateMapDungeon)
    BYTE                byFadeState;    // +0x1E
    float               fRadius;        // +0x1F half the xz diagonal of the block bounds (0xA389F0)
    BYTE                ab23[0x14];     // +0x23
    IDungeonObj*        pDungeonObj;    // +0x37 from the resource manager (AcquireDungeonObject)
    CRTDunBlock*        pBlock;         // +0x3B the dungeon's block of the placement
    SModelNameEntry*    pName;          // +0x3F the name entry
    D3DXVECTOR3         vMin;           // +0x43
    D3DXVECTOR3         vMax;           // +0x4F
    D3DXVECTOR3         vWorldPosition; // +0x5B the position relative to the current region (SBlockCache::UpdateObjectBounds)
    D3DXVECTOR3         vWorldMin;      // +0x67
    D3DXVECTOR3         vWorldMax;      // +0x73
    BYTE                ab7F[0x60];     // +0x7F not touched by the F2 functions
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SMapDungeon, byFadeState) == 0x1E);
C_ASSERT(FIELD_OFFSET(SMapDungeon, fRadius)     == 0x1F);
C_ASSERT(FIELD_OFFSET(SMapDungeon, ab23)        == 0x23);
C_ASSERT(FIELD_OFFSET(SMapDungeon, pDungeonObj) == 0x37);
C_ASSERT(FIELD_OFFSET(SMapDungeon, pBlock)      == 0x3B);
C_ASSERT(FIELD_OFFSET(SMapDungeon, pName)       == 0x3F);
C_ASSERT(FIELD_OFFSET(SMapDungeon, vMin)        == 0x43);
C_ASSERT(FIELD_OFFSET(SMapDungeon, vMax)        == 0x4F);
C_ASSERT(FIELD_OFFSET(SMapDungeon, vWorldPosition) == 0x5B);
C_ASSERT(FIELD_OFFSET(SMapDungeon, vWorldMin)   == 0x67);
C_ASSERT(FIELD_OFFSET(SMapDungeon, vWorldMax)   == 0x73);
C_ASSERT(FIELD_OFFSET(SMapDungeon, ab7F)        == 0x7F);
C_ASSERT(sizeof(SMapDungeon) == 0xDF);
