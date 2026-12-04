#pragma once

// SIsBig: one map object instance of a region (the value of SWorld's object cache "m_Object" at
// +0x23DF; a large one is also kept by key in its region). No vftable, no RTTI of its own; the name is
// the CInstPool's template argument (CInstPool<"MAP003", SIsBig, 500, 1> at SWorld+0x2517).
// sizeof 219: the pool's object size (the item adds the 12-byte header, rounded up to 8: 232).
// Packed like SWorld (Map.cpp builds under #pragma pack(1)).
//
// Made by SWorld::CreateMapObject (0xA33530): the placement record copied, the name entry linked.
// Constructor 0xA39170 (the bounds empty, +0x33 = 1), ResetForPool 0xA38D20 (taken from the pool:
// no resource, no name, no key, the fade state cleared).

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#include "SMapObjectRecord.h"

struct SModelNameEntry;
class CCompoundObj;

#pragma pack(push, 1)

struct SIsBig
{
    // 0xA39170
    SIsBig();
    // 0xA38D20 (CInstPool: 1 when the instance is handed out, 0 when it goes back; only 1 acts).
    void ResetForPool(int bAcquire);

    SMapObjectRecord    record;             // +0x00 the placement (SWorld::CreateMapObject)
    BYTE                byFadeState;        // +0x1E (ResetForPool 0)
    float               fRadius;            // +0x1F half the xz diagonal of the resource bounds (0xA389F0)
    float               fFade;              // +0x23 (ResetForPool 0)
    DWORD               dwOffsetGeneration; // +0x27 the SWorld::m_nTextureLodGeneration the region shift was applied in
    DWORD               dw2B;               // +0x2B
    CCompoundObj*       pResource;          // +0x2F the loaded model (SWorld::LoadObjectModel); released by SWorld::ReleaseMapObject
    DWORD               dw33;               // +0x33 1 (constructor)
    DWORD               dwPlacementKey;     // +0x37 RegisterWorldObject's key; 0 / -1: none (the control binder skips it)
    D3DXVECTOR3         vLocalMin;          // +0x3B the rotated resource bounds
    D3DXVECTOR3         vLocalMax;          // +0x47
    SModelNameEntry*    pName;              // +0x53 the name entry (NULL: none)
    D3DXVECTOR3         vWorldPosition;     // +0x57 the position relative to the current region
    D3DXVECTOR3         vWorldMin;          // +0x63 vWorldPosition + vLocalMin
    D3DXVECTOR3         vWorldMax;          // +0x6F vWorldPosition + vLocalMax
    BYTE                ab7B[0x60];         // +0x7B not touched by the F2 functions
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SIsBig, byFadeState)        == 0x1E);
C_ASSERT(FIELD_OFFSET(SIsBig, fRadius)            == 0x1F);
C_ASSERT(FIELD_OFFSET(SIsBig, fFade)              == 0x23);
C_ASSERT(FIELD_OFFSET(SIsBig, dwOffsetGeneration) == 0x27);
C_ASSERT(FIELD_OFFSET(SIsBig, dw2B)               == 0x2B);
C_ASSERT(FIELD_OFFSET(SIsBig, pResource)          == 0x2F);
C_ASSERT(FIELD_OFFSET(SIsBig, dw33)               == 0x33);
C_ASSERT(FIELD_OFFSET(SIsBig, dwPlacementKey)     == 0x37);
C_ASSERT(FIELD_OFFSET(SIsBig, vLocalMin)          == 0x3B);
C_ASSERT(FIELD_OFFSET(SIsBig, vLocalMax)          == 0x47);
C_ASSERT(FIELD_OFFSET(SIsBig, pName)              == 0x53);
C_ASSERT(FIELD_OFFSET(SIsBig, vWorldPosition)     == 0x57);
C_ASSERT(FIELD_OFFSET(SIsBig, vWorldMin)          == 0x63);
C_ASSERT(FIELD_OFFSET(SIsBig, vWorldMax)          == 0x6F);
C_ASSERT(FIELD_OFFSET(SIsBig, ab7B)               == 0x7B);
C_ASSERT(sizeof(SIsBig) == 219);
