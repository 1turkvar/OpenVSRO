#include "SMNet.h"

#include "BSNet/Msg.h"
#include "BSNet/Session.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Framework/SMCSetting.h"
#include "ServerArchitecture.h"
#include "SMProcess.h"

extern sSMCSetting g_SMCSetting;

CSMNet g_SMNet;
ISMNet* g_pSMNet = NULL;

// 0x422DA0
BYTE CSMNet::Start(HWND hWnd)
{
    g_pSMNet = this;
    g_pBSNet = &m_NetEngine;

    BSNET_INIT_PARAM param;
    param.aSocket[1].dwSendMode = 1;
    param.nRecvFileType = 1;
    param.nSendFileType = 1;
    param.dwFileCacheLimit = 0;
    param.aSocket[0].dwSendMode = 0;
    param.aSocket[1].dwSessionParam = SMC_TASK_MAIN;
    param.dwFlags = 2;              // no listener; the maintainer runs (dwFlags != 0)
    param.dw8C = 0x112;
    param.dw90 = 0x12A;
    param.aSocket[1].nSendQueueLimit = -1;
    if (!g_pBSNet->Initialize(param))
    {
        Shutdown();
        return 5;
    }
    if (!g_pBSNet->StartProactorWorkers(NETENGINE_TASK_IO, 0, 0, 0, 0, NULL))
    {
        Shutdown();
        return 6;
    }
    if (!g_pBSNet->RegisterProactor(SMC_TASK_MAIN, NULL, &CSMProcess::classCSMProcess, hWnd))
        return 7;
    if (!g_pBSNet->StartProactorWorkers(SMC_TASK_MAIN, 1, 0, 0, 0, NULL))
        return 8;
    m_dwSessionID = g_pBSNet->Connect(g_SMCSetting.szDivisionManagerIP,
                                      g_SMCSetting.wDivisionManagerPort, NULL, SMC_TASK_MAIN, 0);
    if (!m_dwSessionID)
        return 9;
    m_pTask = g_pBSNet->GetProactor(SMC_TASK_MAIN);
    m_dwLastSendTick = 0;
    return 0;
}

// 0x422F70
int CSMNet::Shutdown()
{
    return m_NetEngine.Shutdown();
}

// 0x422F80
CMsg* CSMNet::AllocMsg(WORD wOpcode)
{
    CMsg* pMsg = m_NetEngine.AllocMsg(FALSE);
    pMsg->SetOpcode(wOpcode);
    return pMsg;
}

// 0x422FA0
LONG CSMNet::ReleaseMsg(CMsg* pMsg)
{
    return m_NetEngine.ReleaseMsg(pMsg);
}

// 0x422FC0
bool CSMNet::SendMsg(CMsg* pMsg)
{
    if (!m_dwSessionID)
    {
        m_NetEngine.ReleaseMsg(pMsg);
        return false;
    }
    m_NetEngine.SendMsg(m_dwSessionID, pMsg);
    m_NetEngine.ReleaseMsg(pMsg);
    UpdateLastSendTick();
    return true;
}

// 0x423020
bool CSMNet::SendMsgToShardManager(WORD wShardID, CMsg* pMsg)
{
    CERT_SHARD* pShard = g_ServerArchitecture.FindShard(wShardID);
    SERVER_BODY* pManager = NULL;
    if (pShard)
        pManager = g_ServerArchitecture.FindServerBody(pShard->wManagerID);
    if (!pManager)
    {
        m_NetEngine.ReleaseMsg(pMsg);
        return false;
    }
    CMsg* pRelay = m_NetEngine.AllocMsg(FALSE);
    pRelay->SetOpcode(0x7203);
    WORD wOpcode = pMsg->GetOpcode();
    pRelay->WriteBytes(&pManager->wID, 2);
    pRelay->WriteBytes(&wOpcode, 2);
    pRelay->WriteBytes(pMsg->PtrAt(pMsg->GetReadPos()), pMsg->GetUnreadSize());
    m_NetEngine.SendMsg(m_dwSessionID, pRelay);
    m_NetEngine.ReleaseMsg(pRelay);
    m_NetEngine.ReleaseMsg(pMsg);
    return true;
}

// 0x421770
BYTE CSMNet::SetConnected(BYTE bConnected)
{
    m_bConnected = bConnected;
    return bConnected;
}

// 0x421780
BYTE CSMNet::IsConnected()
{
    return m_bConnected;
}

// 0x423130
DWORD CSMNet::UpdateLastSendTick()
{
    m_dwLastSendTick = GetTickCount();
    return m_dwLastSendTick;
}

// 0x423150
DWORD CSMNet::GetLastSendTick()
{
    return m_dwLastSendTick;
}

// 0x421790
DWORD CSMNet::GetSessionID()
{
    return m_dwSessionID;
}

// 0x4217A0
IBSNet* CSMNet::GetNetEngine()
{
    return &m_NetEngine;
}

// 0x4217B0
DWORD CSMNet::GetDivisionManagerSessionID()
{
    return m_dwSessionID;
}
