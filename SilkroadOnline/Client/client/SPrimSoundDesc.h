#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include <string.h>   // memset

// SPrimSoundDesc: the 0x30-byte description a sound primitive is created from (IPrimSound slot 1
// OnCreateFromArchive copies it into CPrimSound +0x44). No RTTI; name ours. Built on the stack by the
// sound body (LoadCachedSound / CreateLoadedSound / SelectEnvironmentSoundSet), which then overrides
// the flags and the buffer count. Field names past the first two are ours.
struct SPrimSoundDesc
{
    // 0xBBDD10 (index Constructor; its empty base constructor 0xBC49B0 only returns this): 3D sound
    // flags 0xC0, 3 buffers, distances 10 / 100, the default 3D algorithm (GUID_NULL, the .rdata
    // block 0xE12930).
    SPrimSoundDesc()
    {
        fDistance0C = 10.0f;
        fReserved08 = 0.0f;
        fReserved14 = 0.0f;
        fDistance10 = 100.0f;
        dwFlags = 0xC0;
        dwBufferCount = 3;
        memset(&guid3DAlgorithm, 0, sizeof(guid3DAlgorithm));   // GUID_NULL
        dwReserved28 = 0;
        dwReserved2C = 0;
    }

    DWORD   dwFlags;            // +0x00 0x10: 3D, 0x40 / 0x80: per-buffer volume / frequency control
    DWORD   dwBufferCount;      // +0x04 copies of the buffer (one per channel that can play at once)
    float   fReserved08;        // +0x08
    float   fDistance0C;        // +0x0C 10.0
    float   fDistance10;        // +0x10 100.0
    float   fReserved14;        // +0x14
    GUID    guid3DAlgorithm;    // +0x18 GUID_NULL (DS3DALG_DEFAULT)
    DWORD   dwReserved28;       // +0x28
    DWORD   dwReserved2C;       // +0x2C
};
C_ASSERT(offsetof(SPrimSoundDesc, guid3DAlgorithm) == 0x18);
C_ASSERT(sizeof(SPrimSoundDesc)                    == 0x30);
