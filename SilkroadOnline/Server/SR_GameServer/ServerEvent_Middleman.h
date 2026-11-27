#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <set>

#include "BSLib/ChunkAllocator.h"

// ServerEvent.h: the game server's server events (CServerEvent_Middleman: static object
// 0xD161CC built by sub_66F010, g_pServerEventMiddleman 0xD6AA00, vftable 0xB06C0C) and their
// pooled state objects (ServerEventData, RemainServerEventRewardTime). The shard manager runs
// the events; it tells the game servers the state (0x34F2, CServerEvent_Middleman::OnMsg34F2)
// and the rewards to apply (the exp / SP bonus, buffs, spawned monsters). ServerEvent.cpp holds
// the members ported so far; the others come with their chunks.

class CMsg;
class CGObjPC;
class CInstanceServerEventReward;
class RefServerEventReward;
class RefServerEventReward_ExpUPForPlayers;
class RefServerEventReward_SpawnMonster;

// ---------------------------------------------------------------------------------------------
// The state of one server event (vftable 0xB06BFC, 0x14 bytes; pool CQue_ServerEventData).

class ServerEventData
{
public:
    // ServerEventData::vf00 (0x66EF80): the pool release ("ServerEventData"; the values -1).
    virtual void Release();

    BYTE        m_bInUse;           // +04
    DWORD       m_dwServerEventID;  // +08
    DWORD       m_dwValue0C;        // +0C
    DWORD       m_dwValue10;        // +10

    // sub_66EF70: the allocation (PoolObject_Alloc); the pool is defined with its chunk.
    static CChunkAllocatorST<ServerEventData> s_Pool;
};

C_ASSERT(sizeof(ServerEventData) == 0x14);

// ---------------------------------------------------------------------------------------------
// The remaining time of a reward of a server event (vftable 0xB06C04, 0x14 bytes; pool
// CQue_RemainServerEventRewardTime).

class RemainServerEventRewardTime
{
public:
    // RemainServerEventRewardTime::vf00 (0x66EFD0): the pool release.
    virtual void Release();

    BYTE        m_bInUse;           // +04
    DWORD       m_dwServerEventID;  // +08
    DWORD       m_dwRewardID;       // +0C the key of the map
    DWORD       m_dwRemainTime;     // +10

    // sub_66EFC0: the allocation (PoolObject_Alloc); the pool is defined with its chunk.
    static CChunkAllocatorST<RemainServerEventRewardTime> s_Pool;
};

C_ASSERT(sizeof(RemainServerEventRewardTime) == 0x14);

// ---------------------------------------------------------------------------------------------
// CServerEvent_Middleman (0x28 bytes)

class CServerEvent_Middleman
{
public:
    typedef std::map<DWORD, ServerEventData*>               EventDataMap;
    typedef std::map<DWORD, RemainServerEventRewardTime*>   RemainRewardTimeMap;

    // sub_66F170 (the destructor; scalar deleting CServerEvent_Middleman::vf00 0x66F0B0):
    // Clear, the members, then g_pServerEventMiddleman NULL.
    virtual ~CServerEvent_Middleman();
    // sub_66F220 (__stdcall middleman; the destructor): every event state and remaining reward
    // time goes back to its pool (slot 0; a NULL entry asserts), then both maps and the set of
    // the finished targets are emptied. eax: a leftover (void here).
    void Clear();                                                           // 0x66F220

    // sub_66F200 (middleman in esi): FALSE on failure.
    BOOL Initialize();
    // sub_66F3D0 (packet in eax, middleman in ecx; the shard manager's 0x34F2).
    int OnMsg34F2(CMsg* pMsg);
    // SendServerEventDataForEnterGame (0x66F4B0) / SendServerEventRemainRewardTimeForEnterGame
    // (0x66F640): the state to an entering player (chunk 52).
    void SendServerEventDataForEnterGame(CGObjPC* pPC);
    void SendServerEventRemainRewardTimeForEnterGame(CGObjPC* pPC);

    // sub_66EF20 (middleman in eax, target pushed; the shard manager's detecting answer): 0 when
    // the target is already finished, else it joins m_setFinished: 1.
    int SetTargetFinished(DWORD dwTarget);                                  // 0x66EF20
    // sub_66F880 (middleman in eax, target pushed): the target is in m_setFinished (finished; the
    // shard manager's CServerEventMgr::OnDetectingNotify skips those).
    BOOL IsTargetFinished(DWORD dwTarget);                                  // 0x66F880
    // sub_66F8C0 / sub_66F940 (__stdcall middleman, target, value(s); the quest scripts): unless
    // the target is finished, 0x3CF1 {DWORD target, BYTE type 1, DWORD value} / {target, BYTE
    // type 2, DWORD value, DWORD count} to the shard manager (a failed allocation asserted). The
    // binary returns al leftovers (the callers ignore them).
    void NotifyDetecting(DWORD dwTarget, DWORD dwValue);                    // 0x66F8C0
    void NotifyDetectingCount(DWORD dwTarget, DWORD dwValue, DWORD dwCount); // 0x66F940

