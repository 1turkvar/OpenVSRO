#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSNet/Msg.h"
#include "BSNet/QueMT.h"
#include "Launcher/FileTransMgrFM.h"
#include "BSLib/PoolStl.h"
#include "Launcher/PeerTable.h"
#ifdef SRO_CLIENT
#include <list>
#include <string>
#include <vector>
#include "client/SShardInfo.h"
#endif

// The game client (sro_client) carries the same network object and state block (CClientNet
// 0x4C8B20.., CClientNetData 0x4C7E20 / 0x4C8040). Its copy allocates the strings and lists from
// its locked pool, which is the client build's std::allocator (the launcher's locked pool is
// LString / LList); it has no login flag byte.
#ifdef SRO_CLIENT
typedef std::string ClientNetString;
#else
typedef LString ClientNetString;
#endif

// A file of the patch list of 0xA100 (0x324 bytes). szLocalPath and ftLastWrite are filled
// while the files are downloaded.
struct CLIENT_PATCH_FILE
{
    DWORD       dwID;                   // +0
    char        szName[MAX_PATH];       // +4
    char        szPath[MAX_PATH];       // +108 directory below the client directory, or the
                                        //      pack file directory when bPacked
    DWORD       dwSize;                 // +20C
    BYTE        bPacked;                // +210 goes into a pack file
    FILETIME    ftLastWrite;            // +214 of the received file
    DWORD       dwReceivedSize;         // +21C 0 until the file is received
    char        szLocalPath[MAX_PATH];  // +220 where the file is received
};

C_ASSERT(FIELD_OFFSET(CLIENT_PATCH_FILE, dwSize) == 0x20C);
C_ASSERT(FIELD_OFFSET(CLIENT_PATCH_FILE, ftLastWrite) == 0x214);
C_ASSERT(FIELD_OFFSET(CLIENT_PATCH_FILE, szLocalPath) == 0x220);
C_ASSERT(sizeof(CLIENT_PATCH_FILE) == 0x324);

// A farm of the shard list of 0xA101 (0x20 bytes). The generated destructor is 0x4020b0.
struct CLIENT_FARM
{
    BYTE        byID;                   // +0
    ClientNetString strName;                // +4
};

C_ASSERT(sizeof(CLIENT_FARM) == 0x20);

#ifdef SRO_CLIENT
// The client names the shard SShardInfo (client/SShardInfo.h, the same 0x28 bytes).
typedef SShardInfo CLIENT_SHARD;
#else
// A shard of the shard list of 0xA101 (0x28 bytes).
struct CLIENT_SHARD
{
    CLIENT_SHARD()
    {
        wID = 0;
        wCurUsers = 0;
        wMaxUsers = 0;
        byStatus = 0;
        byFarmID = 0;
    }

    WORD        wID;                    // +0
    ClientNetString strName;                // +4
    WORD        wCurUsers;              // +20
    WORD        wMaxUsers;              // +22
    BYTE        byStatus;               // +24
    BYTE        byFarmID;               // +25 only sent in the list formats 1 and 4
};

C_ASSERT(FIELD_OFFSET(CLIENT_SHARD, wCurUsers) == 0x20);
C_ASSERT(FIELD_OFFSET(CLIENT_SHARD, byFarmID) == 0x25);
C_ASSERT(sizeof(CLIENT_SHARD) == 0x28);
#endif

// Date and time as the gateway sends it (16 bytes); the last four bytes are not used.
struct PACKET_DATETIME
{
    WORD        wYear;                  // +0
    WORD        wMonth;                 // +2
    WORD        wDay;                   // +4
    WORD        wHour;                  // +6
    WORD        wMinute;                // +8
    WORD        wSecond;                // +A
    DWORD       dwC;                    // +C
};

C_ASSERT(sizeof(PACKET_DATETIME) == 16);

// A notice of 0xA104 (0x48 bytes). The generated destructor is 0x402010.
struct CLIENT_NOTICE
{
    ClientNetString strSubject;         // +0
    ClientNetString strArticle;         // +1C
    PACKET_DATETIME Date;               // +38
};

C_ASSERT(FIELD_OFFSET(CLIENT_NOTICE, Date) == 0x38);
C_ASSERT(sizeof(CLIENT_NOTICE) == 0x48);

#ifdef SRO_CLIENT
typedef std::list<CLIENT_PATCH_FILE*> ClientPatchFileList;
typedef std::list<CLIENT_FARM*> ClientFarmList;
typedef std::list<CLIENT_SHARD*> ClientShardList;
typedef std::vector<CLIENT_NOTICE*> ClientNoticeVector;
#else
typedef LList<CLIENT_PATCH_FILE*>::Type ClientPatchFileList;
typedef LList<CLIENT_FARM*>::Type ClientFarmList;
typedef LList<CLIENT_SHARD*>::Type ClientShardList;
typedef LVector<CLIENT_NOTICE*>::Type ClientNoticeVector;
#endif

