#pragma once

#include <winsock2.h>
#include <windows.h>
#include <utility>

#include "BSNet/NetEngine.h"
#include "BSLib/PoolStl.h"
#include "Launcher/ClientNetData.h"
#ifdef SRO_CLIENT
#include <map>
#include "client/SServerNotice.h"
#endif

class CMsg;
class CTask;

// Gateway addresses tried by CClientNet::Start in map order: (gateway ID, host name or IP).
#ifdef SRO_CLIENT
typedef std::map<DWORD, std::pair<BYTE, ClientNetString> > GatewayAddrMap;
#else
typedef LMap<DWORD, std::pair<BYTE, LString> >::Type GatewayAddrMap;
#endif

// Launcher opcodes sent by CClientNet.
enum
{
    LAUNCHER_MSG_CONNECT_DOWNLOAD   = 0x2F01,   // posted to the client task
    LAUNCHER_MSG_CANCEL_DOWNLOAD    = 0x2F02,
    LAUNCHER_MSG_PEER_HELLO         = 0x2013,   // datagram to a peer
    GATEWAY_MSG_SHARD_LIST_REQ      = 0x6101,
    GATEWAY_MSG_LOGIN_REQ           = 0x6102,
    GATEWAY_MSG_SHARD_LIST_PING_REQ = 0x6106,
    GATEWAY_MSG_STRING_REQ          = 0x6323,   // sro_client only (CClientNet::SendStringRequest)
};

// Results of CClientNet::Start.
enum
{
    CLIENTNET_START_OK              = 0,
    CLIENTNET_START_INIT_FAILED     = 5,
    CLIENTNET_START_IO_TASK_FAILED  = 6,
    CLIENTNET_START_REGISTER_FAILED = 7,
    CLIENTNET_START_TASK_FAILED     = 8,
    CLIENTNET_START_NO_GATEWAY      = 9,
    CLIENTNET_START_NO_LOCALHOST    = 10,
    CLIENTNET_START_NO_LOCAL_HOST   = 11,
    CLIENTNET_START_OK_NO_ARG       = 0x11,
};

// SendToPeer for an empty peer slot.
#define CLIENTNET_ERR_NO_PEER 0x8002

// Shared status block next to the network object (0x50ca70, 0x3C bytes); only the string has a
// constructor. The download part is the lParam of the progress notification 0x13F6.
struct CLIENTNET_SHARED
{
    DWORD               dwDownloading;  // +0   connected to the download server
    ClientNetString     strClientPath;  // +4   Start's pszClientPath; files are received below
    DWORD               dwFileCount;    // +20
    BYTE                byTotalPercent; // +24
    DWORD               dwFilesDone;    // +28
    CLIENT_PATCH_FILE*  pCurrentFile;   // +2C
    BYTE                byFilePercent;  // +30
    BYTE                b34;            // +34  from 0x6902 (client: SServerNotice::byType)
    BYTE                b35;            // +35  from 0x6902 (client: SServerNotice::byKind)
    DWORD               dw38;           // +38  from 0x6902 (client: SServerNotice::dwValue)
};

C_ASSERT(FIELD_OFFSET(CLIENTNET_SHARED, dwFileCount) == 0x20);
C_ASSERT(FIELD_OFFSET(CLIENTNET_SHARED, pCurrentFile) == 0x2C);
C_ASSERT(FIELD_OFFSET(CLIENTNET_SHARED, b34) == 0x34);
C_ASSERT(FIELD_OFFSET(CLIENTNET_SHARED, dw38) == 0x38);
C_ASSERT(sizeof(CLIENTNET_SHARED) == 0x3C);

// The launcher's network object (g_ClientNet 0x50cab0, vftable 32 slots): owns the engine
// (g_pBSNet points to m_NetEngine once started), connects to a gateway and wraps the sending
// of messages to the server session and of datagrams to the peers. Its state is in
// g_pClientNetData.
// The game client has the same class (RTTI .?AVCClientNet@@, vftable 0xE1B24C, 33 slots,
// g_ClientNet 0x115E4A8 built by the dynamic initialiser 0x4C8B20, destructor 0x4C8BF0): slot 30
// is the client's SendStringRequest, the destructor moves to slot 32. Client addresses below in
// brackets.
class CClientNet
{
public:
    // 0x4022d0 (dynamic initialiser of g_ClientNet)
    CClientNet();

