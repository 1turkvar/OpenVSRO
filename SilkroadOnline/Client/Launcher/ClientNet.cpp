#include "Launcher/ClientNet.h"

#include <string.h>

#include "BSLib/thread/Task.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "BSNet/Session.h"
#ifdef SRO_CLIENT
#include "client/ClientProcess.h"           // the client's own CClientProcess (vftable 0xE1B454)
#else
#include "Launcher/ClientProcess.h"
#endif

DWORD g_dwNetIoTaskID = NETENGINE_TASK_IO;
DWORD g_dwClientTaskID = 0x01000000;

// g_pBSNet (0x4cb9fc) is defined by Common/Framework/MassiveMsg.cpp, which the launcher links for
// CClientProcess.
CClientNet* g_pClientNet;

// Dynamic initialiser 0x402120, destructor 0x402180.
CLIENTNET_SHARED g_ClientNetShared;
CClientNet g_ClientNet;

CClientNet::CClientNet()
{
    g_pClientNet = this;
    g_pClientNetData = new CClientNetData;
}

CClientNet::~CClientNet()
{
    Shutdown();
    if (g_pClientNetData)
        delete g_pClientNetData;
    g_pClientNetData = NULL;
}

// BUG(LD-005): a failure after the engine was initialised leaves it running and g_pBSNet set,
// so the next Start skips the setup and works without a client task.
// BUG(LD-006): pszClientPath is copied before the NULL test further down.
BYTE CClientNet::Start(DWORD dwStartMode, DWORD dwTaskParam, BYTE byLocale,
                       const char* pszClientName, DWORD dwVersion,
                       const GatewayAddrMap* pGateways, BYTE* pbyGatewayID, WORD wPort,
                       const char* pszClientPath, DWORD, DWORD bUseMsgQueue)
{
    g_pClientNetData->m_bConnecting = 1;

    if (!g_pBSNet)
    {
        g_pBSNet = &m_NetEngine;

        BSNET_INIT_PARAM param;
        param.nSendFileType = 1;
        param.aSocket[1].dwSendMode = 1;
        param.aSocket[1].dwSessionParam = g_dwClientTaskID;
        param.dwFlags = 2;
        param.dwFileCacheLimit = 0;
        param.dw8C = 0x112;
        param.dw90 = 0x12A;
        param.aSocket[0].dwSendMode = 0;
        param.nRecvFileType = 0;
        if (!g_pBSNet->Initialize(param))
        {
            Shutdown();
            return CLIENTNET_START_INIT_FAILED;
        }
        if (!g_pBSNet->StartProactorWorkers(g_dwNetIoTaskID, 1, 0, 0, 0, NULL))
        {
            Shutdown();
            return CLIENTNET_START_IO_TASK_FAILED;
        }
        if (!g_pBSNet->RegisterProactor(g_dwClientTaskID, NULL,
                                        &CClientProcess::classCClientProcess,
                                        (void*)(DWORD_PTR)dwTaskParam))
        {
            return CLIENTNET_START_REGISTER_FAILED;
        }
        if (!g_pBSNet->StartProactorWorkers(g_dwClientTaskID, 1, 0, 0, 0, NULL))
            return CLIENTNET_START_TASK_FAILED;
    }

    g_pClientNetData->m_strClientName.assign(pszClientName, strlen(pszClientName));
    g_ClientNetShared.strClientPath.assign(pszClientPath, strlen(pszClientPath));

    g_pClientNetData->m_byLocale = byLocale;
    g_pClientNetData->m_dwVersion = dwVersion;
    g_pClientNetData->m_dwStartMode = dwStartMode;
    g_pClientNetData->m_dwTaskParam = dwTaskParam;

    hostent* pHost = gethostbyname("localhost");
    if (!pHost)
        return CLIENTNET_START_NO_LOCALHOST;
    pHost = gethostbyname(pHost->h_name);
    if (!pHost)
        return CLIENTNET_START_NO_LOCAL_HOST;

    DWORD dwLocalIP;
    memcpy(&dwLocalIP, *pHost->h_addr_list, pHost->h_length);
    g_pClientNetData->m_dwLocalIP = dwLocalIP;
    g_pClientNetData->m_strLocalHostName.assign(pHost->h_name, strlen(pHost->h_name));

    ClientNetString strHost;
    for (GatewayAddrMap::const_iterator it = pGateways->begin(); it != pGateways->end(); ++it)
    {
        strHost.assign(it->second.second, 0, ClientNetString::npos);
        *pbyGatewayID = it->second.first;
        if (!g_pBSNet->Connect(strHost.c_str(), wPort, NULL, g_dwClientTaskID, 0))
            continue;

        m_pClientTask = g_pBSNet->GetProactor(g_dwClientTaskID);
        g_pClientNetData->m_dwConnectTick = GetTickCount();
        g_pClientNetData->m_dwLastSendTick = GetTickCount();
        g_pClientNetData->m_bReconnecting = 0;
        g_pClientNetData->m_strServerHost.assign(strHost, 0, ClientNetString::npos);
        g_pClientNetData->m_wServerPort = wPort;
        g_pClientNetData->m_bPatchNeeded = 0;
        if (!pszClientPath || !lstrlenA(pszClientPath))
            return CLIENTNET_START_OK_NO_ARG;

        g_pClientNetData->m_strClientPath.assign(pszClientPath, strlen(pszClientPath));
        g_ClientNetShared.dwDownloading = 0;
        g_ClientNetShared.dwFileCount = 0;
        g_ClientNetShared.byTotalPercent = 0;
        g_ClientNetShared.pCurrentFile = NULL;
        g_ClientNetShared.byFilePercent = 0;
        g_pClientNetData->m_bUseMsgQueue = bUseMsgQueue;
        return CLIENTNET_START_OK;
    }

    g_pClientNetData->m_bConnecting = 0;
    return CLIENTNET_START_NO_GATEWAY;
}

