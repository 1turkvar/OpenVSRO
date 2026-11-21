#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <vector>

#include "BSLib/ChunkAllocator.h"
#include "GameServer/AITactics.h"

class CGObj;
class CMsg;

// GameAI.h: the parts of the AI system (CGameAI 0xD6A96C, the squads of AI::CSquadManager) that
// SR_GameServer part 48 defines: the delete list of the tactics, the squad join, the direction
// index of a vector and the distance of two objects. The classes belong to GS50 / GS53, which
// supply the rest of their members.

namespace AI
{

class CSquadManager;

// ---------------------------------------------------------------------------------------------
// AI::CSquad (vftable 0xAF9B30): the monsters that attack one target, each on one of the 8
// places around it. Provided by GS53 but for AddTactics.

class CSquad
{
public:
    // AI::CSquad::vector_deleting_dtor (0x421BD0, identical code folded)
    virtual ~CSquad();                                                          // 0

    // sub_55DE20 (target ID in edi, squad in esi, manager pushed): FALSE when the target does
    // not exist; the squad is emptied.
    BYTE Init(DWORD dwTargetID, CSquadManager* pManager);
    // sub_55DF10 (squad in eax, tactics pushed): the place (0 .. 7) of the tactics around the
    // target (+A8 of the tactics), -1 when there is none.
    int TakePlace(CTactics* pTactics);
    // sub_55DE60 (squad in esi; the squad pointer of the caller, tactics pushed): the tactics
    // leaves the squad (an empty squad goes back to the manager and *ppSquad becomes NULL).
    BYTE Leave(CSquad** ppSquad, CTactics* pTactics);

    // sub_545660 (squad in eax, place in ecx, tactics pushed): the place is freed when the
    // tactics holds it; returns the squad.
    CSquad* ReleasePlace(DWORD dwPlace, CTactics* pTactics);
    // sub_545620 (squad in eax, tactics in edx): the tactics gives up its place (if it holds
    // it) and takes a new one; -1 without a place while the squad has 8 members, else 0.
    int ChangePlace(CTactics* pTactics);

    // sub_53D8A0 (tactics in edi; squad, bForce pushed): the tactics joins (not beyond the
    // owner's squad size unless bForced, not twice) when it gets a place; FALSE otherwise.
    BYTE AddTactics(CTactics* pTactics, BYTE bForce);

public:
    DWORD                           m_dw04;                 // +04
    DWORD                           m_dwTargetID;           // +08
    int                             m_nPlaceCount;          // +0C
    CSquadManager*                  m_pManager;             // +10
    std::map<DWORD, CTactics*>      m_mapMember;            // +14 by tactics ID
    CTactics*                       m_apPlace[8];           // +20
};

C_ASSERT(FIELD_OFFSET(CSquad, m_mapMember) == 0x14);
C_ASSERT(FIELD_OFFSET(CSquad, m_apPlace) == 0x20);

// ---------------------------------------------------------------------------------------------
// AI::CSquadManager (vftable 0xAF967C, 0xCC bytes; CGameAI +3C, made by GameAI_Initialize).
// Provided by GS50 but for JoinSquad.

class CSquadManager
{
public:
    // AI::CSquadManager::vf00 (0x54AAA0)
    virtual ~CSquadManager();                                                   // 0

    // sub_53D940 (manager in eax; target ID, tactics, bForce pushed): the tactics joins the
    // squad of the target, a new one when the target has none. The squad, NULL when it did not
    // join (asserts without a tactics, or without a target and a tactics).
    CSquad* JoinSquad(DWORD dwTargetID, CTactics* pTactics, BYTE bForce);

public:
    std::map<DWORD, CSquad*>        m_mapSquad;             // +04 by target ID
    CChunkAllocatorST<CSquad>       m_SquadAlloc;           // +10 (sub_542950 / sub_5429A0)
};

C_ASSERT(FIELD_OFFSET(CSquadManager, m_SquadAlloc) == 0x10);

} // namespace AI

// ---------------------------------------------------------------------------------------------
// CGameAI (vftable 0xAF968C; 0xD6A96C). Provided by GS50 but for ReserveDeleteTactics and
// GetDirectionIndex.

class CGameAI
{
public:
    // CGameAI::vf00 (0x54AD30)
    virtual ~CGameAI();                                                         // 0

    // sub_53DA50 (in eax): the tactics is deleted after the pass (its ID goes to the delete
    // list); FALSE (asserted and logged) when CGameAI has no tactics of the ID.
    BYTE ReserveDeleteTactics(DWORD dwTacticsID);
    // sub_53DAD0 (vector in eax; the callers take the singleton first): the angle between +X
    // and the reversed X / Z vector in steps of 10 degrees (0 .. 35; asserted outside 0 .. 35,
    // then clamped).
    int GetDirectionIndex(const float* pvDir);

public:
    BYTE                            m_ab04[0x3C - 0x04];    // +04
    AI::CSquadManager*              m_pSquadManager;        // +3C
    BYTE                            m_ab40[0x124 - 0x40];   // +40 +40 the command messages
    std::map<DWORD, AI::CTactics*>  m_mapTactics;           // +124 by tactics ID
    std::vector<DWORD>              m_vecDeleteTactics;     // +130
};

C_ASSERT(FIELD_OFFSET(CGameAI, m_pSquadManager) == 0x3C);
C_ASSERT(FIELD_OFFSET(CGameAI, m_mapTactics) == 0x124);
C_ASSERT(FIELD_OFFSET(CGameAI, m_vecDeleteTactics) == 0x130);

// Provided by GS50: the command message pool of CGameAI (+40).
// sub_54C640 (in eax): a message of the pool, reset.
CMsg* GameAI_AllocCmdMsg(CGameAI* pAI);
// sub_54C660 (message in edi, CGameAI in esi): the message back to the pool (asserts NULL);
// what the pool leaves in eax.
LONG GameAI_ReleaseCmdMsg(CGameAI* pAI, CMsg* pMsg);

// sub_545450 (pA in eax, pB in ecx): the angle (radians, acos of the normalised dot product
// clamped to -1 .. 1) between two vectors.
float Vec3_Angle(const float* pA, const float* pB);

// sub_53D7A0 (pFrom in eax, pTo in ecx): the distance of two objects across their regions.
float AI_GetDistance(CGObj* pFrom, CGObj* pTo);
