#pragma once

#include <windows.h>
#include <d3d9.h>   // IDirect3DBaseTexture9

// SGuildEmblemView: an emblem object of a guild record (SGuildView +0x34 / +0x38; unported, built by
// CGuildManager::UpdateGuildEmblems 0x9A4780). Typed-vtable view of the one slot CICUser calls.
struct SGuildEmblemView
{
    struct Vtbl
    {
        void* reserved_00_01[2];                                                     // slots 0..1
        // slot 2 (+0x08): the emblem texture.
        IDirect3DBaseTexture9* (__thiscall* GetTexture)(SGuildEmblemView* pEmblem);
    };
    const Vtbl* vfptr;   // +0x00
};
