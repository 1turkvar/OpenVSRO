#pragma once

#include <windows.h>

class IFileManager;
struct SEffectManagerView;

// EasyFx: the start-up / shut-down entry points of the EasyFx effect library (free cdecl functions
// 0xC85030 / 0xC85060; CGame on GFXMSG 0x800 / 0x803). The library's manager object is the static
// g_EasyFxManager (0x01119E14, unported; seen through SEffectManagerView).

// 0x01119EA8: the file manager the effect files are read from (set by the EasyFx start-up 0xCA0500).
extern IFileManager* g_pEFFileManager;

// 0x01114D54 / 0x01114D58: the forced effect detail (console; -1 = none). A level above 1 stretches
// the emission interval by that factor, a distance below an emitter's count halves its maximum
// (CEFUpdater::StaticEmit).
extern int g_nForcedLodLevel;
extern int g_nForcedLodDistance;

// 0x01114D5C: the library is initialised.
extern bool g_bEasyFxInitialized;

// 0xC85030 (index InitializeEasyFx): register the effect types / programs of the library on the
// manager with the particle pack pFM, hand the manager out in *ppManager. TRUE.
BOOL InitializeEasyFx(SEffectManagerView** ppManager, IFileManager* pFM, int nZero);
// 0xC85060 (index ShutdownEasyFx): destroy the effects and the registrations of the manager.
void ShutdownEasyFx();
