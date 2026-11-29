#include "gfx/gfxmainframe/FrameTime.h"

// Zero-initialised in the binary (.bss).
DWORD g_dwFrameTick;
int   g_nFrameTickDelta;
DWORD g_dwElapsedTime;
float g_fElapsedTime;
DWORD g_dwFrameTime;
