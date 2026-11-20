#include "GameServer/Lobby.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "ServerFramework/OverlapJob.h"
#include "ServerFramework/ServerDataExtern.h"
#include "GameServer/CharData.h"
#include "GameServer/GObjExtern.h"
#include "GameServer/Game.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/MainProcess.h"

CLobby* g_pLobby = NULL;

// Provided by the server framework part: CMainProcess_GetServerBodyField13 (agent server ID in
// esi), the code of SR_ShardManager's 0x40ded0 (MainProcess_GetBodySession there): the session
// of the cord to the running body, 0 without one.
DWORD MainProcess_GetBodySession(WORD wBodyID);

// sub_436F20
LobbyEntry::LobbyEntry()
{
    m_Info.Clear();
    m_fElapsed = 0.0f;
    m_dwRelayID = 0;
    m_pPC = NULL;
    m_pMsg = NULL;
    m_byMode = 0;
    m_nState = -1;
    m_dwPrepareTick = 0;
    m_dwLastTick = 0;
    m_dwPartyID = 0;
    m_dw14C = 0;
}

// sub_436FB0
LobbyEntry::~LobbyEntry()
{
    if (m_pPC)
    {
        GetSingleton_CGame()->RemoveObject((CGObj*)m_pPC);
        m_pPC = NULL;
    }
    if (m_pMsg)
    {
        g_pBSNet->ReleaseMsg(m_pMsg);
        m_pMsg = NULL;
    }
    DWORD dwNow = GetTickCount();
    m_fElapsed = 0.0f;
    m_dwLastTick = dwNow;
    m_byMode = 0;
}

// sub_437030
BOOL LobbyEntry::Create(CMsg* pMsg, const GAME_USER_INFO* pInfo, BYTE byMode)
{
    memcpy(&m_Info, pInfo, sizeof(GAME_USER_INFO));
    m_fElapsed = 0.0f;
    m_pMsg = pMsg;
    m_byMode = byMode;
    m_nState = 0;
    InterlockedIncrement(&pMsg->m_lRefCount);
    if (m_pMsg->m_lRefCount != 2)
        BSAssertFail();
    m_dwPrepareTick = GetTickCount();
    return TRUE;
}

// sub_4370A0
BOOL LobbyEntry::CreateForPC(CGObjPC* pPC, BYTE byMode)
{
    m_Info.dwJID = GObjPC_GetJID(pPC);
    m_fElapsed = 0.0f;
    m_byMode = byMode;
    m_nState = 3;
    m_dwPrepareTick = GetTickCount();
    m_pPC = pPC;
    return TRUE;
}

// sub_4370E0
BOOL LobbyEntry::AddElapsed(float fElapsed)
{
    m_fElapsed = fElapsed + m_fElapsed;
    return m_fElapsed > 300.0f;
}

// sub_437110
BYTE LobbyEntry::GetEnterFlag()
{
    switch (m_byMode)
    {
    case 1:
        return 1;
    case 2:
        return (BYTE)((GObjChar_GetHP((CGObjChar*)m_pPC) != 0) + 2);
    case 3:
        return 4;
    case 4:
        BSAssertFail();
        return 0;
    default:
        return 0;
    }
}

// ---------------------------------------------------------------------------------------------

// sub_437250
CLobby::~CLobby()
{
    Clear();
}

