#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "SModelRendererView.h"

// SRenderContextView: a minimal view of the engine render context object at 0x1112FB0 (unported).
// Only the +0x20 renderer pointer (returned by 0xBC1030) is modelled. Same object other modules view
// through their own local RenderContextView structs (CRTModEnvMap / CRTModTexAni ...).
struct SRenderContextView
{
    BYTE                 reserved_00[0x20];   // +0x00 .. +0x1F
    SModelRendererView*  pRenderer;           // +0x20
};
C_ASSERT(offsetof(SRenderContextView, pRenderer) == 0x20);
