#pragma once

#include <windows.h>

// Public plugin contract of the service manager console (smc.exe b34d1f3c, 2008-11-06), shared by
// the console and its plugins (SMPlugins\*.dll). The original keeps it under
// D:\WORK2005\JMX_CommonServers\Tools\ServiceManager\Framework (the SMC's MassiveMsg.cpp comes from
// the same folder); the plugins are compiled against the same headers, so these interfaces must
// keep the slot order, the calling convention (thiscall) and the argument sizes of the original.

class CMsg;
struct IBSNet;

// Connection of the console to its division's GlobalManager (the "division manager" of
// ServiceManager.cfg). The console's CSMNet (vftable 0x4951D4, 13 slots, no destructor) is the only
// implementation; plugins get it as sPluginCreateInfo::pNet.
//
// Use by the original plugins (Hex-Rays of CAS, ConcurrentUserLog, IPBlock, ModulePatch, Notice,
// SR_Notice, SR_Scheduler, SR_Statistics, SR_UserData, Security, ServerControl): slots 2, 3, 4,
// 5, 10, 11 and 12. CreatePlugin of every plugin calls slot 11 and keeps the engine.
struct __declspec(novtable) ISMNet
{
    // 0x422DA0: starts the network engine, registers the console's task (CSMProcess, whose window
    // messages go to hWnd) and connects to the division manager. 0 on success, else the step
    // that failed: 5 Initialize, 6 I/O workers, 7 RegisterProactor, 8 task workers, 9 Connect.
    virtual BYTE Start(HWND hWnd) = 0;                                      // 0
    // 0x422F70: IBSNet::Shutdown of the engine.
    virtual int Shutdown() = 0;                                             // 1
    // 0x422F80: an unencrypted message of the engine with the opcode set.
    virtual CMsg* AllocMsg(WORD wOpcode) = 0;                               // 2
    // 0x422FA0: IBSNet::ReleaseMsg.
    virtual LONG ReleaseMsg(CMsg* pMsg) = 0;                                // 3
    // 0x422FC0: sends the message to the division manager and releases it. False (released
    // anyway) while there is no session. Renews the last send tick.
    virtual bool SendMsg(CMsg* pMsg) = 0;                                   // 4
    // 0x423020: relays the message to the body that manages the shard: 0x7203 {WORD body ID,
    // WORD opcode, payload} to the division manager. Releases pMsg; false when the shard or its
    // manager is unknown.
    virtual bool SendMsgToShardManager(WORD wShardID, CMsg* pMsg) = 0;      // 5
    // 0x421770 / 0x421780: set when the division manager identified itself (0x2001), cleared
    // when the session closes.
    virtual BYTE SetConnected(BYTE bConnected) = 0;                         // 6
    virtual BYTE IsConnected() = 0;                                         // 7
    // 0x423130 / 0x423150: tick of the last message the console sent (keep-alive 0x2002).
    virtual DWORD UpdateLastSendTick() = 0;                                 // 8
    virtual DWORD GetLastSendTick() = 0;                                    // 9
    // 0x421790: session ID of the division manager, 0 before the connect.
    virtual DWORD GetSessionID() = 0;                                       // 10
    // 0x4217A0: the console's network engine (CNetEngine). The plugins call its AllocMsg,
    // ReleaseMsg and SendMsg (IBSNet slots 18, 19, 20) for their own messages.
    virtual IBSNet* GetNetEngine() = 0;                                     // 11
    // 0x4217B0: the same session ID as slot 10 (a separate function in the original).
    virtual DWORD GetDivisionManagerSessionID() = 0;                        // 12
};
