#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"

struct RefHiveRow;

// 0xC82620 (AITactics.h)
extern DWORD g_dwAITick;

// AIHive.h: AI::CAIHive, the spawn group of the nests of one _RefHive row in a game world, and
// the per instance spawn slots CGameAI builds for it. Provided by GS54 (CAIHive) and GS76 (the
// game world instances): only what CGameAI (GS50) uses is declared here.

namespace AI
{

class CNest;

// ---------------------------------------------------------------------------------------------
// The spawn state of one nest of a hive in one game world instance (32 bytes; sub_54BBF0 fills
// it, sub_560E40 (GS54) binds it to its nest).

struct AI_NEST_SLOT
{
    DWORD           dw00;                   // +00 0
    float           af04[3];                // +04 0
    DWORD           dw10;                   // +10 0
    DWORD           bNoRespawnType;         // +14 1 (the nest's Type == 0 when bound)
    DWORD           dwRespawn;              // +18 1 (the nest's Respawn when bound)
    DWORD           dwMaxTotalCount;        // +1C 0 (the nest's MaxTotalCount when bound)
};

C_ASSERT(sizeof(AI_NEST_SLOT) == 0x20);

// The spawn state of one hive in one game world instance (64 bytes; the vector +18 of the
// instance, indexed by the hive's index +34).
struct AI_HIVE_SLOT
{
    // sub_54A800 (__stdcall; the element constructor of sub_54E540): everything 0 but +28,
    // the AI tick. (The original stores +00 .. +14 twice.)
    AI_HIVE_SLOT()
    {
        for (int i = 0; i < 6; ++i)
            adw00[i] = 0;
        dw28 = g_dwAITick;
        f38 = 0.0f;
        dw3C = 0;
        dw2C = 0;
        dw30 = 0;
        dw34 = 0;
    }

    DWORD                       adw00[6];           // +00
    std::vector<AI_NEST_SLOT>   vecNest;            // +18 one per nest of the hive
    DWORD                       dw28;               // +28 the AI tick when made
    DWORD                       dw2C;               // +2C
    DWORD                       dw30;               // +30
    DWORD                       dw34;               // +34 0 when built
    float                       f38;                // +38
    DWORD                       dw3C;               // +3C sub_55EFE0 of the hive
};

C_ASSERT(FIELD_OFFSET(AI_HIVE_SLOT, vecNest) == 0x18);
C_ASSERT(sizeof(AI_HIVE_SLOT) == 0x40);

// ---------------------------------------------------------------------------------------------
// AI::CAIHive (vftable 0xAF9B80, 0x38 bytes). Provided by GS54.

class CAIHive
{
public:
    // sub_55E440 (__stdcall)
    CAIHive();
    // AI::CAIHive::vf00 (0x55E4C0)
    virtual ~CAIHive();                                                         // 0

    // sub_55E5B0 (reference in eax, hive in ecx; world ID, index pushed): the nests of the
    // reference in the world; the hive is slot dwIndex of the world instances.
    void Init(const RefHiveRow* pRef, WORD wWorldID, DWORD dwIndex);
    // sub_55E910 (slot in eax, hive in ecx; world ID, instance ID pushed): the spawn pass of
    // the hive in one instance.
    void Update(AI_HIVE_SLOT* pSlot, WORD wWorldID, WORD wInstanceID);
    // sub_55EA20 (__stdcall hive): FALSE when the hive cannot start (CGameAI::Initialize
    // fails).
    BOOL Start();
    // sub_55EFE0 (hive): the value of +3C of a new slot.
    DWORD GetSlotValue();
    // sub_55F080 (hive; ID pushed): the nest of the hive with the ID, NULL without one.
    CNest* FindNest(DWORD dwNestID);
    // sub_55F0E0 (__stdcall hive; world ID / instance ID pair, slot pushed): the 30 s pass of
    // the hive in one instance (CGameAI::OnSchedule). Returns 1. Provided by GS54.
    int OnSchedule(const WORD* pwWorldInstanceID, AI_HIVE_SLOT* pSlot);

public:
    const RefHiveRow*       m_pRef;                 // +04
    BYTE                    m_ab08[0x18 - 0x08];    // +08
    DWORD                   m_dwNestCount;          // +18
    std::vector<CNest*>     m_vecNest;              // +1C
    BYTE                    m_ab2C[0x34 - 0x2C];    // +2C
    DWORD                   m_dwIndex;              // +34 the slot of the world instances
};

C_ASSERT(FIELD_OFFSET(CAIHive, m_dwNestCount) == 0x18);
C_ASSERT(FIELD_OFFSET(CAIHive, m_dwIndex) == 0x34);
C_ASSERT(sizeof(CAIHive) == 0x38);

// sub_560E40 (nest; slot pushed): the nest takes the spawn slot. Provided by GS54.
void Nest_BindSlot(CNest* pNest, AI_NEST_SLOT* pSlot);

} // namespace AI