void CClientNet::Shutdown()
{
    if (g_pBSNet)
    {
        m_NetEngine.Shutdown();
        g_pBSNet = NULL;
    }
}

void CClientNet::RequestShardList()
{
    if (g_pClientNetData->m_dwServerType == 1)
    {
        CMsg* pMsg = g_pBSNet->AllocMsg(TRUE);
        pMsg->SetOpcode(GATEWAY_MSG_SHARD_LIST_REQ);
        g_pBSNet->SendMsg(g_pClientNetData->m_dwSessionID, pMsg);
        g_pBSNet->ReleaseMsg(pMsg);
        g_pClientNetData->m_dwLastSendTick = GetTickCount();
    }
}

void CClientNet::RequestShardListPing()
{
    if (g_pClientNetData->m_dwServerType == 1)
    {
        CMsg* pMsg = g_pBSNet->AllocMsg(TRUE);
        pMsg->SetOpcode(GATEWAY_MSG_SHARD_LIST_PING_REQ);
        g_pBSNet->SendMsg(g_pClientNetData->m_dwSessionID, pMsg);
        g_pBSNet->ReleaseMsg(pMsg);
        g_pClientNetData->m_dwLastSendTick = GetTickCount();
    }
}

bool CClientNet::Login(const char* pszID, const char* pszPassword, WORD wShardID, BYTE byFlag)
{
    if (!g_pClientNetData->m_listShards.size())
        return false;
    DWORD dwMode = g_pClientNetData->m_dwStartMode;
    if (dwMode != 2 && dwMode != 3)
        return false;

    CMsg* pMsg = g_pClientNet->AllocMsg(GATEWAY_MSG_LOGIN_REQ, TRUE);
    pMsg->WriteBytes(&g_pClientNetData->m_byLocale, 1);
    *pMsg << pszID;
    *pMsg << pszPassword;
    pMsg->WriteBytes(&wShardID, 2);
#ifndef SRO_CLIENT
    pMsg->WriteBytes(&byFlag, 1);
#endif
    SendMsg(pMsg);

    g_pClientNetData->m_strUserID.assign(pszID, strlen(pszID));
    g_pClientNetData->m_strPassword.assign(pszPassword, strlen(pszPassword));
#ifndef SRO_CLIENT
    g_pClientNetData->m_byLoginFlag = byFlag;
#endif
    ClientNetString& strID = g_pClientNetData->m_strUserID;
    _strlwr_s((char*)strID.c_str(), strID.size() + 1);
    return true;
}

