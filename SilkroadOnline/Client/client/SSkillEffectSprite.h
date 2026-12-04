#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LString

struct IDirect3DTexture9;

// SSkillEffectSprite: a 0x18-byte file / colour / blend / texture block of a skill effect definition
// (SSkillEffectDef +0x84 and +0xA0; ReadSkillEffectRecord 0xA9C470 fills the first and copies it into
// the second with its own file). No RTTI; name ours.
struct SSkillEffectSprite
{
    LString*           pFile;          // +0x00 interned lower-case file name, NULL for "none"
    BYTE               byValue04;      // +0x04
    BYTE               abReserved05[3];
    DWORD              dwColor;        // +0x08 a,r,g,b (ReadPackedEffectColor)
    DWORD              dwBlend;        // +0x0C g_mapEffectBlend value
    LString*           pTextureName;   // +0x10 "textures\<name>" of Particles.pk2, NULL for "none"
    IDirect3DTexture9* pTexture;       // +0x14 held in the particle texture cache
};
C_ASSERT(sizeof(SSkillEffectSprite) == 0x18);
C_ASSERT(offsetof(SSkillEffectSprite, dwColor)      == 0x08);
C_ASSERT(offsetof(SSkillEffectSprite, pTextureName) == 0x10);
C_ASSERT(offsetof(SSkillEffectSprite, pTexture)     == 0x14);
