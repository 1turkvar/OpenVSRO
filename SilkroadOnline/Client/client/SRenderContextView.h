#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "SModelRendererView.h"
#include "SEffectManagerView.h"

// SRenderContextView: a minimal view of the engine render context object at 0x1112FB0 (unported).
// Modelled: the +0x20 renderer pointer (returned by 0xBC1030), the +0x24 effect manager (0xBC1070,
// inlined accessor 0xBBDBA0) and the +0x16C effect time (0xBC1100, inlined accessor 0xBBDBE0). Same
// object other modules view through their own local RenderContextView structs (CRTModEnvMap /
// CRTModTexAni ...).
struct SRenderContextView
{
    BYTE                 reserved_00[0x20];   // +0x00 .. +0x1F
    SModelRendererView*  pRenderer;           // +0x20
    SEffectManagerView*  pEffectManager;      // +0x24
    BYTE                 reserved_28[0x144];  // +0x28 .. +0x16B
    DWORD                dwEffectTime;        // +0x16C the time the effects are advanced to
};
C_ASSERT(offsetof(SRenderContextView, pRenderer)      == 0x20);
C_ASSERT(offsetof(SRenderContextView, pEffectManager) == 0x24);
C_ASSERT(offsetof(SRenderContextView, dwEffectTime)   == 0x16C);
