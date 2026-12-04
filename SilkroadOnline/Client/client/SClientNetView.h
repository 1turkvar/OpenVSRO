#pragma once

#include <windows.h>

struct SServerNotice;
class CMsg;

// SClientNetView: the client-network interface (pointer at 0x0115B0C0, unported; ClientProcess.cpp keeps
// it as g_pClientNet_115B0C0). Typed-vtable view of the slots the ported screens call. No sizeof claim.
struct SClientNetView
{
    struct Vtbl
    {
        void* reserved_00_08[9];                                                   // slots 0..8
        // slot 9 (+0x24): a new outgoing network message (BSNet CMsg) with opcode wOpcode; bFlag is
        // set for opcode 0x704C only (SendNetMessageNow). Name ours.
        CMsg* (__thiscall* NewMessage)(SClientNetView* pNet, DWORD wOpcode, BOOL bFlag);
        void* reserved_10;                                                         // slot 10
        // slot 11 (+0x2C): send the message slot 9 returned (SendNetMessageNow). Name ours.
        void (__thiscall* SendMsg)(SClientNetView* pNet, CMsg* pMsg);
        void* reserved_12_25[14];                                                  // slots 12..25
        // slot 26 (+0x68): nonzero while connected (CGame's timer 1: when 0, the screen's quit dialog
        // is shown). Name ours.
        int  (__thiscall* IsConnected)(SClientNetView* pNet);
        void* reserved_27_28[2];                                                   // slots 27..28

        // slot 29 (+0x74): fill *pNotice with the pending server notice (disconnect reason / block time).
        void (__thiscall* GetServerNotice)(SClientNetView* pNet, SServerNotice* pNotice);
    };
    const Vtbl* vfptr;   // +0x00
};
extern SClientNetView* g_pClientNet;   // 0x0115B0C0
