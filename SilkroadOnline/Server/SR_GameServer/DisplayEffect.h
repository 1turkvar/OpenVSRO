#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>

#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GObj.h"                    // GOBJ_PLACE

// DisplayEffect.cpp: sDisplayEffect, a text that rises from a place of the game world on the
// display window (CDisplayWindow, DisplayWindow.h) until it is one second of rise old.

// sDisplayEffect (vftable 0xAFA59C, 1 slot, 0x40 bytes), pooled in s_Pool.
struct sDisplayEffect
{
    // sub_569D20 (the constructor of the pool's blocks): the place without w0A, the text empty;
    // m_bInUse and m_fRise are not set.
    sDisplayEffect()
    {
        m_Place.dw00 = 0;
        m_Place.dw04 = 0;
        m_Place.wRegionID = 0;
        m_Place.x = 0.0f;
        m_Place.y = 0.0f;
        m_Place.z = 0.0f;
    }

    // sDisplayEffect::vf00 (0x564170): back to the pool; logged and asserted when it is there
    // already.
    virtual void Release();                                                 // 0

    // Nothing is reset when an effect goes back to the pool.
    void ResetForPool()
    {
    }

    BYTE            m_bInUse;       // +04
    BYTE            m_ab05[3];      // +05
    std::string     m_strText;      // +08
    GOBJ_PLACE      m_Place;        // +24
    float           m_fRise;        // +3C 0 .. 1, a rise of 30 pixels per 1.0 (3 s)

    // 0xCE2208 "sDisplayEffect" (dynamic initializer 0x568640, atexit 0x568700).
    static CChunkAllocatorST<sDisplayEffect> s_Pool;
};

C_ASSERT(FIELD_OFFSET(sDisplayEffect, m_strText) == 0x08);
C_ASSERT(FIELD_OFFSET(sDisplayEffect, m_Place) == 0x24);
C_ASSERT(FIELD_OFFSET(sDisplayEffect, m_fRise) == 0x3C);
C_ASSERT(sizeof(sDisplayEffect) == 0x40);
C_ASSERT(FIELD_OFFSET(CChunkAllocatorST<sDisplayEffect>, m_strName) == 0x40);

// sub_564140: an effect of the pool, marked in use.
sDisplayEffect* DisplayEffect_New();
// sub_564150 (the pointer in esi): an effect in use goes back to the pool; *ppEffect = NULL.
void DisplayEffect_Delete(sDisplayEffect** ppEffect);
