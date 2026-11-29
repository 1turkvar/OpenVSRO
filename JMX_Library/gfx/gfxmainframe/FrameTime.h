#pragma once

// FrameTime.h: the frame time globals of gfxmainframe (.bss 0x110F7F0..0x110F803). The frame
// update of CGFXMainFrame (0xBA4020, not ported yet) sets them once per frame from its timer;
// game code reads them (CItemReuseDelayManager::Update, CEntityManager 0xBA34E0, ~30 interface
// / object functions). No symbol names survive: names ours; the defining file is ours too
// (FrameTime.cpp) until CGFXMainFrame is ported.

#include <windows.h>

extern DWORD g_dwFrameTick;         // 0x110F7F0 timer ms / 50
extern int   g_nFrameTickDelta;     // 0x110F7F4 ticks since the last frame (at most 60)
extern DWORD g_dwElapsedTime;       // 0x110F7F8 ms since the last frame (at most 3000)
extern float g_fElapsedTime;        // 0x110F7FC seconds since the last frame (at most 3.0)
extern DWORD g_dwFrameTime;         // 0x110F800 timer ms of this frame
