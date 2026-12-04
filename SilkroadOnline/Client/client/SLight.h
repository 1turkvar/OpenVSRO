#pragma once

#include <windows.h>    // BYTE, C_ASSERT
#include <stddef.h>     // offsetof
#include <d3d9.h>       // D3DLIGHT9
#include <d3dx9math.h>  // D3DXVECTOR3

// SLight: a point light of a dungeon block (CRTDunBlock::m_Lights, 92-byte elements; read by
// CRTDunBlock::Load, found by CRTDunBlock::FindNearestLight 0xC6AC70, slot 9). Only the members its
// readers use are named; the first 0x1C bytes belong to the element's own copy / destroy helpers
// (0xC6B5F0 / 0xC6B360).
struct SLight
{
    BYTE            ab00[0x1C];     // +0x00
    D3DXVECTOR3     vPosition;      // +0x1C FindNearestLight's distance
    D3DXVECTOR3     vDirection;     // +0x28
    D3DXVECTOR3     v34;            // +0x34
    D3DXVECTOR3     v40;            // +0x40
    float           afRange[3];     // +0x4C range / attenuation
    D3DLIGHT9*      pLight;         // +0x58 the runtime light (BuildPointLight 0xC68640; SWorld::DrawDungeonWorld hands it to the characters' models)
};
C_ASSERT(offsetof(SLight, vPosition) == 0x1C);
C_ASSERT(offsetof(SLight, afRange)   == 0x4C);
C_ASSERT(offsetof(SLight, pLight)    == 0x58);
C_ASSERT(sizeof(SLight) == 0x5C);