// Server types of m_dwServerType (the name in 0x2001).
enum
{
    CLIENT_SERVER_GATEWAY   = 1,
    CLIENT_SERVER_AGENT     = 2,
};

// State of the launcher's connection (0x2A0 bytes, g_pClientNetData), created by the CClientNet
// constructor. Fields the constructor leaves alone are marked. The client's copy (0x29C bytes,
// g_pClientNetData 0x115B0BC) has no m_byLoginFlag, so every field from m_ServerAddr on sits 4
// bytes lower.
class CClientNetData
{
public:
    // 0x4016a0 (sro_client 0x4C7E20)
    CClientNetData();
    // 0x4018c0 (sro_client 0x4C8040): deletes the entries of the containers and the pair table.
    ~CClientNetData();

public:
    BYTE                    m_byLocale;         // +0
    ClientNetString         m_strClientName;    // +4
    DWORD                   m_dwVersion;        // +20
    DWORD                   m_dwTaskParam;      // +24  not initialised; the dialog window
    DWORD                   m_dwStartMode;      // +28  not initialised; login needs 2 or 3
    DWORD                   m_dwServerType;     // +2C  not initialised; CLIENT_SERVER_*
    DWORD                   m_dwSessionID;      // +30
    BYTE                    m_bConnecting;      // +34
    DWORD                   m_dwLoginToken;     // +38  not initialised
    ClientNetString         m_strAgentHost;     // +3C  from 0xA102
    WORD                    m_wAgentPort;       // +58  not initialised
    ClientNetString         m_strDownloadHost;  // +5C  from 0xA100
    WORD                    m_wDownloadPort;    // +78  not initialised
    ClientNetString         m_strServerHost;    // +7C
    WORD                    m_wServerPort;      // +98  not initialised
    ClientNetString         m_strUserID;        // +9C  lower case
    ClientNetString         m_strPassword;      // +B8
    DWORD                   m_dwConnectTick;    // +D4  not initialised
    DWORD                   m_dwNewVersion;     // +D8  not initialised; from 0xA100
    ClientPatchFileList     m_listPatchFiles;   // +DC
    ClientFarmList          m_listFarms;        // +E8
    ClientShardList         m_listShards;       // +F4  login needs entries
    DWORD                   m_dwLastSendTick;   // +100 not initialised
    CFileTransMgrFM         m_FileTransMgr;     // +104
    ClientNetString         m_strClientPath;    // +13C
    BYTE                    m_bReconnecting;    // +158 not initialised; the session is
                                                //      closed on purpose
    BYTE                    m_bPatchNeeded;     // +159 not initialised
    CQueMT9x<CMsg*>          m_RecvQueue;        // +15C
    ClientNoticeVector      m_vecNotices;       // +1BC
    DWORD                   m_bUseMsgQueue;     // +1CC not initialised; CClientProcess
                                                //      queues its notifications instead of
                                                //      posting them to the window
    ClientNetString         m_strBlockReason;   // +1D0 from 0xA102
    ClientNetString         m_strBlockEndTime;  // +1EC from 0xA102, formatted
#ifndef SRO_CLIENT
    BYTE                    m_byLoginFlag;      // +208 not initialised
#endif
    sockaddr_in             m_ServerAddr;       // +20C datagram address of slot 0
    DWORD                   m_dw21C;            // +21C
    DWORD                   m_dwLocalIP;        // +220
    ClientNetString         m_strLocalHostName; // +224
    WORD                    m_wPeerParam;       // +240 from 0x2012
    BYTE                    m_bySelfSlot;       // +242
    PEER_PAIR_TABLE*        m_pPairTable;       // +244
    CPeerTable              m_PeerTable;        // +248
};

C_ASSERT(FIELD_OFFSET(CClientNetData, m_dwLoginToken) == 0x38);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strServerHost) == 0x7C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_listPatchFiles) == 0xDC);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_FileTransMgr) == 0x104);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strClientPath) == 0x13C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_RecvQueue) == 0x15C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_vecNotices) == 0x1BC);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_bUseMsgQueue) == 0x1CC);
#ifdef SRO_CLIENT
C_ASSERT(FIELD_OFFSET(CClientNetData, m_ServerAddr) == 0x208);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_dwLocalIP) == 0x21C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strLocalHostName) == 0x220);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_bySelfSlot) == 0x23E);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_pPairTable) == 0x240);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_PeerTable) == 0x244);
C_ASSERT(sizeof(CClientNetData) == 0x29C);
#else
C_ASSERT(FIELD_OFFSET(CClientNetData, m_ServerAddr) == 0x20C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strLocalHostName) == 0x224);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_PeerTable) == 0x248);
C_ASSERT(sizeof(CClientNetData) == 0x2A0);
#endif

// 0x4cb9f4 (sro_client 0x115B0BC)
extern CClientNetData* g_pClientNetData;
