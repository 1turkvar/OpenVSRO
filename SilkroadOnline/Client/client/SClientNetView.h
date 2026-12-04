#pragma once

#include <windows.h>
#include <string>

struct SServerNotice;

// SClientNetView: the client-network interface (pointer at 0x0115B0C0, unported; ClientProcess.cpp keeps
// it as g_pClientNet_115B0C0). Typed-vtable view of the slots the ported screens call. No sizeof claim.
struct SClientNetView
{
    struct Vtbl
    {
        void* reserved_00_25[26];                                                  // slots 0..25
        // slot 26 (+0x68): nonzero while connected (CGame's timer 1: when 0, the screen's quit dialog
        // is shown). Name ours.
        int  (__thiscall* IsConnected)(SClientNetView* pNet);
        void* reserved_27_28[2];                                                   // slots 27..28

        // slot 29 (+0x74): fill *pNotice with the pending server notice (disconnect reason / block time).
        void (__thiscall* GetServerNotice)(SClientNetView* pNet, SServerNotice* pNotice);

        // slot 30 (+0x78): send the text typed into the login confirmation box (CIFConfirmbox::
        // SubmitInput). The string uses the client's std::allocator. Name ours.
        void (__thiscall* SendConfirmationText)(SClientNetView* pNet, std::string* pText);
    };
    const Vtbl* vfptr;   // +0x00
};
extern SClientNetView* g_pClientNet;   // 0x0115B0C0
