#pragma once

#include <windows.h>

struct SServerNotice;

// SClientNetView: the client-network interface (pointer at 0x0115B0C0, unported; ClientProcess.cpp keeps
// it as g_pClientNet_115B0C0). Typed-vtable view of the slots the ported screens call. No sizeof claim.
struct SClientNetView
{
    struct Vtbl
    {
        void* reserved_00_28[29];                                                  // slots 0..28
        // slot 29 (+0x74): fill *pNotice with the pending server notice (disconnect reason / block time).
        void (__thiscall* GetServerNotice)(SClientNetView* pNet, SServerNotice* pNotice);
    };
    const Vtbl* vfptr;   // +0x00
};
extern SClientNetView* g_pClientNet;   // 0x0115B0C0
