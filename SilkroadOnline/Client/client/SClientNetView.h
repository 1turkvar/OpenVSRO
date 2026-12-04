#pragma once

#include <windows.h>

struct SServerNotice;

// SClientNetView: the client-network interface (pointer at 0x0115B0C0, unported; ClientProcess.cpp keeps
// it as g_pClientNet_115B0C0). Typed-vtable view of the slots the ported screens call. No sizeof claim.
struct SClientNetView
{
    struct Vtbl
    {
        void* reserved_00;                                                         // slot 0
        // slot 1 (+0x04, CClientNet::Shutdown 0x4C91A0): close the connection (CPSQuit).
        void (__thiscall* Shutdown)(SClientNetView* pNet);
        // slot 2 (+0x08, 0x4C9410): send the shard (server) list request 0x6101 (CPSTitle).
        void (__thiscall* RequestShardList)(SClientNetView* pNet);
        // slot 3 (+0x0C, 0x4C9480): send the ping server list request 0x6106 (CPSTitle).
        void (__thiscall* RequestPingServerList)(SClientNetView* pNet);
        void* reserved_04;                                                         // slot 4
        // slot 5 (+0x14, CClientNet::Reconnect 0x4C94F0): reconnect to the last server; false on failure
        // (CPSRestart).
        bool (__thiscall* Reconnect)(SClientNetView* pNet);
        void* reserved_06_28[23];                                                  // slots 6..28
        // slot 29 (+0x74): fill *pNotice with the pending server notice (disconnect reason / block time).
        void (__thiscall* GetServerNotice)(SClientNetView* pNet, SServerNotice* pNotice);
    };
    const Vtbl* vfptr;   // +0x00
    int nState;          // +0x04  1: connected to the gateway (CPSTitle pings the servers only then)
};
extern SClientNetView* g_pClientNet;   // 0x0115B0C0
