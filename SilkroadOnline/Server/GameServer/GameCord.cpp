#include "GameServer/Game.h"

#include <algorithm>
#include <list>

#include "BSLib/BSDebug.h"
#include "ServerFramework/CertArch.h"
#include "ServerFramework/ServerBody.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameWorldExtern.h"
#include "GameServer/MainProcess.h"

// The cords of the game server to its peers, the game servers of the shard that come and go
// and the timer jobs of the game.

// sub_416E90 (peer in esi): a cord to a peer was established.
void MainProcess_OnCordEstablished(SERVER_CORD* pCord, SERVER_BODY* pPeer)
{
    if (pPeer->pModule == CertModule_FindByName("SR_GameServer"))
    {
        Map_SetGameServerOnline(pPeer->wID, TRUE);
        LogPrintf(0, "Connected to GameServer [#%d]", pPeer->wID);
    }
    else if (pPeer->pModule == CertModule_FindByName("AgentServer"))
    {
        LogPrintf(0, "Connected to AgentServer [#%d]", pPeer->wID);
    }
    else if (pPeer->pModule == CertModule_FindByName("FarmManager"))
    {
        LogPrintf(0, "Connected to FarmManager [#%d]", pPeer->wID);
    }
    else
    {
        CERT_MODULE* pModule = pPeer->pModule;
        if (pModule == CertModule_FindByName("SR_ShardManager"))
        {
            LogPrintf(0, "Connected to ShardManager [#%d]", pPeer->wID);
            g_dwShardManagerSession = pCord->dwSessionID;
        }
        else
        {
            LogPrintf(0x1000000, "Connected to Unknown Module!! [#%d - Name: %s]", pPeer->wID,
                      pModule->szName);
        }
    }
}

// sub_416F80 (game in ebx, peer in esi): a cord to a peer closed.
void Game_OnCordClosed(CGame* pGame, SERVER_BODY* pPeer)
{
    if (pPeer->pModule == CertModule_FindByName("SR_GameServer"))
    {
        Map_SetGameServerOnline(pPeer->wID, FALSE);
        LogPrintf(0x2000000, "Disconnected from GameServer! [#%d]", pPeer->wID);
    }
    else if (pPeer->pModule == CertModule_FindByName("AgentServer"))
    {
        LogPrintf(0x2000000, "Disconnected from AgentServer! [#%d]", pPeer->wID);
        pGame->OnAgentServerClosed(pPeer->wID);
    }
    else if (pPeer->pModule == CertModule_FindByName("FarmManager"))
    {
        LogPrintf(0x2000000, "Disconnected from FarmManager! [#%d]", pPeer->wID);
    }
    else
    {
        CERT_MODULE* pModule = pPeer->pModule;
        if (pModule == CertModule_FindByName("SR_ShardManager"))
        {
            LogPrintf(0x2000000,
                      "Disconnected from ShardManager, all user connections will be lost (but, "
                      "data saved)!!! [#%d]",
                      pPeer->wID);
            pGame->OnShardManagerClosed();
            g_dwShardManagerSession = 0;
        }
        else
        {
            LogPrintf(0x2000000, "Diconnected from unknown server!! [#%d - Name: %s]",
                      pPeer->wID, pModule->szName);
        }
    }
}

// sub_417A80 (game in eax): every player is disconnected (the count is taken first, then as
// many steps of the iterator).
void CGame::OnShardManagerClosed()
{
    GamePCMap::iterator it = m_mapPCByJID.begin();
    DWORD dwCount = (DWORD)m_mapPCByJID.size();
    for (DWORD i = 0; i < dwCount; ++i)
    {
        CGObjPC* pPC = it->second;
        GObjPC_BackupData(pPC, -1, 0);
        GObjPC_Disconnect(pPC, 4);
        ++it;
    }
    SiegeFortressMgr_OnServerClosed(GetSingleton_CSiegeFortressMgr());
    GameWorldInstanceMgr_Clear(GetSingleton_CGameWorldInstanceMgr());
}

// sub_417B30 (__stdcall): the players of the agent server are disconnected. Slot 157 is called
// for every player, not only for those of the agent server.
void CGame::OnAgentServerClosed(WORD wAgentServerID)
{
    std::list<CGObjPC*> lstPC;
    GamePCMap::iterator it = m_mapPCByJID.begin();
    DWORD dwCount = (DWORD)m_mapPCByJID.size();
    for (DWORD i = 0; i < dwCount; ++i)
    {
        CGObjPC* pPC = it->second;
        GObjPC_BackupData(pPC, -1, 0);
        if (GObjPC_GetAgentServerID(pPC) == wAgentServerID)
            lstPC.push_back(pPC);
        ++it;
    }
    SiegeFortressMgr_OnServerClosed(GetSingleton_CSiegeFortressMgr());
    LogPrintf(0x1000000, "Disconnected to AgentServer, all user connections are closed!!");
    for (std::list<CGObjPC*>::iterator itPC = lstPC.begin(); itPC != lstPC.end(); ++itPC)
        GObjPC_Disconnect(*itPC, 4);
    lstPC.clear();
    GetSingleton_CLobby()->OnAgentServerClosed(wAgentServerID);
}

// sub_418060 (game in esi)
void CGame::OnGameServerUp(WORD wBodyID)
{
    if (IsGameServerOnline(wBodyID) == 1)
    {
        BSAssertFail();
        return;
    }
    m_vecGameServer.push_back(wBodyID);
}

// sub_418090 (game in eax, ID in ebx): the first entry of the ID is removed.
void CGame::OnGameServerDown(WORD wBodyID)
{
    std::vector<DWORD>::iterator it = std::find(m_vecGameServer.begin(), m_vecGameServer.end(),
                                                (DWORD)wBodyID);
    if (it != m_vecGameServer.end())
        m_vecGameServer.erase(it);
}

// ---------------------------------------------------------------------------------------------
// CScheduledCallbacker<CGame>

// sub_41BE90
CScheduledCallbacker::CScheduledCallbacker()
{
}

// CScheduledCallbacker_CGame_K::dtor (0x41bee0)
CScheduledCallbacker::~CScheduledCallbacker()
{
}

// sub_41BF50 (interval in esi): asserts on a zero interval and adds the job anyway. The DWORD
// +0C of the job is left as it is on the stack.
void CScheduledCallbacker::Register(DWORD dwInterval, CGame* pObject, GAME_TIMER_FN pfn)
{
    if (!dwInterval)
        BSAssertFail();
    GAME_TIMER_JOB job;
    job.dwElapsed = 0;
    job.dwInterval = dwInterval;
    job.pObject = pObject;
    job.dw0C = 0;
    job.pfn = pfn;
    AddJob(job);
}

// sub_41E690: push_back of the vector.
void CScheduledCallbacker::AddJob(const GAME_TIMER_JOB& job)
{
    m_vecJob.push_back(job);
}
