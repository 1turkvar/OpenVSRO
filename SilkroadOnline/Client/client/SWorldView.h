#pragma once

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3
#include "SWorldRegionView.h"

struct SGFXCamera;

// SWorldView: a minimal typed view of the unported game world SWorld (single global g_World at
// 0x1101950, reached through the inlined accessor 0x9EDD60). Only the vtable slots the entity layer
// (CIObject) calls are modelled, in the repo's typed-vtable view idiom; replace it with the real SWorld
// header once SWorld is ported (handover step 5).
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
        void* reserved_09_13[5];                                                         // slots 9..13
        // slot 14 (+0x38): drop the world's region / object caches (CPSQuit::Update on the way out).
        void (__thiscall* ResetWorldCaches)(SWorldView* pWorld);
        void* reserved_15_19[5];                                                         // slots 15..19
        // slot 20 (+0x50): set the time of day (fraction of the day; CPSTitle::OnCreate picks one of
        // four) with nZero 0.
        void (__thiscall* SetTimeOfDay)(SWorldView* pWorld, float fDayFraction, int nZero);
        void* reserved_21_42[22];                                                        // slots 21..42
        // slot 43 (+0xAC): switch world option nOption on / off (CICharactor turns option 25 on while
        // a model whose record has flag 0x01 is loaded, and off when it is removed).
        void (__thiscall* SetOption)(SWorldView* pWorld, int nOption, int bEnable);
        // slot 44 (+0xB0): nonzero when world option nOption is on (CIObject::Render asks option 23,
        // the model LOD switch).
        int (__thiscall* IsOptionEnabled)(SWorldView* pWorld, int nOption);
    };
    const Vtbl* vfptr;   // +0x00
};
