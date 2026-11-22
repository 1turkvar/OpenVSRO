#pragma once
#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>
#include <vector>
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "SR_GameServer/TrainingCamp.h"

// Messenger.h: the game server's messenger data (the friends and memos of a character; manager
// 0xD6A998, GetSingleton_CMessengerMgr). The classes mirror SR_ShardManager's (SR_ShardManager\
// Messenger.h) with the player instead of the user; the memo carries one more DWORD. The pools
// (s_Pool, their dynamic initializers) come with chunk 25, the block allocations with chunk 86,
// the Release slots with chunk 46.

class CGObjPC;

// ---------------------------------------------------------------------------------------------
// CMessenger (vftable 0xAFED64, 2 slots, 0x28 bytes, pooled): the friends and memos of a player.
// The constructor / destructor (0x5D6230 / 0x5D6300) are SR_ShardManager's code; the slots and
// the requests come with chunks 75 / 86 / 107.

typedef std::map<DWORD, Friend*> FriendMap;       // FriendCharID -> friend

class CMessenger : public CMessengerCommon
{
public:
    CMessenger();                                                   // 0x5D6230
    virtual ~CMessenger();                                          // 0 (0x5D6300)
    // CMessenger::vf01 (0x5D6200, chunk 107)
    virtual void Release();                                         // 1

    // sub_5D61E0 (pointer in esi, ecx passed to the pool; sub_5D7410, sub_5D7580): a taken
    // messenger goes back to the pool (no reset), the pointer is cleared. The callers ignore
    // eax.
    static void FreePtr(CMessenger*& pMessenger);

    // sub_5D6380 (player in eax, messenger in ecx; sub_5D7410): binds the player and posts an
    // AQ_CharDataLoader (target 3) for it on the first overlap task; 1, or 0 (asserted, the job
    // goes back to its pool) when it cannot be posted (al).
    BYTE Load(CGObjPC* pPC);
    // sub_5D6400 (__stdcall; sub_5D7410, sub_5D7580): every friend and memo releases its record
    // and goes back to its pool, the containers are emptied, the player is cleared. The callers
    // ignore eax (the messenger).
    void Clear();
    // sub_5D6550 (packet in eax, messenger pushed; sub_5D7D20): the friend count (at most 20) and
    // per friend a new record of the friend table read from the packet (state from the packet),
    // inserted by FriendCharID; then SendFriendList.
    void ReadFriendList(CMsg* pMsg);
    // sub_5D6650 (messenger in ebx; CharID, name, RefObjID pushed; sub_5D7D20): a new friend
    // record (the player's CharID, the friend's CharID, name and RefObjID), AddFriendEntry and
    // 0x3B07 {2, CharID, name, RefObjID} to the player; 1, or 2 (asserted) without the friend
    // table (al).
    BYTE AddFriend(DWORD dwFriendCharID, const std::string& strName, int nRefObjID);
    // sub_5D6830 (messenger in eax, CharID pushed; sub_5D69B0, sub_5D77D0): NULL when unknown.
    Friend* FindFriend(DWORD dwFriendCharID);
    // sub_5D6890 (__fastcall, ecx unused, messenger in edx, name pushed; sub_5D7620): the friend
    // whose record name equals the name (case sensitive), NULL when there is none.
    Friend* FindFriendByName(const char* pszName);
    // sub_5D6970 (record in esi, messenger pushed; sub_5D6650): an online friend (state 0, no
    // player) for the record, inserted by FriendCharID (nothing when the CharID is known: the
    // friend stays taken). Returns 1 (al).
    BYTE AddFriendEntry(CInstanceFriend* pRecord);
    // sub_5D69B0 (messenger in edi; CharID, state pushed; sub_5D7D20): the friend's state and
    // 0x3B07 {4, CharID, state} to the player; nothing for an unknown friend. The caller ignores
    // eax.
    void SetFriendState(DWORD dwFriendCharID, BYTE byState);
    // sub_5D6B10 (messenger in ebx; sub_5D6550): with a player and at most 20 friends, 0x3305
    // {count, the friends} to the player.
    void SendFriendList();

public:
    BYTE                m_bInUse;       // +0x04
    CGObjPC*            m_pPC;          // +0x08
    FriendMap           m_mapFriend;    // +0x0C
    std::vector<Memo*>  m_vecMemo;      // +0x18

    static CChunkAllocatorST<CMessenger> s_Pool;    // 0x5D9310: Free

public:
    // Former free functions (R4b, CMessenger placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own. The static ones
    // take no CMessenger.
    // sub_5D75C0 (player in edi; sub_5D7D20): 0x7B06 {6, the player's JID} to the shard manager.
    // The caller ignores al (the send result).
    static void SendShardRequest6(CGObjPC* pPC);            // 0x5D75C0
    // sub_5D7620 (player in ecx, name in ebx; the friend request 0x7302 of CGObjPC::OnMessengerReqB302,
    // which asserts the messenger manager 0xD6A998 without passing it): 2 without a player or for a
    // name of 0 or more than 32 characters, 0x6407 without a messenger, 3 for the player's own name
    // or a name CheckSqlInjection refuses, 0x6409 for a friend's name, 0x6408 with 20 friends,
    // 0x640E when the request fails, else 1 after CMessenger::SendFriendRequest. The binary returns
    // ax (the upper half of eax is left over).
    static WORD RequestAddFriend(CGObjPC* pPC, const std::string& strName); // 0x5D7620
    // sub_5D7CC0 (player in eax, name pushed; sub_5D7620): asserts the overlapped job manager, then
    // 0x7C00 (the player's JID, 0x7302) {the name, the player's name} to the shard manager.
    // Returns 1 (al).
    static BYTE SendFriendRequest(CGObjPC* pPC, const char* pszName); // 0x5D7CC0
};

C_ASSERT(FIELD_OFFSET(CMessenger, m_pPC) == 0x08);

C_ASSERT(FIELD_OFFSET(CMessenger, m_mapFriend) == 0x0C);

C_ASSERT(FIELD_OFFSET(CMessenger, m_vecMemo) == 0x18);

C_ASSERT(sizeof(CMessenger) == 0x28);
