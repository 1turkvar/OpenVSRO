#pragma once

// SWorldSlotArray: a counted DWORD array of SWorld (+0x235A; no RTTI, the name is ours). Reset
// (0x9EFB60, SWorld::OnDeviceRestored with the back-buffer width / height) re-allocates it zeroed;
// SWorld::Draw zeroes it after every frame.

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR4

struct SWorldSlotArray
{
    // 0x9EFB60: nNewCount slots (operator new, the old array freed), all 0; nNewParam kept.
    void Reset(int nNewCount, int nNewParam);

    // The horizon occlusion of SWorld::CollectVisibleWorldBlocks (F5, unported; free functions in the
    // index, __thiscall on the array): the projected segment vFrom .. vTo (clipped to the near plane, to
    // a fWidth x fHeight viewport) tested against / accumulated into the slots.
    BOOL TestClippedHorizonSegment(D3DXVECTOR4 vFrom, D3DXVECTOR4 vTo, float fWidth, float fHeight);        // 0xA41E20
    int  AccumulateClippedHorizonSegment(D3DXVECTOR4 vFrom, D3DXVECTOR4 vTo, float fWidth, float fHeight);  // 0xA41DA0

    int     nCount;     // +0x00
    int     nParam;     // +0x04
    DWORD*  pdwSlots;   // +0x08
};

C_ASSERT(sizeof(SWorldSlotArray) == 12);
