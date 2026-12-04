#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SUdpPingClientView: the CUdpPingClient object CPSTitle embeds at +0x148 (RTTI .?AVCUdpPingClient@@,
// base CUdpPingBase; unported). A UDP "REQ" / "ACK" latency probe to the ping servers the gateway
// lists (packet 0xA106); replies are posted to the game window as message 1174. Sized view: only the
// extent is claimed (0x3C: CPSTitle's next member is at +0x184); the members are the unported class's.
// CPSTitle constructs / destroys it through the typed externs of its .cpp:
//   0x4AB180 ctor (WSAStartup, socket -1)      0x4AB2D0 dtor (Close, WSACleanup)
//   0x4AB350 InitializeSocket(HWND, nMsg)       0x4AB380 Close
//   0x4AB3F0 AddEndpoint(wId, host, port)       0x4AB5A0 PingEndpoints(wId; 0xFFFF = all)
struct SUdpPingClientView
{
    const void* vfptr;             // +0x00 CUdpPingClient vftable
    BYTE        reserved_04[0x38]; // +0x04 .. +0x3B (socket, thread, timer, endpoint map)
};
C_ASSERT(sizeof(SUdpPingClientView) == 0x3C);
