#pragma once

#include <winsock2.h>
#include <windows.h>

#include <map>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "BSNet/Msg.h"

// Vote.h: the game server's guild master vote (CVoteManager 0xD6A9A0, GetSingleton_CVoteManager). The game server's classes differ from
// SR_ShardManager's (SR_ShardManager\Vote.h): its CVote keeps the tally (BYTE per choice) at +0x24
// and the candidate CharIDs at +0x34.

class CGObjPC;
class CVote;

// One ballot (0x14 bytes, RTTI CVoteResult, vftable 0xAFF428).
class CVoteResult
{
public:
    // sub_5E74B0 (sub_5E9F60)
    CVoteResult()
    {
        m_dwVoteID = 0;
        m_dwCharID = 0;
        m_byChoice = 0xFF;
    }

    // CVoteResult::vf00 (0x5E76A0) Provided by chunk 46
    virtual void Release();                                                 // 0
    // vector deleting dtor 0x5EA2E0
    virtual ~CVoteResult() {}                                               // 1

public:
    BYTE    m_bInUse;       // +04
    DWORD   m_dwVoteID;     // +08
    DWORD   m_dwCharID;     // +0C
    BYTE    m_byChoice;     // +10 0xFF: none

    // Provided by chunk 25 (sub_5E8DB0; the name "CVoteResult" is set by the inlined
    // CChunkAllocatorST::SetName 0x5E9610).
    static CChunkAllocatorST<CVoteResult> s_Pool;
};

C_ASSERT(sizeof(CVoteResult) == 0x14);

// ---------------------------------------------------------------------------------------------
// CVote (vftable 0xAFF410, 5 slots, 0x44 bytes, pooled; RTTI CVote): one master vote of a guild.
// The reset (sub_5E74E0) and the slots come with chunk 86.

typedef std::map<DWORD, CVoteResult*> VoteResultMap;    // CharID -> ballot

class CVote
{
public:
    // CVote::vf00 (0x5E7620, chunk 86): back to the pool after the reset ("why do you about to
    // delete already deleted !!! [CVote]" when it is not taken).
    virtual void Release();                                                 // 0
    // vector deleting dtor 0x5EA280
    virtual ~CVote() {}                                                     // 1
    // CVote::vf02 (0x5E7850, chunk 86): ID, kind, +0x10, +0x14; eax: the third argument.
    virtual DWORD Init(DWORD dwID, BYTE byKind, DWORD dw10, DWORD dw14);    // 2
    virtual void Slot03() {}                                                // 3 (nullsub_1)
    // CVote::vf04 (0x5E7870, chunk 86)
    virtual void* Slot04();                                                 // 4

    // sub_5E7580 (vote in eax, CharID pushed; sub_5E7A70): the ballot of the CharID, NULL
    // without one.
    CVoteResult* FindResult(DWORD dwCharID);
    // sub_5E7920 (vote in esi, CharID pushed; sub_5E82C0): a candidate with a tally of 0. The
    // caller ignores eax.
    void AddCandidate(DWORD dwCharID);
    // sub_5E79C0 (vote in edi, packet pushed; sub_5E7F00): m_dw14, the candidate count (BYTE)
    // and per candidate its CharID and its tally. The caller ignores eax.
    void WriteCandidates(CMsg* pMsg) const;
    // sub_5E7C80 (vote in ecx, CharID in edi; sub_5D1120, sub_5E7EA0): the CharID is a candidate.
    BOOL IsCandidate(DWORD dwCharID) const;
    // sub_5E7FF0 (vote in edi; CharID, choice pushed; sub_5E7EA0): 0x7908 {2, the vote ID, the
    // kind, the CharID, the choice} to the shard manager. Returns 1 (the assert branch for
    // another first byte cannot be reached).
    int SendBallot(DWORD dwCharID, BYTE byChoice);

public:
    BYTE                m_bInUse;       // +04
    DWORD               m_dwID;         // +08
    BYTE                m_byKind;       // +0C 0: the master vote of the guild
    DWORD               m_dw10;         // +10
    DWORD               m_dw14;         // +14
    VoteResultMap       m_mapResult;    // +18
    std::vector<BYTE>   m_vecTally;     // +24
    std::vector<DWORD>  m_vecCandidate; // +34
};

C_ASSERT(FIELD_OFFSET(CVote, m_dwID) == 0x08);
C_ASSERT(FIELD_OFFSET(CVote, m_byKind) == 0x0C);
C_ASSERT(FIELD_OFFSET(CVote, m_mapResult) == 0x18);
C_ASSERT(FIELD_OFFSET(CVote, m_vecTally) == 0x24);
C_ASSERT(FIELD_OFFSET(CVote, m_vecCandidate) == 0x34);
C_ASSERT(sizeof(CVote) == 0x44);

// ---------------------------------------------------------------------------------------------
// CVoteManager (vftable 0xAFF434, 1 slot; the object 0xD6A9A0): the votes by ID. The
// constructor, the destructor (vf00 0x5E7D50) and the message handlers come with chunk 86.

typedef std::map<DWORD, CVote*> VoteMap;

class CVoteManager
{
public:
    virtual ~CVoteManager();                                                // 0

    // sub_5E7F90 (manager in eax, ID pushed; the folded copy of SR_ShardManager 0x6BEE00): the
    // vote of the ID, NULL without one.
    CVote* FindVote(DWORD dwVoteID)
    {
        VoteMap::iterator it = m_mapVote.find(dwVoteID);
        if (it == m_mapVote.end())
            return NULL;
        return it->second;
    }

    // sub_5E7F00 (vote ID in eax, player in ebx, manager pushed): 0xB106 {1, the vote ID, the
    // candidates} to the player; 0x5006 for an unknown vote, else 1 (ax).
    WORD SendCandidates(DWORD dwVoteID, CGObjPC* pPC);
    // sub_5E7EA0 (vote ID in eax, CharID in ecx; manager, choice pushed; the guild vote request):
    // 0x5006 for an unknown vote, 0x5008 when the CharID is no candidate, else the ballot goes to
    // the shard manager and 1 (ax).
    WORD Vote(DWORD dwVoteID, DWORD dwCharID, BYTE byChoice);

public:
    VoteMap     m_mapVote;      // +04
};

C_ASSERT(FIELD_OFFSET(CVoteManager, m_mapVote) == 0x04);
