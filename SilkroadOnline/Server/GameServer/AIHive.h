#pragma once

#include <winsock2.h>
#include <windows.h>
#include <map>
#include <vector>

#include "BSLib/BSDebug.h"

struct RefHiveRow;
struct RefNestRow;

// 0xC82620 (AITactics.h)
extern DWORD g_dwAITick;

// AIHive.h: AI::CAIHive, the spawn group of the nests of one _RefHive row in a game world, and
// the per instance spawn slots CGameAI builds for it. The constructor, the destructor and Init
// are in AIHive.cpp; the rest of CAIHive is Provided by GS54, the game world instances by GS76.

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
// AI::CAIHive (vftable 0xAF9B80, 0x38 bytes)

class __single_inheritance CAIHive;

class CAIHive
{
public:
    // The two steps Init binds (+08 / +0C). Provided by GS54 (the parameters are not known
    // here).
    typedef int (CAIHive::*PFN_STEP)();

    // sub_55E440 (__stdcall): no reference, no nests; +08 / +0C are left as they are.
    CAIHive();
    // AI::CAIHive::dtor (0x55E530, deleting vf00 0x55E4C0): Release, then the vector and the
    // map (sub_55E4E0).
    virtual ~CAIHive();                                                         // 0

    // sub_55E5B0 (reference in eax, hive in ecx; world ID, index pushed): the nests of the
    // reference in the world; the hive is slot dwIndex of the world instances. 0 without a
    // reference (asserted, Release), for a reference SetRef refuses or without a nest; 1.
    int Init(const RefHiveRow* pRef, WORD wWorldID, DWORD dwIndex);
    // sub_55E770 (reference in eax, hive in esi): the reference; FALSE for KeepMonsterCountType
    // 1 with MonsterCountPerPC 0 or a type from 2 on (asserted). Clamps the reference's
    // SpawnSpeed to its MaxIncrease (asserted).
    BYTE SetRef(const RefHiveRow* pRef);
    // sub_55E7C0 (hive in ecx, nest row in edi; world ID, index pushed): a nest of the row in
    // the region of the world (slot 1 of the nest with the index) goes to the map. 0, 1 without
    // a row (asserted), 2 when the region does not exist, 3 when the nest refused.
    int CreateNest(const RefNestRow* pNestRef, WORD wWorldID, DWORD dwIndex);
    // sub_55EDB0 (hive in esi): the nests are freed, no reference. Provided by GS54.
    void Release();
    // sub_55EA90 / sub_55EC10: the steps Init binds. Provided by GS54.
    int Step_55EA90();
    int Step_55EC10();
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
    PFN_STEP                m_pfnStep08;            // +08 sub_55EA90 after Init
    PFN_STEP                m_pfnStep0C;            // +0C sub_55EC10 after Init
    std::map<DWORD, CNest*> m_mapNest;              // +10 by NestID (the size is +18)
    std::vector<CNest*>     m_vecNest;              // +1C the nests of the map, in its order
    DWORD                   m_dwMaxCount;           // +2C the MaxTotalCount of the nests (per
                                                    //     player for KeepMonsterCountType 1)
    BYTE                    m_bOverwriteMax;        // +30 the reference's OverwriteMaxTotalCount
    BYTE                    m_ab31[3];              // +31
    DWORD                   m_dwIndex;              // +34 the slot of the world instances
};

C_ASSERT(sizeof(CAIHive::PFN_STEP) == 4);
C_ASSERT(FIELD_OFFSET(CAIHive, m_mapNest) == 0x10);
C_ASSERT(FIELD_OFFSET(CAIHive, m_vecNest) == 0x1C);
C_ASSERT(FIELD_OFFSET(CAIHive, m_dwIndex) == 0x34);
C_ASSERT(sizeof(CAIHive) == 0x38);

// sub_560E40 (nest; slot pushed): the nest takes the spawn slot. Provided by GS54.
void Nest_BindSlot(CNest* pNest, AI_NEST_SLOT* pSlot);

} // namespace AI
