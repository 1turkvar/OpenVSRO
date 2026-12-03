#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SDisplayConfigView: the current display configuration record (GetCurrentDisplayConfig 0x4F9CD0:
// an entry of the CGame option table). Only the effect detail byte CICharactor reads is named.
// Unported; typed view. No sizeof claim.
struct SDisplayConfigView
{
    BYTE reserved_00[0x0D];
    BYTE byEffectDetail;      // +0x0D above 1: the absorption particles are drawn
};
C_ASSERT(offsetof(SDisplayConfigView, byEffectDetail) == 0x0D);
