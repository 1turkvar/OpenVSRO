#pragma once

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3
#include "SWorldRegionView.h"
#include "BSLib/PoolStl.h"   // LString

struct IDirect3DTexture9;

class IFileManager;
struct Vector3;
struct SGFXCamera;

// SWorldView: a minimal typed view of the unported game world SWorld (single global g_World at
// 0x1101950, reached through the inlined accessor 0x9EDD60). Only the vtable slots the entity layer
// (CIObject) calls are modelled, in the repo's typed-vtable view idiom; replace it with the real SWorld
// header once SWorld is ported (handover step 5).
// SWorld is ported (Landscape/MapEngine/SWorld.h, g_World); the only user left is
// CGlobalDataManager::CreateRegisteredWorldObjects (slot 45), switched once the CGlobalDataManager work
// on master is merged; then this view is retired.
struct SWorldView
{
    struct Vtbl
    {
        // slot 0 (+0x00): prepare the area of *pExtent (x, y, z) around region wRegionId (CICPlayer's
        // first region, unless the game state is 6).
        void (__thiscall* PrepareRegionArea)(SWorldView* pWorld, WORD wRegionId, const D3DXVECTOR3* pExtent);
        // slot 1 (+0x04): the region the local character entered (CICPlayer::SetWorldPosition).
        void (__thiscall* SetCurrentRegion)(SWorldView* pWorld, WORD wRegionId);
        void* reserved_02;                                                               // slot 2
        // slot 3 (+0x0C): the interior (dungeon object index) the local character is in; 0 = none.
        void (__thiscall* SetCurrentInterior)(SWorldView* pWorld, int nInteriorIndex);
        // slot 4 (+0x10): per-frame world update around the camera (CPSTitle: the main frame's camera).
        void (__thiscall* UpdateWorld)(SWorldView* pWorld, const SGFXCamera* pCamera);
        // slot 5 (+0x14): draw the world (CPSTitle::Render passes 0).
        int (__thiscall* Draw)(SWorldView* pWorld, int nParam);
        void* reserved_06;                                                               // slot 6
        // slot 7 (+0x1C): write into *pOut the world offset of region wRegionId relative to region
        // wOriginRegionId (both pushed zero-extended).
        void (__thiscall* GetRegionOffset)(SWorldView* pWorld, WORD wRegionId, WORD wOriginRegionId,
                                           D3DXVECTOR3* pOut);
        // slot 8 (+0x20): the region object of *pRegionId.
        SWorldRegionView* (__thiscall* FindRegion)(SWorldView* pWorld, const WORD* pRegionId);
        // slot 9 (+0x24): the map and data pack file managers (CGame start-up).
        void (__thiscall* SetFileManagers)(SWorldView* pWorld, IFileManager* pMapFM, IFileManager* pDataFM);
        // slot 10 (+0x28): the texture-cache entry points (CGame start-up: 0x5008F0 / 0x500460).
        void (__thiscall* SetTextureCacheCallbacks)(SWorldView* pWorld,
                                                    IDirect3DTexture9* (__cdecl* pfnAcquire)(const LString& strName),
                                                    int (__cdecl* pfnRelease)(const LString& strName));
        // slot 11 (+0x2C): the control binder (CGame start-up: BindControl 0x4FF8C0).
        void (__thiscall* SetControlBinder)(SWorldView* pWorld, int (__cdecl* pfnBind)(int, int, int));
        void* reserved_12_13[2];                                                         // slots 12..13
        // slot 14 (+0x38): drop the world's region / object caches (CPSQuit::Update on the way out).
        void (__thiscall* ResetWorldCaches)(SWorldView* pWorld);
        void* reserved_15_19[5];                                                         // slots 15..19
        // slot 20 (+0x50): set the time of day (fraction of the day; CPSTitle::OnCreate picks one of
        // four) with nZero 0.
        void (__thiscall* SetTimeOfDay)(SWorldView* pWorld, float fDayFraction, int nZero);
        void* reserved_21_34[14];                                                        // slots 21..34
        // slots 35..38 (+0x8C..+0x98): the device notifications CGame forwards from its render-event
        // handler: created (0x800), deleted (0x803), restored (0x802), invalidated (0x801).
        void (__thiscall* OnDeviceCreated)(SWorldView* pWorld);
        void (__thiscall* OnDeviceDeleted)(SWorldView* pWorld);
        void (__thiscall* OnDeviceRestored)(SWorldView* pWorld);
        void (__thiscall* OnDeviceInvalidated)(SWorldView* pWorld);
        // slot 39 (+0x9C): SWorld::LoadMapInfo 0xA0D6E0 (CGame::LoadGameData, first step).
        void (__thiscall* LoadMapInfo)(SWorldView* pWorld);
        // slot 40 (+0xA0): SWorld::SetRenderPhaseCallback 0x9F7040 (CGame::LoadGameData passes the
        // interface render-state hook 0x84C700).
        void (__thiscall* SetRenderPhaseCallback)(SWorldView* pWorld, int (__cdecl* pfnCallback)(int nPhase));
        // slot 41 (+0xA4): the light factor of the terrain at *pPos in region wRegionId (CGWorld 0xAA1030
        // forwards to it for outdoor regions; returned on the x87 stack).
        float (__thiscall* GetRegionLightFactor)(SWorldView* pWorld, WORD wRegionId, const Vector3* pPos);
        void* reserved_42;                                                               // slot 42
        // slot 43 (+0xAC): switch world option nOption on / off (CICharactor turns option 25 on while
        // a model whose record has flag 0x01 is loaded, and off when it is removed).
        void (__thiscall* SetOption)(SWorldView* pWorld, int nOption, int bEnable);
        // slot 44 (+0xB0): nonzero when world option nOption is on (CIObject::Render asks option 23,
        // the model LOD switch).
        int (__thiscall* IsOptionEnabled)(SWorldView* pWorld, int nOption);
        // slot 45 (+0xB4): place the object pszCodeName at *pPos (angle fAngle) in region wRegionId
        // under dwKey (CGlobalDataManager::CreateRegisteredWorldObjects, force_addobject.txt).
        void (__thiscall* RegisterWorldObject)(SWorldView* pWorld, const char* pszCodeName, WORD wRegionId,
                                               const Vector3* pPos, float fAngle, DWORD dwKey);
    };
    const Vtbl* vfptr;   // +0x00
};