// sub_4372C0
void CLobby::Clear()
{
    for (LobbyEntryMap::iterator it = m_mapEntry.begin(); it != m_mapEntry.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapEntry.clear();
}

// sub_437370
BOOL CLobby::Remove(DWORD dwJID)
{
    LobbyEntryMap::iterator it = m_mapEntry.find(dwJID);
    if (it == m_mapEntry.end())
        return FALSE;
    if (it->second)
    {
        delete it->second;
        it->second = NULL;
    }
    m_mapEntry.erase(it);
    return TRUE;
}

// sub_437410
WORD CLobby::CanEnter(DWORD dwJID)
{
    if (m_mapEntry.find(dwJID) != m_mapEntry.end())
    {
        LogPrintf(0x2000000, "Lobby Entry LOGIN Duplicated!!. [JID: %d]", dwJID);
        return 0x411;
    }
    if (GetSingleton_CCmdDispatcher()->Find(dwJID)
        || MapFindValue(GetSingleton_CGame()->m_mapPCByJID, dwJID))
    {
        LogPrintf(0x2000000, "On playing user is trying to enter lobby!!. [JID: %d]", dwJID);
        return 0x411;
    }
    return 0x401;
}

// sub_4374C0: on every error but the failed entry creation / insertion the JID's entry is
// removed (also the one already in the lobby when CanEnter refused the JID).
WORD CLobby::OnPrepareUser(CMsg* pMsg, BYTE byMode, DWORD dwRelayID, DWORD* pdwJID)
{
    GAME_USER_INFO info;
    info.Clear();
    GameUserInfo_Read(&info, pMsg);
    GetSingleton_CMainProcess();
    info.dwAgentSession = MainProcess_GetBodySession(info.w08);
    *pdwJID = info.dwJID;

    WORD wResult;
    if (!info.dwAgentSession)
    {
        LogPrintf(0x1000000,
                  "PrepareForUserLogin:: AgentServerSessionID doesn't exsist! [JID: %d]",
                  info.dwJID);
        wResult = 0x418;
    }
    else
    {
        wResult = CanEnter(info.dwJID);
        if (wResult != 0x401)
        {
            LogPrintf(0x1000000, "PrepareForUserLogin:: CanEnterLobby Failed!! [JID: %d]",
                      *pdwJID);
        }
        else
        {
            LobbyEntry* pEntry = new LobbyEntry;
            const char* pszError = NULL;
            if (!pEntry->Create(pMsg, &info, byMode))
                pszError = "PrepareForUserLogin:: LobbyEntry::Create Failed!! [JID: %d]";
            else if (!Enter(pEntry))
                pszError = "PrepareForUserLogin:: EnterLobby Failed! [JID: %d]";
            if (pszError)
            {
                LogPrintf(0x1000000, pszError, *pdwJID);
                wResult = 0x415;
                if (pEntry)
                {
                    delete pEntry;
                    return wResult;
                }
            }
            else
            {
                pEntry->m_dwRelayID = dwRelayID;
                if (LoadCharData(Find(*pdwJID)))
                    return 0x401;
                LogPrintf(0x1000000, "PrepareForUserLogin:: _LoadCharData Failed!!! [JID: %d]",
                          *pdwJID);
                wResult = 0x417;
            }
        }
    }
    Remove(info.dwJID);
    return wResult;
}

// sub_4376A0
BOOL CLobby::Enter(LobbyEntry* pEntry)
{
    DWORD dwJID = pEntry->m_Info.dwJID;
    if (m_mapEntry.find(dwJID) != m_mapEntry.end())
        return FALSE;
    m_mapEntry.insert(LobbyEntryMap::value_type(dwJID, pEntry));
    return TRUE;
}

// sub_437710
BOOL CLobby::LoadCharData(LobbyEntry* pEntry)
{
    if (!pEntry)
        return FALSE;
    ServerFramework::COverlapJob_Local* pJob = CharDataLoader_Alloc();
    CharDataLoader_Init(pEntry->m_Info.dwJID, pJob, pEntry->m_Info.dw04, 0, 0);
    CTask* pTask = GetSingleton_CMainProcess()->m_apOverlapTask[0];
    if (!pTask)
        BSAssertFail();
    // BUG(GS-141): the job is not released when the post fails.
    return GetSingleton_CMainProcess()->PostJobToTask(pJob, pTask) ? TRUE : FALSE;
}

// sub_437780
void CLobby::OnCharDataLoadingCompleted(AQ_CharDataLoader* pLoader, BOOL bSucceeded)
{
    if (!pLoader)
        return;
    LobbyEntry* pEntry = Find(CharDataLoader_GetJID(pLoader));
    if (!pEntry)
        return;

    DWORD dwJID = pEntry->m_Info.dwJID;
    DWORD dwRelayID = pEntry->m_dwRelayID;
    WORD wResult;
    if (pEntry->m_nState)
    {
        LogPrintf(0x1000000,
                  "CharDataLoadingCompleted:: It's not working by LOGIN sequence [JID: %d]",
                  dwJID);
        wResult = 0x40E;
    }
    else if (!bSucceeded)
    {
        LogPrintf(0x1000000,
                  "CharDataLoadingCompleted:: CharData loading failed![JID: %d, CharID: %d]",
                  dwJID, CharDataLoader_GetCharID(pLoader));
        wResult = 0x417;
    }
    else
    {
        PCData* pData = CharDataLoader_GetData(pLoader);
        wResult = 0x417;
        if (!pData->m_pRecord)
        {
            LogPrintf(0x1000000,
                      "CharDataLoadingCompleted:: Char Loading is succeeded but pointer is "
                      "NULL!! [JID: %d, CharID: %d]",
                      dwJID, CharDataLoader_GetCharID(pLoader));
        }
        else
        {
            CGObjPC* pPC = (CGObjPC*)GObjFactory_CreateNPC(0x00010001, pData->m_pRecord,
                                                           pEntry->m_pMsg, pData, 0);
            if (!pPC)
            {
                LogPrintf(0x1000000,
                          "CharDataLoadingCompleted:: Create Char Instance failed!![JID: %d, "
                          "CharID: %d]",
                          dwJID, CharDataLoader_GetCharID(pLoader));
            }
            else
            {
                if (pEntry->m_byMode == 2 || pEntry->m_byMode == 3)
                {
                    CMsg* pMsg = pEntry->m_pMsg;
                    pEntry->m_dwPartyID = pMsg->ReadForwardOnly<DWORD>();
                    pEntry->m_dw14C = pMsg->ReadForwardOnly<DWORD>();
                }
                pEntry->m_pPC = pPC;
                pData->Clear();
                CCmdSrcNet* pSource = new CCmdSrcNet;
                if (!pSource->Init((CGObjChar*)pPC, &pEntry->m_Info))
                {
                    LogPrintf(0x1000000,
                              "CharDataLoadingCompleted:: Create PC CommandSource failed!!"
                              "[JID: %d, CharID: %d]",
                              dwJID, CharDataLoader_GetCharID(pLoader));
                    delete pSource;
                }
                else if (!GObjPC_AttachCmdSource(pPC, pSource))
                {
                    LogPrintf(0x1000000,
                              "CharDataLoadingCompleted:: Char CommandSource Attach failed!"
                              "[JID: %d, CharID: %d]",
                              dwJID, CharDataLoader_GetCharID(pLoader));
                    delete pSource;
                }
                else
                {
                    pEntry->m_nState = 1;
                    pEntry->m_fElapsed = 0.0f;
                    wResult = 0x401;
                }
            }
        }
    }

    CMsg* pReply = g_pBSNet->AllocMsg(FALSE);
    pReply->SetOpcode(GS_MSG_PREPARE_USER_ACK);
    pReply->WriteBytes(&dwJID, 4);
    BYTE byResult;
    if (wResult == 0x401)
    {
        byResult = 1;
        pReply->WriteBytes(&byResult, 1);
    }
    else
    {
        byResult = 2;
        pReply->WriteBytes(&byResult, 1);
        pReply->WriteBytes(&wResult, 2);
    }
    GetSingleton_CMainProcess()->SendRelayReply(g_dwShardManagerSession, dwRelayID, pReply);
    if (wResult != 0x401)
        Remove(dwJID);
}

// CLobby::_RemoveStalePlayers_wrap (0x437A30, lobby in eax)
bool Lobby_RemoveStalePlayers(CLobby* pLobby, float fElapsed)
{
    return pLobby->RemoveStalePlayers(fElapsed);
}
