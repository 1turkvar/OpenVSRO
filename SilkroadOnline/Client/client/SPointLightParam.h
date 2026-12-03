#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SPointLightParam (no RTTI; name ours): the parameters of a character's coloured point light
// (CICharactor::StartColorEffect 0x9C9AC0). Only the read fields are named; no sizeof claim.
struct SPointLightParam
{
    DWORD dwUnknown00;     // +0x00
    DWORD dwColor;         // +0x04 0x00RRGGBB
    float fDuration;       // +0x08 seconds of the fade to black
    float fRange;          // +0x0C D3DLIGHT9::Range
    float fAttenuation1;   // +0x10 D3DLIGHT9::Attenuation1
};
C_ASSERT(offsetof(SPointLightParam, dwColor)       == 0x04);
C_ASSERT(offsetof(SPointLightParam, fRange)        == 0x0C);
C_ASSERT(offsetof(SPointLightParam, fAttenuation1) == 0x10);
