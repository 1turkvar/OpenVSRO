#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include <d3dx9math.h> // D3DXVECTOR3
#include "SModelRendererView.h"
#include "SEffectManagerView.h"

class IFileManager;
class IDxSound;
class IResourceMgr;

// SRenderContextView: a minimal view of the engine render context object at 0x1112FB0 (unported).
// Modelled: the +0x20 renderer pointer (returned by 0xBC1030), the +0x24 effect manager (0xBC1070,
// inlined accessor 0xBBDBA0) and the +0x16C effect time (0xBC1100, inlined accessor 0xBBDBE0). Same
// object other modules view through their own local RenderContextView structs (CRTModEnvMap /
// CRTModTexAni ...). CGame (start-up / device messages) also sets the +0x0C audio device (0xBC1090,
// inlined 0xBBDB40), the +0x10 file-manager slots (0xBC1520 / 0xBC1530, inlined 0xBBDB60 / 0xBBDBC0),
// the effect manager (0xBC1080, inlined 0xBBDBB0) and the +0x360 limit (0xBC1510, inlined 0xBBDB70),
// and reads the +0x1C resource manager (0xBC1020, inlined 0xBBDA50).
struct SRenderContextView
{
    enum { FILE_MANAGER_SLOTS = 3 };

    BYTE                  reserved_00[0x0C];                      // +0x00 .. +0x0B (+0x04 / +0x08: 0xBC1B30)
    IDxSound*             pAudioDevice;                           // +0x0C
    IFileManager*         apFileManager[FILE_MANAGER_SLOTS];      // +0x10 0 data, 1 particles, 2 data (extra pack if any)
    IResourceMgr*         pResourceManager;                       // +0x1C
    SModelRendererView*   pRenderer;                              // +0x20
    SEffectManagerView*   pEffectManager;                         // +0x24
    D3DXVECTOR3           vViewDirection;                         // +0x28 the camera's normalized view direction
                                                                  //       (0xBC1040, inlined 0xBBDB50; CGame::PrepareSceneRendering)
    BYTE                  reserved_34[0x138];                     // +0x34 .. +0x16B
    DWORD                 dwEffectTime;                           // +0x16C the time the effects are advanced to
    LONG                  lSoundVolume;                           // +0x170 the effect-sound volume (DirectSound attenuation;
                                                                  //        inlined setter 0xBBDB30, CGEffSoundBody::SetMasterVolume)
    BYTE                  reserved_174[0x1EC];                    // +0x174 .. +0x35F
    DWORD                 dwBatchLimit;                           // +0x360 (the global 0x01113310; CGame sets 4096; name ours)
};
C_ASSERT(offsetof(SRenderContextView, pAudioDevice)     == 0x0C);
C_ASSERT(offsetof(SRenderContextView, apFileManager)    == 0x10);
C_ASSERT(offsetof(SRenderContextView, pResourceManager) == 0x1C);
C_ASSERT(offsetof(SRenderContextView, dwBatchLimit)     == 0x360);

C_ASSERT(offsetof(SRenderContextView, pRenderer)      == 0x20);
C_ASSERT(offsetof(SRenderContextView, pEffectManager) == 0x24);
C_ASSERT(offsetof(SRenderContextView, dwEffectTime)   == 0x16C);
C_ASSERT(offsetof(SRenderContextView, lSoundVolume)   == 0x170);
C_ASSERT(offsetof(SRenderContextView, vViewDirection) == 0x28);