BOOL CClientNet::Reconnect()
{
    g_pClientNetData->m_bReconnecting = 1;
    g_pClientNetData->m_strUserID.erase(g_pClientNetData->m_strUserID.begin(),
                                        g_pClientNetData->m_strUserID.end());
    g_pClientNetData->m_strPassword.erase(g_pClientNetData->m_strPassword.begin(),
                                          g_pClientNetData->m_strPassword.end());
    g_pClientNetData->m_strAgentHost.erase(g_pClientNetData->m_strAgentHost.begin(),
                                           g_pClientNetData->m_strAgentHost.end());
    g_pClientNetData->m_wAgentPort = 0;
    g_pClientNetData->m_dwServerType = 0;
    g_pBSNet->DisconnectSession(g_pClientNetData->m_dwSessionID, 1);
    g_pClientNetData->m_dwSessionID = 0;

    // Throws away whatever the client task did not handle yet.
    CMsg* pMsg = NULL;
    g_pClientNetData->m_RecvQueue.Stop();
    g_pClientNetData->m_RecvQueue.Pop(&pMsg, 0, TRUE);
    while (pMsg)
    {
        g_pBSNet->ReleaseMsg(pMsg);
        pMsg = NULL;
        g_pClientNetData->m_RecvQueue.Pop(&pMsg, 0, TRUE);
    }
    g_pClientNetData->m_RecvQueue.Start();

    return g_pBSNet->Connect(g_pClientNetData->m_strServerHost.c_str(),
                             g_pClientNetData->m_wServerPort, NULL, g_dwClientTaskID, 0) != 0;
}

bool CClientNet::OpenDatagram()
{
    if (!g_pBSNet->RegisterDatagramProactor(g_dwClientTaskID))
        return false;
    return g_pBSNet->OpenDatagramSocket(0) == 0;
}

bool CClientNet::PostConnectDownload()
{
    CMsg* pMsg = AllocMsg(LAUNCHER_MSG_CONNECT_DOWNLOAD, FALSE);
    m_pClientTask->m_pQueue->Push(pMsg);
    return true;
}

bool CClientNet::PostCancelDownload()
{
    if (!g_pBSNet)
        return false;
    CMsg* pMsg = AllocMsg(LAUNCHER_MSG_CANCEL_DOWNLOAD, FALSE);
    m_pClientTask->m_pQueue->Push(pMsg);
    return true;
}

CMsg* CClientNet::AllocMsg(WORD wOpcode, BOOL bEncrypted)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(bEncrypted);
    pMsg->SetOpcode(wOpcode);
    return pMsg;
}

LONG CClientNet::ReleaseMsg(CMsg* pMsg)
{
    return g_pBSNet->ReleaseMsg(pMsg);
}

// BUG(LD-004): without a session the message is not released.
int CClientNet::SendMsg(CMsg* pMsg)
{
    DWORD dwSessionID = g_pClientNetData->m_dwSessionID;
    if (!dwSessionID)
        return -1;

    // The original calls an empty function when the send reports a result.
    int nResult = g_pBSNet->SendMsg(dwSessionID, pMsg);
    g_pBSNet->ReleaseMsg(pMsg);
    g_pClientNetData->m_dwLastSendTick = GetTickCount();
    return nResult;
}

CQueMT9x<CMsg*>* CClientNet::GetRecvQueue()
{
    return &g_pClientNetData->m_RecvQueue;
}

ClientPatchFileList* CClientNet::GetPatchFileList()
{
    return &g_pClientNetData->m_listPatchFiles;
}

ClientFarmList* CClientNet::GetFarmList()
{
    return &g_pClientNetData->m_listFarms;
}

ClientShardList* CClientNet::GetShardList()
{
    return &g_pClientNetData->m_listShards;
}

CLIENTNET_SHARED* CClientNet::GetShared()
{
    return &g_ClientNetShared;
}

CMsg* CClientNet::CreatePeerMsg(WORD wOpcode, BYTE bySlot)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(wOpcode);
    pMsg->WriteBytes(&g_pClientNetData->m_bySelfSlot, 1);

    BYTE bySelf = g_pClientNetData->m_bySelfSlot;
    PEER_PAIR_TABLE* pTable = g_pClientNetData->m_pPairTable;
    BYTE nMax = pTable->m_nMax;
    DWORD dwValue;
    if (nMax < bySelf || nMax < bySlot)
        dwValue = 0xFFFF;
    else
        dwValue = pTable->m_vecValues[bySelf + bySlot * (nMax + 1)];
    pMsg->WriteBytes(&dwValue, 2);
    return pMsg;
}

