#pragma once

#include <winsock2.h>
#include <windows.h>
#include <list>
#include <string>
#include <vector>

#include "BSNet/Msg.h"
#include "BSNet/QueMT.h"
#include "Launcher/AutoFileManager.h"
#include "Launcher/PeerTable.h"

// A file of the patch list (0x324 bytes, filled by CClientProcess).
struct CLIENT_PATCH_FILE
{
    DWORD   dwID;                   // +0
    char    szName[MAX_PATH];       // +4
    char    szPath[MAX_PATH];       // +108
    DWORD   dwSize;                 // +20C
    BYTE    bPacked;                // +210 szPath is a pack directory
    BYTE    ab211[0xB];             // +211
    DWORD   dw21C;                  // +21C
    char    szLocalPath[MAX_PATH];  // +220
};

C_ASSERT(FIELD_OFFSET(CLIENT_PATCH_FILE, dwSize) == 0x20C);
C_ASSERT(FIELD_OFFSET(CLIENT_PATCH_FILE, szLocalPath) == 0x220);
C_ASSERT(sizeof(CLIENT_PATCH_FILE) == 0x324);

// An ID and a name (0x20 bytes): entries of the two name lists. The generated destructor is
// 0x4020b0.
struct CLIENT_ID_NAME
{
    DWORD       dwID;               // +0
    std::string strName;            // +4
};

C_ASSERT(sizeof(CLIENT_ID_NAME) == 0x20);

// Entry of the vector at CClientNetData +0x1BC (0x48 bytes, filled by CClientProcess). The
// generated destructor is 0x402010.
struct CLIENT_SERVER_ENTRY
{
    std::string strName;            // +0
    std::string strValue;           // +1C
    BYTE        abData[16];         // +38
};

C_ASSERT(sizeof(CLIENT_SERVER_ENTRY) == 0x48);

typedef std::list<CLIENT_PATCH_FILE*> ClientPatchFileList;
typedef std::list<CLIENT_ID_NAME*> ClientIDNameList;
typedef std::vector<CLIENT_SERVER_ENTRY*> ClientServerEntryVector;

// State of the launcher's connection (0x2A0 bytes, g_pClientNetData), created by the CClientNet
// constructor. Fields the constructor leaves alone are marked.
class CClientNetData
{
public:
    // 0x4016a0
    CClientNetData();
    // 0x4018c0: deletes the entries of the containers and the pair table.
    ~CClientNetData();

public:
    BYTE                    m_byLocale;         // +0
    std::string             m_strClientName;    // +4
    DWORD                   m_dwVersion;        // +20
    DWORD                   m_dwTaskParam;      // +24  not initialised
    DWORD                   m_dwStartMode;      // +28  not initialised; login needs 2 or 3
    DWORD                   m_dwServerType;     // +2C  not initialised; 1 gateway, 2 agent
    DWORD                   m_dwSessionID;      // +30
    BYTE                    m_bConnecting;      // +34
    DWORD                   m_dwLoginToken;     // +38  not initialised
    std::string             m_str3C;            // +3C
    WORD                    m_w58;              // +58  not initialised
    std::string             m_str5C;            // +5C
    WORD                    m_w78;              // +78  not initialised
    std::string             m_strServerHost;    // +7C
    WORD                    m_wServerPort;      // +98  not initialised
    std::string             m_strUserID;        // +9C  lower case
    std::string             m_strPassword;      // +B8
    DWORD                   m_dwConnectTick;    // +D4  not initialised
    DWORD                   m_dwD8;             // +D8  not initialised
    ClientPatchFileList     m_listPatchFiles;   // +DC
    ClientIDNameList        m_listE8;           // +E8
    ClientIDNameList        m_listF4;           // +F4  login needs entries
    DWORD                   m_dwLastSendTick;   // +100 not initialised
    CFileTransMgrFM         m_FileTransMgr;     // +104
    std::string             m_strArg;           // +13C
    BYTE                    m_bReconnecting;    // +158 not initialised
    BYTE                    m_b159;             // +159 not initialised
    CQueMT9x<CMsg>          m_RecvQueue;        // +15C
    ClientServerEntryVector m_vecServers;       // +1BC
    DWORD                   m_dw1CC;            // +1CC not initialised
    std::string             m_str1D0;           // +1D0
    std::string             m_str1EC;           // +1EC
    BYTE                    m_byLoginFlag;      // +208 not initialised
    sockaddr_in             m_ServerAddr;       // +20C datagram address of slot 0
    DWORD                   m_dw21C;            // +21C
    DWORD                   m_dwLocalIP;        // +220
    std::string             m_strLocalHostName; // +224
    WORD                    m_w240;             // +240
    BYTE                    m_bySelfSlot;       // +242
    PEER_PAIR_TABLE*        m_pPairTable;       // +244
    CPeerTable              m_PeerTable;        // +248
};

C_ASSERT(FIELD_OFFSET(CClientNetData, m_dwLoginToken) == 0x38);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strServerHost) == 0x7C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_listPatchFiles) == 0xDC);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_FileTransMgr) == 0x104);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strArg) == 0x13C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_RecvQueue) == 0x15C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_vecServers) == 0x1BC);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_ServerAddr) == 0x20C);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_strLocalHostName) == 0x224);
C_ASSERT(FIELD_OFFSET(CClientNetData, m_PeerTable) == 0x248);
C_ASSERT(sizeof(CClientNetData) == 0x2A0);

// 0x4cb9f4
extern CClientNetData* g_pClientNetData;
