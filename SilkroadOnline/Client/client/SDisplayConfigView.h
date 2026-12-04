#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SDisplayConfigView: the current display configuration record (GetCurrentDisplayConfig 0x4F9CD0:
// an entry of the CGame option table). Only the fields CICharactor / CICUser / CPSOuterInterface read
// are named. Unported; typed view. No sizeof claim.
struct SDisplayConfigView
{
    BYTE reserved_00[0x0D];
    BYTE byEffectDetail;      // +0x0D above 1: the absorption particles are drawn
    BYTE reserved_0E;
    BYTE byUnknown0F;         // +0x0F 1: no siege attachment on players (CICUser::UpdateEquipmentColor)
    BYTE reserved_10[0x14];
    int  nScreenWidth;        // +0x24 screen resolution (CPSOuterInterface::ShowQuitDialog centres on it)
    int  nScreenHeight;       // +0x28
};
C_ASSERT(offsetof(SDisplayConfigView, byEffectDetail) == 0x0D);
C_ASSERT(offsetof(SDisplayConfigView, byUnknown0F)    == 0x0F);
C_ASSERT(offsetof(SDisplayConfigView, nScreenWidth)   == 0x24);
C_ASSERT(offsetof(SDisplayConfigView, nScreenHeight)  == 0x28);
