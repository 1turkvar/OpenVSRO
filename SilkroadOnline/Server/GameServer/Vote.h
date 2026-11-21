#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/ChunkAllocator.h"
#include "BSNet/Msg.h"

// Vote.h: the game server's guild master vote (CVoteManager 0xD6A9A0, GetSingleton_CVoteManager;
// CVote and the manager come with later chunks). The game server's classes differ from
// SR_ShardManager's (ShardManager\Vote.h): its CVote keeps the tally (BYTE per choice) at +0x24
// and the candidate CharIDs at +0x34.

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

// sub_5E79C0 (vote in edi, packet pushed; sub_5E7F00): the DWORD +0x14, the candidate count
// (BYTE) and per candidate its CharID and its tally. The caller ignores eax.
void Vote_WriteCandidates(const CVote* pVote, CMsg* pMsg);
// sub_5E7C80 (vote in ecx, CharID in edi; sub_5D1120, sub_5E7EA0): the CharID is a candidate.
BOOL Vote_IsCandidate(const CVote* pVote, DWORD dwCharID);
