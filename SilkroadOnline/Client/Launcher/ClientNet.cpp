#include "Launcher/ClientNet.h"

#include <string.h>

#include "BSLib/thread/Task.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "BSNet/Session.h"
#include "Launcher/ClientProcess.h"

DWORD g_dwNetIoTaskID = NETENGINE_TASK_IO;
DWORD g_dwClientTaskID = 0x01000000;

IBSNet* g_pBSNet;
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
// BUG(LD-006): pszArg is copied before the NULL test further down.
BYTE CClientNet::Start(DWORD dwStartMode, DWORD dwTaskParam, BYTE byLocale,
                       const char* pszClientName, DWORD dwVersion,
                       const GatewayAddrMap* pGateways, BYTE* pbyGatewayID, WORD wPort,
                       const char* pszArg, DWORD, DWORD dw1CC)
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
    g_ClientNetShared.strArg.assign(pszArg, strlen(pszArg));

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

    std::string strHost;
    for (GatewayAddrMap::const_iterator it = pGateways->begin(); it != pGateways->end(); ++it)
    {
        strHost.assign(it->second.second, 0, std::string::npos);
        *pbyGatewayID = it->second.first;
        if (!g_pBSNet->Connect(strHost.c_str(), wPort, NULL, g_dwClientTaskID, 0))
            continue;

        m_pClientTask = g_pBSNet->GetProactor(g_dwClientTaskID);
        g_pClientNetData->m_dwConnectTick = GetTickCount();
        g_pClientNetData->m_dwLastSendTick = GetTickCount();
        g_pClientNetData->m_bReconnecting = 0;
        g_pClientNetData->m_strServerHost.assign(strHost, 0, std::string::npos);
        g_pClientNetData->m_wServerPort = wPort;
        g_pClientNetData->m_b159 = 0;
        if (!pszArg || !lstrlenA(pszArg))
            return CLIENTNET_START_OK_NO_ARG;

        g_pClientNetData->m_strArg.assign(pszArg, strlen(pszArg));
        g_ClientNetShared.dw0 = 0;
        g_ClientNetShared.dw20 = 0;
        g_ClientNetShared.b24 = 0;
        g_ClientNetShared.dw2C = 0;
        g_ClientNetShared.b30 = 0;
        g_pClientNetData->m_dw1CC = dw1CC;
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
    if (!g_pClientNetData->m_listF4.size())
        return false;
    DWORD dwMode = g_pClientNetData->m_dwStartMode;
    if (dwMode != 2 && dwMode != 3)
        return false;

    CMsg* pMsg = g_pClientNet->AllocMsg(GATEWAY_MSG_LOGIN_REQ, TRUE);
    pMsg->WriteBytes(&g_pClientNetData->m_byLocale, 1);
    *pMsg << pszID;
    *pMsg << pszPassword;
    pMsg->WriteBytes(&wShardID, 2);
    pMsg->WriteBytes(&byFlag, 1);
    SendMsg(pMsg);

    g_pClientNetData->m_strUserID.assign(pszID, strlen(pszID));
    g_pClientNetData->m_strPassword.assign(pszPassword, strlen(pszPassword));
    g_pClientNetData->m_byLoginFlag = byFlag;
    std::string& strID = g_pClientNetData->m_strUserID;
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
    g_pClientNetData->m_str3C.erase(g_pClientNetData->m_str3C.begin(),
                                    g_pClientNetData->m_str3C.end());
    g_pClientNetData->m_w58 = 0;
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

bool CClientNet::PostNotify2F01()
{
    CMsg* pMsg = AllocMsg(LAUNCHER_MSG_NOTIFY_2F01, FALSE);
    m_pClientTask->m_pQueue->Push(pMsg);
    return true;
}

bool CClientNet::PostNotify2F02()
{
    if (!g_pBSNet)
        return false;
    CMsg* pMsg = AllocMsg(LAUNCHER_MSG_NOTIFY_2F02, FALSE);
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

CQueMT9x<CMsg>* CClientNet::GetRecvQueue()
{
    return &g_pClientNetData->m_RecvQueue;
}

ClientPatchFileList* CClientNet::GetPatchFileList()
{
    return &g_pClientNetData->m_listPatchFiles;
}

ClientIDNameList* CClientNet::GetListE8()
{
    return &g_pClientNetData->m_listE8;
}

ClientIDNameList* CClientNet::GetListF4()
{
    return &g_pClientNetData->m_listF4;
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

void CClientNet::GetLocalAddress(DWORD* pdwIP, std::string* pstrHostName)
{
    *pdwIP = g_pClientNetData->m_dwLocalIP;
    pstrHostName->assign(g_pClientNetData->m_strLocalHostName, 0, std::string::npos);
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

ClientServerEntryVector* CClientNet::GetServerEntries()
{
    return &g_pClientNetData->m_vecServers;
}

BOOL CClientNet::IsConnected()
{
    return g_pClientNetData->m_dwSessionID != 0;
}

void CClientNet::GetStrings1D0(std::string* pstr1D0, std::string* pstr1EC)
{
    pstr1D0->assign(g_pClientNetData->m_str1D0, 0, std::string::npos);
    pstr1EC->assign(g_pClientNetData->m_str1EC, 0, std::string::npos);
}

BYTE CClientNet::IsConnecting()
{
    return g_pClientNetData->m_bConnecting;
}

void CClientNet::GetShared34(DWORD* pdw)
{
    pdw[0] = g_ClientNetShared.adw34[0];
    pdw[1] = g_ClientNetShared.adw34[1];
}

void CClientNet::SetDword4(DWORD dw)
{
    m_dw4 = dw;
}
