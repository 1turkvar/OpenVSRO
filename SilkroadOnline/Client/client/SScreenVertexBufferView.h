#pragma once

#include <windows.h>
#include <d3d9.h>   // IDirect3DVertexBuffer9

// SScreenVertexBufferView: the screen-space dynamic vertex buffer (pointer global 0xEECD74, unported;
// the same object the font draws use). Typed-vtable view of the two slots the icon draws of
// CICMonster / CICUser call.
struct SScreenVertexBufferView
{
    struct Vtbl
    {
        void* reserved_00_04[5];                                                // slots 0..4
        // slot 5 (+0x14): the D3D vertex buffer.
        IDirect3DVertexBuffer9* (__thiscall* GetVertexBuffer)(SScreenVertexBufferView* pVB);
        // slot 6 (+0x18): append nBytes of vertices; *pnBase = the first vertex index. 0 when full.
        int (__thiscall* AppendVertices)(SScreenVertexBufferView* pVB, const void* pVertices, unsigned nBytes,
                                         int* pnBase);
    };
    const Vtbl* vfptr;   // +0x00
};
extern SScreenVertexBufferView* g_pScreenVertexBuffer;  // 0x00EECD74