    // sub_671500 (middleman in eax, ID pushed): the state of the event, NULL without one.
    ServerEventData* FindEventData(DWORD dwServerEventID);
    // sub_671400 (ID in eax, middleman in edi; two values pushed): the state of the event (a new
    // one from the pool joins the map); a value of -1 is not set. 1, 0 when the pool fails
    // (asserted).
    int SetEventData(DWORD dwServerEventID, DWORD dwValue0C, DWORD dwValue10);
    // sub_671480 (middleman in eax, ID pushed): the state of the event is released and erased;
    // 0 when the map holds a NULL state, else 1.
    int RemoveEventData(DWORD dwServerEventID);
    // sub_671620 (the shared std::map find of the value; middleman in eax, ID in edi): the
    // remaining time of the reward, NULL without one.
    RemainServerEventRewardTime* FindRemainRewardTime(DWORD dwRewardID);
    // sub_671560 (middleman in eax, reward ID in edi; event ID, time pushed): the remaining time
    // of the reward (a new entry from the pool joins the map with the event ID and the reward
    // ID). 1, 0 when the pool fails (asserted).
    int SetRemainRewardTime(DWORD dwRewardID, DWORD dwServerEventID, DWORD dwRemainTime);
    // sub_6715D0 (record in eax, middleman pushed; sub_66FCE0): the same from a
    // _ServerEventReward record.
    int SetRemainRewardTime(const CInstanceServerEventReward* pRecord);
    // sub_6715F0 (middleman in esi, ID pushed; ProcessingNotifyMsg_RollbackReward): the entry
    // is released and erased; 1, 0 without one.
    int RemoveRemainRewardTime(DWORD dwRewardID);
    // ProcessingNotifyMsg_UpdateRemainRewardTime (0x671230; packet in esi, middleman pushed;
    // 0x34F2 type 9): {DWORD count, count x {event ID, reward ID, time}}; a failure is logged
    // and asserted. Returns 1.
    int OnUpdateRemainRewardTime(CMsg* pMsg);
    // ProcessingNotifyMsg_RegisterRemainRewardTime (0x6710B0; middleman in eax; 0x34F2 type 7):
    // the exp / SP bonus of every reward with a remaining time (only the reward class 1,
    // ExpUPForPlayers). 1, 0 at a NULL entry or a missing event / reward (logged, asserted).
    int RegisterRemainRewardTime();

    // sub_671680 (target in al, reward in ecx, event ID pushed): the reward's rates are added to
    // g_fServerEventExpBonus / g_fServerEventSPBonus (each clamped to [0, 1]); only the target
    // 1 (the players), else logged, asserted, 0.
    static int ExpUpForPlayers(BYTE byTarget, const RefServerEventReward_ExpUPForPlayers* pReward,
                               DWORD dwServerEventID);
    // sub_671B50 (reward in eax; the completion / rollback): the rates are taken off again
    // (clamped to [0, 1]).
    static void RollbackExpUpForPlayers(const RefServerEventReward_ExpUPForPlayers* pReward);
    // sub_671740 (target in al; event ID, JID, reward pushed): target 2 (one player): the buff
    // skill of the reward (+0x10) on the player of the JID (a buff of it that is on counts as
    // done); 1 also when the player is offline. Other targets, a JID of 0, an unknown skill or a
    // failed cast are logged and asserted: 0.
    static int EngageBuffForPlayer(BYTE byTarget, DWORD dwServerEventID, DWORD dwJID,
                                   const RefServerEventReward* pReward);
    // sub_671900 (__stdcall event ID, reward): the reward's count of its monster at its place
    // in the world "INS_DEFAULT" (layer 1); 1 when done or the region is not on this server,
    // 0 on a failure (logged, asserted).
    static int SpawnMonsters(DWORD dwServerEventID, const RefServerEventReward_SpawnMonster* pReward);

public:
    // +0x00 vftable 0xB06C0C
    EventDataMap            m_mapEventData;         // +04 by server event ID
    std::set<DWORD>         m_setFinished;          // +10 the finished targets (insert sub_48F310)
    RemainRewardTimeMap     m_mapRemainRewardTime;  // +1C by reward ID
};

C_ASSERT(sizeof(CServerEvent_Middleman) == 0x28);
