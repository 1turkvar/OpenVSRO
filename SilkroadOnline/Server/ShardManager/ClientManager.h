#pragma once

#include <winsock2.h>
#include <windows.h>
#include <hash_map>
#include <set>
#include <string>

#include "BSLib/ChunkAllocator.h"
#include "ShardManager/User.h"

class CMsg;
namespace ServerFramework { class CMassiveMsg; }
struct SERVER_CORD;
struct SERVER_BODY;

// Result codes of the login and character lobby requests (0x6204, 0x7001, 0x7007).
enum
{
    SHARD_RESULT_OK                     = 0x401,
    SHARD_ERR_INVALID_NAME              = 0x402,
    SHARD_ERR_INVALID_CREATE_DATA       = 0x403,
    SHARD_ERR_NO_CREATE_DATA            = 0x404,
    SHARD_ERR_TOO_MANY_CHARS            = 0x405,
    SHARD_ERR_CREATE_FAILED             = 0x406,
    SHARD_ERR_NO_USER                   = 0x407,
    SHARD_ERR_NO_CHARACTER              = 0x40B,
    SHARD_ERR_BUSY                      = 0x40E,
    SHARD_ERR_PREPARE_BODY              = 0x40F,
    SHARD_ERR_PREPARE_DUPLICATED        = 0x411,
    SHARD_ERR_PREPARE_CREATE            = 0x412,
    SHARD_ERR_PREPARE_MAX_USER          = 0x414,
};

// The users of the shard (CMainProcess + 0x421B8, 0x140 bytes; g_pClientManager 0x85884C).
// The constructor is ported here (it registers the singleton); the lookups and the user life
// cycle belong to the CUser / CClientManager owner (declared below, defined there).
class CClientManager
{
public:
    // CClientManager::ctor (0x40bbd0): asserts that there is no other instance and becomes
    // g_pClientManager.
    CClientManager();
    // CClientManager::dtor (vf00 0x40bd60 is the deleting destructor)
    virtual ~CClientManager();

    // Provided by the owner (0x404380, 0x4043f0, ...).
    CUser* FindUserByJID(DWORD dwJID);
    CUser* FindUserByCharName(const std::string& strName);
    // CClientManager::OnPrepareUser (0x404450): the 0x6204 request; returns a result code and
    // the JID.
    WORD OnPrepareUser(CMsg* pMsg, DWORD* pdwJID);
    // CClientManager::RegisterCharacter: selects the character for the 0x7802 enter.
    BOOL RegisterCharacter(CUser* pUser, const char* pszCharName, BYTE byMode, CMsg* pExtra,
                           WORD* pwResult);
    void TickUserTimeouts();
    // ForEachUser_42AC20: play time of every user advanced by dwSeconds.
    void AddPlayTime(DWORD dwSeconds);
    // ForEachUser_Set231F
    void SetPlayTimeFlag(WORD wFlag);
    void OnServerDisconnected(SERVER_CORD* pCord, SERVER_BODY* pPeer);
    // GetUserField244ByJID: the character count, -1 without user.
    int GetCharCountByJID(DWORD dwJID);
    // UserCall_42A6A0 (CUser::DeleteCharTemporal of the user).
    BOOL DeleteCharTemporal(DWORD dwJID, const char* pszCharName);
    // CClientManager::SerializeUserList: the users for the GlobalManager's 0x620C; FALSE when
    // there is nothing to send.
    BOOL SerializeUserList(ServerFramework::CMassiveMsg* pMsg);

public:
    CChunkAllocatorST<CCharacter>               m_CharPool;         // +004
    CChunkAllocatorST<CUser>                    m_UserPool;         // +060
    stdext::hash_map<DWORD, CUser*>             m_hmapUserByJID;    // +0BC
    stdext::hash_map<std::string, CUser*>       m_hmapUserByName;   // +0E4
    stdext::hash_map<DWORD, CUser*>             m_hmapUserByCharID; // +10C
    std::set<CUser*>                            m_setUser;          // +134 every user
};

// 0x85884C
extern CClientManager* g_pClientManager;

// GetSingleton_CClientManager (0x417c00): g_pClientManager, asserted.
inline CClientManager* GetSingleton_CClientManager()
{
    if (!g_pClientManager)
        BSAssertFail();
    return g_pClientManager;
}
