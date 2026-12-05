#include "EasyFx.h"
#include "SEffectManagerView.h"

IFileManager* g_pEFFileManager = NULL;   // 0x01119EA8
int  g_nForcedLodLevel = -1;         // 0x01114D54
int  g_nForcedLodDistance = -1;      // 0x01114D58
bool g_bEasyFxInitialized = false;   // 0x01114D5C

// 0x01119E14: the EasyFx manager (static initializer 0xD7B480; unported).
extern SEffectManagerView g_EasyFxManager;
// Its members (unported, thiscall on g_EasyFxManager).
// 0xCA0500 (index InitializeEffectSystem): keep pFM / nZero, register the effect property groups,
// value types, commands and program defaults ("Basic", "NormalTimeLife", ..., "RenderShape").
extern BOOL (__thiscall* EasyFxManager_InitializeEffectSystem)(SEffectManagerView* pManager, IFileManager* pFM,
                                                               int nZero);                     // 0xCA0500
// 0xC9A900 (index ShutdownEffects): destroy every live effect, then the registries and the renderer.
extern void (__thiscall* EasyFxManager_ShutdownEffects)(SEffectManagerView* pManager);         // 0xC9A900

// 0xC85030
BOOL InitializeEasyFx(SEffectManagerView** ppManager, IFileManager* pFM, int nZero)
{
    EasyFxManager_InitializeEffectSystem(&g_EasyFxManager, pFM, nZero);
    *ppManager = &g_EasyFxManager;
    g_bEasyFxInitialized = true;
    return TRUE;
}

// 0xC85060
void ShutdownEasyFx()
{
    EasyFxManager_ShutdownEffects(&g_EasyFxManager);
    g_bEasyFxInitialized = false;
}