// BUG(LD-004): a message that could not be sent, or that is for an empty slot, is not released.
int CClientNet::SendToPeer(BYTE bySlot, CMsg* pMsg)
{
    int nResult;
    if (bySlot)
    {
        PEER_ENTRY* pEntry = g_pClientNetData->m_PeerTable.GetSlot(bySlot);
        if (!pEntry)
            return CLIENTNET_ERR_NO_PEER;
        nResult = g_pBSNet->SendDatagram((const sockaddr*)&pEntry->m_Addr, pMsg);
    }
    else
    {
        nResult = g_pBSNet->SendDatagram((const sockaddr*)&g_pClientNetData->m_ServerAddr, pMsg);
    }
    if (!nResult)
        return 0;
    g_pBSNet->ReleaseMsg(pMsg);
    return nResult;
}

int CClientNet::SendPeerHello(BYTE bySlot)
{
    CMsg* pMsg = CreatePeerMsg(LAUNCHER_MSG_PEER_HELLO, bySlot);
    return SendToPeer(bySlot, pMsg);
}

void CClientNet::GetLocalAddress(DWORD* pdwIP, ClientNetString* pstrHostName)
{
    *pdwIP = g_pClientNetData->m_dwLocalIP;
    pstrHostName->assign(g_pClientNetData->m_strLocalHostName, 0, ClientNetString::npos);
}

LONG CClientNet::BroadcastToPeers(CMsg* pMsg)
{
    WORD wOpcode = pMsg->GetOpcode();
    BYTE nSlots = 0;
    PeerSlotVector::iterator it = g_pClientNetData->m_PeerTable.Begin(&nSlots);
    for (BYTE i = 0; i < nSlots; ++i, ++it)
    {
        if (*it && i != g_pClientNetData->m_bySelfSlot)
        {
            CMsg* pCopy = CreatePeerMsg(wOpcode, i);
            pCopy->WriteBytes(pMsg->m_pData + pMsg->m_wReadPos,
                              (WORD)(pMsg->m_wWritePos - pMsg->m_wReadPos));
            SendToPeer(i, pCopy);
        }
    }
    return ReleaseMsg(pMsg);
}

void CClientNet::HelloAllPeers()
{
    BYTE nSlots = 0;
    PeerSlotVector::iterator it = g_pClientNetData->m_PeerTable.Begin(&nSlots);
    for (BYTE i = 0; i < nSlots; ++i, ++it)
    {
        if (*it && i != g_pClientNetData->m_bySelfSlot)
            SendPeerHello(i);
    }
}

int CClientNet::GetFileTime(const char* pszPath, FILETIME* pftLastWrite)
{
    return GetPackFileTime(pszPath, &g_pClientNetData->m_FileTransMgr.m_Packer.m_FileManager,
                           pftLastWrite);
}

BOOL CClientNet::IsFileTime(const char* pszPath, DWORD dwLow, DWORD dwHigh)
{
    FILETIME ft;
    return GetPackFileTime(pszPath, &g_pClientNetData->m_FileTransMgr.m_Packer.m_FileManager,
                           &ft)
        && dwHigh == ft.dwHighDateTime && dwLow == ft.dwLowDateTime;
}

ClientNoticeVector* CClientNet::GetNotices()
{
    return &g_pClientNetData->m_vecNotices;
}

BOOL CClientNet::IsConnected()
{
    return g_pClientNetData->m_dwSessionID != 0;
}

void CClientNet::GetBlockInfo(ClientNetString* pstrReason, ClientNetString* pstrEndTime)
{
    pstrReason->assign(g_pClientNetData->m_strBlockReason, 0, ClientNetString::npos);
    pstrEndTime->assign(g_pClientNetData->m_strBlockEndTime, 0, ClientNetString::npos);
}

BYTE CClientNet::IsConnecting()
{
    return g_pClientNetData->m_bConnecting;
}

#ifdef SRO_CLIENT
void CClientNet::GetServerNotice(SServerNotice* pNotice)
{
    // Two dwords: b34, b35 and the padding, then dw38.
    memcpy(pNotice, &g_ClientNetShared.b34, sizeof(SServerNotice));
}

// BUG(CL-1050): the message is never released (the other senders release it after SendMsg).
int CClientNet::SendStringRequest(const ClientNetString* pstr)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(GATEWAY_MSG_STRING_REQ);
    *pMsg << pstr->c_str();
    return g_pBSNet->SendMsg(g_pClientNetData->m_dwSessionID, pMsg);
}
#else
void CClientNet::GetShared34(DWORD* pdw)
{
    // Two dwords: b34, b35 and the padding, then dw38.
    memcpy(pdw, &g_ClientNetShared.b34, 8);
}
#endif

void CClientNet::SetShardListFormat(DWORD dwFormat)
{
    m_dwShardListFormat = dwFormat;
}
