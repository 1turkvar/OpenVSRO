#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "BSNet/Msg.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/PoolObject.h"

// Messenger.h: the game server's messenger data (the friends and memos of a character; manager
// 0xD6A998, GetSingleton_CMessengerMgr). The classes mirror SR_ShardManager's (ShardManager\
// Messenger.h) with the player instead of the user; the memo carries one more DWORD. The pools
// (s_Pool, their dynamic initializers) come with chunk 25, the block allocations with chunk 86,
// the Release slots with chunk 46.

class CGObjPC;

// One friend (20 bytes, RTTI Friend, vftable 0xAFED90).
class Friend
{
public:
    // sub_5DB020 (sub_5DBBB0): the same code as Friend::ctor (0x44c8e0) of SR_ShardManager.
    Friend()
        : m_nState(-1)
    {
        m_pRecord = NULL;
        m_pPC = NULL;
        m_nState = 1;
    }

    // Friend::vf00 (0x5DB0E0) Provided by chunk 46
    virtual void Release();                                         // 0

public:
    int                 m_nState;       // +0x04  0 online, 1 offline
    BYTE                m_bInUse;       // +0x08
    CInstanceFriend*    m_pRecord;      // +0x0C
    CGObjPC*            m_pPC;          // +0x10

    static CChunkAllocatorST<Friend> s_Pool;        // Provided by chunk 25
};

C_ASSERT(FIELD_OFFSET(Friend, m_pRecord) == 0x0C);
C_ASSERT(sizeof(Friend) == 20);

// One memo (16 bytes, RTTI Memo, vftable 0xAFED98).
class Memo
{
public:
    // sub_5DB050 (sub_5DBED0)
    Memo()
    {
        m_dwNo = 0;
        m_pRecord = NULL;
    }

    // Memo::vf00 (0x5DB160) Provided by chunk 46
    virtual void Release();                                         // 0

    // sub_5DB120 (ecx passed through; sub_5D6ED0): a memo from the pool, marked as taken.
    static Memo* Alloc()
    {
        return PoolObject_Alloc<Memo>();
    }
    // sub_5DB2D0 (memo in eax, number pointer in edx, record in ecx; sub_5D6ED0): binds the
    // record and the number; returns the memo.
    Memo* Init(const DWORD* pdwNo, CInstanceMemo* pRecord)
    {
        m_pRecord = pRecord;
        m_dwNo = *pdwNo;
        return this;
    }
    // sub_5DB310 (packet in ecx, memo in ebx; sub_5D6BC0): sender name, RefObjID, the number,
    // status. The caller ignores eax (the result of the last CMsg::WriteBytes).
    void WriteToMsg(CMsg* pMsg) const;

public:
    BYTE            m_bInUse;       // +0x04
    CInstanceMemo*  m_pRecord;      // +0x08
    DWORD           m_dwNo;         // +0x0C

    static CChunkAllocatorST<Memo> s_Pool;          // Provided by chunk 25
};

C_ASSERT(FIELD_OFFSET(Memo, m_pRecord) == 0x08);
C_ASSERT(FIELD_OFFSET(Memo, m_dwNo) == 0x0C);
C_ASSERT(sizeof(Memo) == 16);

// CMessengerCommon (vftable 0xAFEDA0): only the virtual destructor (scalar deleting dtor
// 0x5DB380).
class CMessengerCommon
{
public:
    // sub_5DB370 (object in eax; CMessenger::ctor): sets the vftable, returns the object. The
    // same code as CMessengerCommon::ctor (0x44cb00) of SR_ShardManager.
    CMessengerCommon() {}
    virtual ~CMessengerCommon() {}
};
