#pragma once

#include <windows.h>
#include <string>                  // std::string (GetBlockInfo, SendConfirmationText)
#include "BSLib/PoolStl.h"         // LList
#include "SShardInfo.h"

struct SServerNotice;
class CMsg;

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
        // slot 4 (+0x10): send the login request (account, password, shard id, 0); false when the
        // request could not be sent (CPSTitle::RequestLogin).
        bool (__thiscall* RequestLogin)(SClientNetView* pNet, const char* pszAccount, const char* pszPassword,
                                        DWORD dwShardId, int nZero);
        // slot 5 (+0x14, CClientNet::Reconnect 0x4C94F0): reconnect to the last server; false on failure
        // (CPSRestart).
        bool (__thiscall* Reconnect)(SClientNetView* pNet);
        void* reserved_06_08[3];                                                  // slots 6..8
        // slot 9 (+0x24): a new outgoing network message (BSNet CMsg) with opcode wOpcode; bFlag is
        // set for opcode 0x704C only (SendNetMessageNow). Name ours.
        CMsg* (__thiscall* NewMessage)(SClientNetView* pNet, DWORD wOpcode, BOOL bFlag);
        void* reserved_10;                                                         // slot 10
        // slot 11 (+0x2C): send the message slot 9 returned (SendNetMessageNow). Name ours.
        void (__thiscall* SendMsg)(SClientNetView* pNet, CMsg* pMsg);
        void* reserved_12_14[3];                                                   // slots 12..14
        // slot 15 (+0x3C): the gateway's shard list (0xA101), the source of CPSTitle's server list.
        const LList<SShardInfo>::Type* (__thiscall* GetShardList)(SClientNetView* pNet);
        void* reserved_16_25[10];                                                  // slots 16..25
        // slot 26 (+0x68): nonzero while connected (CGame's timer 1: when 0, the screen's quit dialog
        // is shown). Name ours.
        int  (__thiscall* IsConnected)(SClientNetView* pNet);
        // slot 27 (+0x6C): the block reason ("text#link#" when a detail link follows) and the block end
        // time of a rejected login (CPSTitle::ProcessPacket, 0xFF3 result 3 / 1).
        void (__thiscall* GetBlockInfo)(SClientNetView* pNet, std::string* pstrReason, std::string* pstrEndTime);
        void* reserved_28;                                                         // slot 28
        // slot 29 (+0x74): fill *pNotice with the pending server notice (disconnect reason / block time).
        void (__thiscall* GetServerNotice)(SClientNetView* pNet, SServerNotice* pNotice);
        // slot 30 (+0x78): send the text typed into the login confirmation box (CIFConfirmbox::
        // SubmitInput). The string uses the client's std::allocator. Name ours.
        void (__thiscall* SendConfirmationText)(SClientNetView* pNet, std::string* pText);
        // slot 31 (+0x7C): the connection mode CPSTitle::OnCreate selects from the service mode (1 for
        // service mode 1, else 4).
        void (__thiscall* SetConnectionMode)(SClientNetView* pNet, int nMode);
    };
    const Vtbl* vfptr;   // +0x00
    int nState;          // +0x04  1: connected to the gateway (CPSTitle pings the servers only then)
};
extern SClientNetView* g_pClientNet;   // 0x0115B0C0