    // 0x402420 [0x4C8CA0]: initialises the engine on the first call, then connects to the first gateway
    // of pGateways that accepts (its ID goes to *pbyGatewayID). CLIENTNET_START_*.
    virtual BYTE Start(DWORD dwStartMode, DWORD dwTaskParam, BYTE byLocale,
                       const char* pszClientName, DWORD dwVersion,
                       const GatewayAddrMap* pGateways, BYTE* pbyGatewayID, WORD wPort,
                       const char* pszClientPath, DWORD dwUnused,
                       DWORD bUseMsgQueue);                                         // 0
    // 0x402950 [0x4C91A0]
    virtual void Shutdown();                                                        // 1
    // 0x402be0 / 0x402c50 [0x4C9410 / 0x4C9480]: only while connected to the gateway.
    virtual void RequestShardList();                                                // 2
    virtual void RequestShardListPing();                                            // 3
    // 0x402a30 [0x4C9290]: 0x6102 to the gateway; remembers the ID (lower case) and the password.
    // The client sends and keeps no flag byte (byFlag is unused there).
    virtual bool Login(const char* pszID, const char* pszPassword, WORD wShardID,
                       BYTE byFlag);                                                // 4
    // 0x402cc0 [0x4C94F0]: drops the session and the queued messages and connects to the last server
    // again.
    virtual BOOL Reconnect();                                                       // 5
    // 0x402e70 [0x4C9700]
    virtual bool OpenDatagram();                                                    // 6
    // 0x402b70 / 0x402ba0 [0x4C93A0 / 0x4C93D0]: posts an empty message to the client task (CClientProcess
    // connects to the download server / cancels the download).
    virtual bool PostConnectDownload();                                                  // 7
    virtual bool PostCancelDownload();                                                  // 8
    // 0x402980 [0x4C91D0]
    virtual CMsg* AllocMsg(WORD wOpcode, BOOL bEncrypted);                          // 9
    // 0x4029b0 [0x4C9200]
    virtual LONG ReleaseMsg(CMsg* pMsg);                                            // 10
    // 0x4029d0 [0x4C9220]: sends to the server session and releases the message; -1 without a session.
    virtual int SendMsg(CMsg* pMsg);                                                // 11
    // 0x402e00, 0x402200, 0x402210, 0x402220, 0x402230 [0x4C9630, 0x4C8A50, 0x4C8A60, 0x4C8A70,
    // 0x4C8A80]
    virtual CQueMT9x<CMsg*>* GetRecvQueue();                                         // 12
    virtual ClientPatchFileList* GetPatchFileList();                                // 13
    virtual ClientFarmList* GetFarmList();                                          // 14
    virtual ClientShardList* GetShardList();                                        // 15
    virtual CLIENTNET_SHARED* GetShared();                                          // 16
    // 0x402eb0 [0x4C9740]: datagram message with the own slot and the pair value of (own slot, bySlot)
    // (0xFFFF when out of the table).
    virtual CMsg* CreatePeerMsg(WORD wOpcode, BYTE bySlot);                         // 17
    // 0x402f60 [0x4C97A0]: slot 0 is the server address. Releases the message only when it was sent.
    virtual int SendToPeer(BYTE bySlot, CMsg* pMsg);                                // 18
    // 0x403010 [0x4C9850]
    virtual int SendPeerHello(BYTE bySlot);                                         // 19
    // 0x402fe0 [0x4C9820]
    virtual void GetLocalAddress(DWORD* pdwIP, ClientNetString* pstrHostName);      // 20
    // 0x403040 [0x4C9880]: copies the unread part of pMsg to every other peer, then releases pMsg.
    virtual LONG BroadcastToPeers(CMsg* pMsg);                                      // 21
    // 0x403150 [0x4C9990]
    virtual void HelloAllPeers();                                                   // 22
    // 0x402240 / 0x402260 [0x4C8A90 / 0x4C8AB0]: last write time of a client file.
    virtual int GetFileTime(const char* pszPath, FILETIME* pftLastWrite);           // 23
    virtual BOOL IsFileTime(const char* pszPath, DWORD dwLow, DWORD dwHigh);        // 24
    // 0x402e10, 0x402e20, 0x402e30, 0x402970, 0x4022b0, 0x401000 [0x4C9640, 0x4C9650, 0x4C9660,
    // 0x4C91C0, 0x4C8B00, 0x4C76C0]
    virtual ClientNoticeVector* GetNotices();                                       // 25
    virtual BOOL IsConnected();                                                     // 26
    virtual void GetBlockInfo(ClientNetString* pstrReason,
                              ClientNetString* pstrEndTime);                        // 27
    virtual BYTE IsConnecting();                                                    // 28
#ifdef SRO_CLIENT
    // The 0x6902 data (+34..+3B): the server notice the client shows on a disconnect.
    virtual void GetServerNotice(SServerNotice* pNotice);                           // 29
    // 0x4C96A0: 0x6323 with the string to the server session (answered by 0xA323). The
    // message is not released.
    virtual int SendStringRequest(const ClientNetString* pstr);                     // 30
    // The title screen selects format 1 (service mode 1) or 4.
    virtual void SetShardListFormat(DWORD dwFormat);                                // 31
    // 0x402390, scalar deleting 0x402370 [0x4C8BF0, 0x4C8BC0]
    virtual ~CClientNet();                                                          // 32
#else
    // Copies the 0x6902 data (+34..+3B) as two dwords.
    virtual void GetShared34(DWORD* pdw);                                           // 29
    virtual void SetShardListFormat(DWORD dwFormat);                                // 30
    // 0x402390, scalar deleting 0x402370
    virtual ~CClientNet();                                                          // 31
#endif

public:
    DWORD       m_dwShardListFormat;    // +4   not initialised; see ReadShardList
    CNetEngine  m_NetEngine;            // +8
    CTask*      m_pClientTask;          // +3DC task of the CClientProcess proactor
};

C_ASSERT(FIELD_OFFSET(CClientNet, m_NetEngine) == 8);
C_ASSERT(sizeof(CClientNet) == 0x3E0);

// 0x4b8530 / 0x4b8534 [0xEE5D80 / 0xEE5D84]: proactor IDs of the engine's I/O task and of the client task.
extern DWORD g_dwNetIoTaskID;
extern DWORD g_dwClientTaskID;

// 0x50ca70 [0x115E460]
extern CLIENTNET_SHARED g_ClientNetShared;
// 0x50cab0 [0x115E4A8]
extern CClientNet g_ClientNet;
// 0x4cb9f8 [0x115B0C0]
extern CClientNet* g_pClientNet;
// 0x4cb9fc [0x115B0C4] (defined in Common/Framework/MassiveMsg.cpp)
extern IBSNet* g_pBSNet;
