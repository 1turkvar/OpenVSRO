#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SGInterfaceView: a minimal view of the game interface singleton CGInterface (pointer global
// 0x110F80C; unported). Only the selected-object id that CIObject::Render's LOD debug log compares
// with is named (read through the inlined field accessor 0x778B70, &this->+0x628).
struct SGInterfaceView
{
    BYTE   reserved_000[0x628];   // +0x000 .. +0x627
    DWORD  dwSelectedObjectId;    // +0x628  GID of the selected object
};
C_ASSERT(offsetof(SGInterfaceView, dwSelectedObjectId) == 0x628);
