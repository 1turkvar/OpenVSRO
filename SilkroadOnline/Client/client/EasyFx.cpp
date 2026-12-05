#include "EasyFx.h"

#include "CEFSystem.h"

IFileManager* g_pEFFileManager = NULL;   // 0x01119EA8
int  g_nForcedLodLevel = -1;         // 0x01114D54
int  g_nForcedLodDistance = -1;      // 0x01114D58
bool g_bEasyFxInitialized = false;   // 0x01114D5C

// 0xCA0500 (index InitializeEffectSystem; unported, the EasyFx registries): keep pFM / bControllerMode,
// size the renderer staging buffers, register the controller classes, parameter types, commands and
// program defaults ("Basic", "NormalTimeLife", ..., "RenderShape").
extern BOOL __stdcall InitializeEffectSystem(IFileManager* pFM, int bControllerMode);

// 0xC85030
BOOL InitializeEasyFx(IEasyFxSystem** ppSystem, IFileManager* pFM, int bControllerMode)
{
    InitializeEffectSystem(pFM, bControllerMode);
    *ppSystem = &g_EFSystem;
    g_bEasyFxInitialized = true;
    return TRUE;
}

// 0xC85060
void ShutdownEasyFx()
{
    g_EFSystem.Shutdown();
    g_bEasyFxInitialized = false;
}
