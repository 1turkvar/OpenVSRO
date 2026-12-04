#pragma once

// SAtmosphere: SWorld's sky / atmosphere state at SWorld+0x2A43 (no RTTI, the name is ours; the
// functions are anonymous in the index). Constructor 0xA40EF0, destructor 0xA3B130
// (DestroyAtmosphereStorage), create 0xA3DE90, per-frame colours 0xA3EB40, device release 0xA39340.
//
// sizeof 461 is the room up to SWorld's next proven member (+0x2C10); the constructor writes up to
// +0x1B4 (a float), so the tail is open until F3 ports the users. Known from the constructor and the
// destructor: +0x00 128, +0x04 64, vectors at +0x14 (12-byte items), +0x24 (12), +0x34 (DWORD),
// +0x44 (16), +0x54 (16), +0x150 (6), +0x160 (6), a CETime at +0x84 (frame rate 10), a 64-byte
// block zeroed at +0x110.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3

#pragma pack(push, 1)

struct SAtmosphere
{
    // 0xA40EF0 (F3).
    SAtmosphere();
    // 0xA3B130 (F3).
    ~SAtmosphere();

    // 0xA39340 (index ReleaseGfxBuffers): the device objects (SWorld::OnDeviceDeleted).
    void ReleaseGfxBuffers();
    // 0xA3EB40 (index UpdateSkyColors, 1583 bytes): the sky colours of the frame from SWorld's
    // environment state (SWorld::Draw); the arguments are SWorld members (+0x6877, +0x683B, the
    // sun position +0x208E, +0x682F, +0x685F, +0x689F, +0x689B, +0x67E2).
    void UpdateSkyColors(const D3DXVECTOR3* pHorizonColor, const D3DXVECTOR3* pTopColor, const D3DXVECTOR3* pSunPosition,
                         const D3DXVECTOR3* pCloudColor, const D3DXVECTOR3* pSunGlowColor, float fGradient,
                         float fSunGlowSize, DWORD dwFogColor);
    // 0xA39400 (index SetLightningIntensity; SWorld::UpdateEnvironment): the stars' intensity, clamped
    // to -1 .. 1 (F3 group 4).
    void SetStarIntensity(float fIntensity);

    BYTE    m_abUnrecovered[461];   // +0x000 (F3)
};

#pragma pack(pop)

C_ASSERT(sizeof(SAtmosphere) == 461);
