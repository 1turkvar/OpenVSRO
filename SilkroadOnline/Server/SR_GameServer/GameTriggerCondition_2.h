#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GameTriggerCommon.h"

// CGameTriggerCondition (vftable 0xB07E78, 0x78 bytes: the leaf conditions keep their pool's
// in-use byte at +0x78), its composite and the leaf conditions (pooled; the factories at
// 0x6919E0 .. 0x691C10). The constructors and the other slots come with later chunks.
// The leaves POSITION_EVENTZONE_IN / _OUT and MONSTER_KILL belong to
// GameTriggerCondition_POSITION_EVENTZONE_IN.cpp; they are declared here with the others.

class CGameTrigger;

struct RefTriggerCondition;

class CGameTriggerCondition : public CGameTriggerCommon
{
public:
    CGameTriggerCondition();
    virtual ~CGameTriggerCondition();                                       // 0
    // Slot 3: the test of the condition (its signature comes with the class).
    virtual int Slot03() = 0;                                               // 3
    // Slot 4: the release to the pool of the leaf class.
    virtual void Release() = 0;                                             // 4
    // Slot 5: the set-up from the reference row; 1 on success.
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5

    // sub_691C60 (trigger in ebx, row in esi; CGameTrigger::LoadConditions): the leaf
    // condition of the row's _RefTriggerCommon (TID1 2; TID2 / TID3 pick the class) from its
    // pool, set up by slot 5. NULL for a NULL row or trigger and when slot 5 fails; NULL
    // (asserted) for an unknown type. A missing common row is not checked.
    static CGameTriggerCondition* Create(const RefTriggerCondition* pRef, CGameTrigger* pTrigger);
    // sub_691F30 (__cdecl): the order of the composite's list (Sequence ascending).
    static BOOL CompareSequence(const CGameTriggerCondition* pLeft,
                                const CGameTriggerCondition* pRight);

public:
    WORD            m_wSequence;    // +40 the row's Sequence
    BYTE            m_ab42[0x78 - 0x42];
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition, m_wSequence) == 0x40);

C_ASSERT(sizeof(CGameTriggerCondition) == 0x78);

// CGameTriggerConditionComposite (vftable 0xB07E94, 0x84 bytes; CGameTrigger +0x5C).
class CGameTriggerConditionComposite : public CGameTriggerCondition
{
public:
    // CGameTriggerConditionComposite::ctor (0x67D6E0)
    CGameTriggerConditionComposite();
    virtual ~CGameTriggerConditionComposite();                              // 0
    virtual int Slot03();                                                   // 3
    virtual void Release();                                                 // 4

    // sub_691ED0 (__thiscall; CGameTrigger::LoadConditions): the condition goes to the end of
    // the list, then the list is sorted by CompareSequence. 1; 0 for a NULL condition.
    int AddCondition(CGameTriggerCondition* pCondition);                    // 0x691ED0

public:
    std::list<CGameTriggerCondition*> m_listCondition;  // +78
};

C_ASSERT(sizeof(CGameTriggerConditionComposite) == 0x84);

#define GAME_TRIGGER_CONDITION_LEAF(Class)                                                  \
    class Class : public CGameTriggerCondition                                              \
    {                                                                                       \
    public:                                                                                 \
        static Class* Create();                                                             \
        virtual int Slot03();                                                               \
        virtual void Release();                                                             \
        void ResetForPool() { Clear(); }                                                    \
                                                                                            \
    public:                                                                                 \
        BYTE m_bInUse;                                  /* +78 */                           \
        static CChunkAllocatorST<Class> s_Pool;                                             \
    };                                                                                      \
    C_ASSERT(FIELD_OFFSET(Class, m_bInUse) == 0x78);

GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_POSITION_EVENTZONE_IN)    // 2-1-1 0x6919E0
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_POSITION_EVENTZONE_OUT)   // 2-1-2 0x691A30
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_MONSTER_KILL)             // 2-2-1 0x691A80
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_MONSTER_HIVE_KILL)        // 2-2-2 0x691AD0
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_MONSTER_RARITY_KILL)      // 2-2-3 0x691B20
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_MONSTER_LEVEL_KILL)       // 2-2-4 0x691B70
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_VARIABLE_SINGLE)          // 2-3-1 0x691BC0
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_USER_LEVEL)               // 2-4-1 0x691C10
