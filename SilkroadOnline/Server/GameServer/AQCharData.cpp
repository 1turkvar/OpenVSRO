#include "GameServer/AQCharData.h"

#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "ServerCommon/TableKeeper.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/Lobby.h"
#include "GameServer/WhisperManager.h"

AQ_JOB_POOL(AQ_CharDataLoader);
AQ_JOB_POOL(AQ_CharDataSaver);

// The whisper manager of a player (CGObjPC + 0x1FC0).
static inline WMGR::CWhisperManager* GObjPC_GetWhisperManager(CGObjPC* pPC)
{
    return (WMGR::CWhisperManager*)((BYTE*)pPC + 0x1FC0);
}

// ---------------------------------------------------------------------------------------------
// AQ_CharDataLoader

AQ_CharDataLoader::AQ_CharDataLoader()
{
    m_dwJID = 0;
    m_dwCharID = 0;
    m_dw34 = 0;
    m_nType = AQ_TYPE_CHAR_DATA_LOADER;
}

AQ_CharDataLoader::~AQ_CharDataLoader()
{
    AQ_CharDataLoader::ReleaseId();
}

void AQ_CharDataLoader::ReleaseId()
{
    COverlapJob::ReleaseId();
    m_dwJID = 0;
    m_dwCharID = 0;
    m_dw34 = 0;
    m_dwShardID = 0;
    m_nTarget = CHAR_DATA_LOAD_NONE;
    m_Data.Release();
    MemoList_Release(&m_listMemo);
    BlockedWhispererList_Release(&m_listBlocked);
}

void AQ_CharDataLoader::Init(DWORD dwJID, DWORD dwCharID, int nTarget, DWORD dw34)
{
    if (!dwJID || !dwCharID)
        BSAssertFail();
    if (!m_Data.IsEmpty())
    {
        BSAssertFail();
        m_Data.Release();
    }
    InitOwner();
    m_dwJID = dwJID;
    m_dwCharID = dwCharID;
    m_nTarget = nTarget;
    m_dw34 = dw34;
    m_dwShardID = 0;
    MemoList_Release(&m_listMemo);
    BlockedWhispererList_Release(&m_listBlocked);
}

bool AQ_CharDataLoader::OnComplete()
{
    if (m_nTarget == CHAR_DATA_LOAD_CHAR)
    {
        if (!g_pLobby)
            BSAssertFail();
        g_pLobby->OnCharDataLoadingCompleted(this, TRUE);
        if (!m_listBlocked.size())
            return true;
        if (!g_pLobby)
            BSAssertFail();
        LobbyEntry* pEntry = g_pLobby->Find(m_dwJID);
        const char* pszError;
        int nLine;
        if (!pEntry)
        {
            pszError = "Blocked Whisperer Commit Failed! LobbyEntry is not exists!! (%d)";
            nLine = 1372;
        }
        else if (!pEntry->m_pPC)
        {
            pszError = "Blocked Whisperer Commit Failed! PC is not exists!! (%d)";
            nLine = 1380;
        }
        else
        {
            // Never NULL: the manager is a member of the player.
            WMGR::CWhisperManager* pMgr = GObjPC_GetWhisperManager(pEntry->m_pPC);
            if (pMgr)
            {
                for (CDBRecordList::iterator it = m_listBlocked.begin();
                     it != m_listBlocked.end(); ++it)
                {
                    CInstanceBlockedWhispererEntity* pRecord =
                        (CInstanceBlockedWhispererEntity*)*it;
                    if (pRecord)
                        pMgr->AddLoadedName(pRecord->TargetName);
                    else
                        BSAssertFail();
                }
                return true;
            }
            pszError = "Blocked Whisperer Commit Failed! Whipser manager not found!! (%d)";
            nLine = 1388;
        }
        LogPrintf(0x2000000, pszError, nLine);
        BSAssertFail();
        return true;
    }

    if (m_nTarget == CHAR_DATA_LOAD_MEMO)
    {
        if (!m_listMemo.size())
            return true;
        CMessenger_GS* pMessenger =
            Manager_D6A998_FindMessenger(GetSingleton_D6A998(), m_dwJID, 0);
        if (pMessenger && Messenger_TakeMemos(&m_listMemo, pMessenger))
        {
            Messenger_OnMemosLoaded(pMessenger);
            return true;
        }
        if (!g_pShardDB)
            BSAssertFail();
        CDBTable* pTable = g_pShardDB->GetTable(0x15);
        if (pTable)
            CDBObjectList_DetachAndClear(&m_listMemo, pTable);
        return true;
    }

    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjPC_OnCharDataLoaded(pPC, this, TRUE);
    return true;
}

bool AQ_CharDataLoader::OnFail()
{
    switch (m_nTarget)
    {
    case CHAR_DATA_LOAD_CHAR:
        LogPrintf(0x1000000, "Character Data Loading Failed[JID: %d, CharID: %d]", m_dwJID,
                  m_dwCharID);
        break;
    case CHAR_DATA_LOAD_CHEST:
        LogPrintf(0x1000000, "Chest Data Loading Failed[JID: %d, CharID: %d]", m_dwJID,
                  m_dwCharID);
        break;
    case CHAR_DATA_LOAD_COS:
        LogPrintf(0x1000000, "COS Data Loading Failed[JID: %d, CharID: %d]", m_dwJID,
                  m_dwCharID);
        break;
    case CHAR_DATA_LOAD_MEMO:
        LogPrintf(0x1000000, "Load Messenger Memo Loading Failed!! JID[%d] CHARID[%d]", m_dwJID,
                  m_dwCharID);
        break;
    case CHAR_DATA_LOAD_GUILD_CHEST:
        LogPrintf(0x1000000, "Guild Chest Data Loading Failed[JID: %d, CharID: %d, ShardID: %d]",
                  m_dwJID, m_dwCharID, m_dwShardID);
        break;
    default:
        BSAssertFail();
        break;
    }

    if (m_nTarget == CHAR_DATA_LOAD_CHAR)
    {
        if (!g_pLobby)
            BSAssertFail();
        g_pLobby->OnCharDataLoadingCompleted(this, FALSE);
    }
    else if (m_nTarget != CHAR_DATA_LOAD_MEMO)
    {
        CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
        if (pPC)
            GObjPC_OnCharDataLoaded(pPC, this, FALSE);
    }
    return true;
}

void AQ_CharDataLoader::OnPost()
{
    if (m_nTarget != CHAR_DATA_LOAD_CHEST)
        return;
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (pPC)
        GObjChar_Slot342((CGObjChar*)pPC, 1);
    else
        BSAssertFail();
}

void AQ_CharDataLoader::OnUnpost()
{
    if (m_nTarget != CHAR_DATA_LOAD_CHEST)
        return;
    if (!m_dwJID)
        BSAssertFail();
    CGObjPC* pPC = Game_FindPCByJID(m_dwJID);
    if (!pPC)
    {
        BSAssertFail();
        return;
    }
    if (GObjChar_IsPC((CGObjChar*)pPC) != 1 || GObjPC_GetJID(pPC) == m_dwJID)
        GObjChar_Slot342((CGObjChar*)pPC, 0);
}

// ---------------------------------------------------------------------------------------------
// AQ_CharDataSaver

AQ_CharDataSaver::AQ_CharDataSaver()
{
    m_nType = AQ_TYPE_CHAR_DATA_SAVER;
}

AQ_CharDataSaver::~AQ_CharDataSaver()
{
    AQ_CharDataSaver::ReleaseId();
}
