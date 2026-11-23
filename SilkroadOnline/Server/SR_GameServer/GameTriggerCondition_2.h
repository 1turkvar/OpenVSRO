#pragma once
#include <winsock2.h>
#include <windows.h>
#include <list>
#include <map>
#include <string>
#include "BSLib/ChunkAllocator.h"
#include "SR_GameServer/GameTriggerCommon.h"

// CGameTriggerCondition (vftable 0xB07E78, 0x78 bytes: the leaf conditions keep their pool's
// in-use byte at +0x78), its composite and the leaf conditions (pooled; the factories at
// 0x6919E0 .. 0x691C10). The constructors and the other slots come with later chunks.
// The leaves POSITION_EVENTZONE_IN / _OUT and MONSTER_KILL belong to
// GameTriggerCondition_POSITION_EVENTZONE_IN.cpp; they are declared here with the others.

class CGameTrigger;

struct RefTriggerCondition;

// The parameters of a condition by ValueCodeName128 (the values are not deleted by Clear).
typedef std::map<std::string, CGameTriggerParam*> GameTriggerParamMap;

// What a condition result leads to (OnTrue / OnFalse of the row).
enum
{
    GAME_TRIGGER_COND_NEXT          = 1,    // "NEXT"
    GAME_TRIGGER_COND_RETURN_TRUE   = 2,    // "RETURN_TRUE"
    GAME_TRIGGER_COND_RETURN_FALSE  = 3     // "RETURN_FALSE"
};

class CGameTriggerCondition : public CGameTriggerCommon
{
public:
    // CGameTriggerCondition::ctor (0x67D500, __stdcall): the base, the string and the map,
    // then Clear (called directly).
    CGameTriggerCondition();
    // CGameTriggerCondition::dtor (0x67D580): Clear (directly), the map, the string, the base.
    virtual ~CGameTriggerCondition();                                       // 0
    // CGameTriggerCondition::vf01 (0x67D620): the base's Clear, the sequence, the results, the
    // group name, the map nodes (BUG(GS-2314): the parameters are not deleted) and the
    // trigger.
    virtual void Clear();                                                   // 1
    // Slot 3: the test of the condition (its signature comes with the class).
    virtual int Slot03() = 0;                                               // 3
    // Slot 4: the release to the pool of the leaf class.
    virtual void Release() = 0;                                             // 4
    // CGameTriggerCondition::vf05 (0x692120): the common row (SetFromRef), OnTrue / OnFalse
    // ("NEXT", "RETURN_TRUE", "RETURN_FALSE"; another text asserts), the sequence, the group
    // name and the trigger, then LoadParams. 1 on success; 0 for a NULL row or trigger.
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5

    // sub_6922E0 (group name in ecx, condition pushed; slot 5): a copy (CGameTriggerParam) of
    // every _RefTriggerConditionParam row of the group goes into the map by its
    // ValueCodeName128. A NULL row clears the map (asserted, FALSE). TRUE.
    BOOL LoadParams(const std::string& strGroup);

    // sub_691C60 (trigger in ebx, row in esi; CGameTrigger::LoadConditions): the leaf
    // condition of the row's _RefTriggerCommon (TID1 2; TID2 / TID3 pick the class) from its
    // pool, set up by slot 5. NULL for a NULL row or trigger and when slot 5 fails; NULL
    // (asserted) for an unknown type. A missing common row is not checked.
    static CGameTriggerCondition* Create(const RefTriggerCondition* pRef, CGameTrigger* pTrigger);
    // sub_691F30 (__cdecl): the order of the composite's list (Sequence ascending).
    static BOOL CompareSequence(const CGameTriggerCondition* pLeft,
                                const CGameTriggerCondition* pRight);

public:
    WORD                m_wSequence;        // +40 the row's Sequence
    DWORD               m_dwOnTrue;         // +44 GAME_TRIGGER_COND_*
    DWORD               m_dwOnFalse;        // +48 GAME_TRIGGER_COND_*
    std::string         m_strParamGroup;    // +4C ParamGroupCodeName128
    CGameTrigger*       m_pTrigger;         // +68
    GameTriggerParamMap m_mapParam;         // +6C
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition, m_wSequence) == 0x40);

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition, m_strParamGroup) == 0x4C);

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition, m_mapParam) == 0x6C);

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

// The leaves with a DWORD +0x7C: their slot 1 is CGameTriggerCondition::vf01_wrap (0x6902B0,
// one folded body): CGameTriggerCondition::Clear, then +0x7C = 0.
#define GAME_TRIGGER_CONDITION_LEAF_7C(Class)                                                   class Class : public CGameTriggerCondition                                                  {                                                                                           public:                                                                                         static Class* Create();                                                                     virtual void Clear();                                                                       virtual int Slot03();                                                                       virtual void Release();                                                                     void ResetForPool() { Clear(); }                                                                                                                                                    public:                                                                                         BYTE m_bInUse;                                  /* +78 */                                   DWORD m_dw7C;                                   /* +7C */                                   static CChunkAllocatorST<Class> s_Pool;                                                 };                                                                                          C_ASSERT(FIELD_OFFSET(Class, m_dw7C) == 0x7C);

GAME_TRIGGER_CONDITION_LEAF_7C(CGameTriggerCondition_POSITION_EVENTZONE_IN)  // 2-1-1 0x6919E0
GAME_TRIGGER_CONDITION_LEAF_7C(CGameTriggerCondition_POSITION_EVENTZONE_OUT) // 2-1-2 0x691A30
GAME_TRIGGER_CONDITION_LEAF_7C(CGameTriggerCondition_MONSTER_KILL)           // 2-2-1 0x691A80
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_MONSTER_HIVE_KILL)        // 2-2-2 0x691AD0
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_MONSTER_RARITY_KILL)      // 2-2-3 0x691B20
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_MONSTER_LEVEL_KILL)       // 2-2-4 0x691B70
GAME_TRIGGER_CONDITION_LEAF(CGameTriggerCondition_VARIABLE_SINGLE)          // 2-3-1 0x691BC0
// 2-4-1 (vftable 0xB08674, 0x9C bytes; Create 0x691C10): the level condition, with a string and
// a DWORD of its own (set by slot 5, chunk 111).
class CGameTriggerCondition_USER_LEVEL : public CGameTriggerCondition
{
public:
    // CGameTriggerCondition_USER_LEVEL::ctor (0x6916A0): the base, the string, then the base's
    // Clear (called directly), the string cleared and +0x98 zero.
    CGameTriggerCondition_USER_LEVEL();
    // CGameTriggerCondition_USER_LEVEL::dtor (0x691730; slot 0 0x696AD0): the same reset, then
    // the string and the base.
    virtual ~CGameTriggerCondition_USER_LEVEL();                            // 0

    static CGameTriggerCondition_USER_LEVEL* Create();
    // CGameTriggerCondition_USER_LEVEL::vf01 (0x6919C0): the base's Clear, the string cleared,
    // +0x98 zero. The binary returns the string clear's eax.
    virtual void Clear();                                                   // 1
    // CGameTriggerCondition_USER_LEVEL::vf03 (0x691940, chunk 111)
    virtual int Slot03();                                                   // 3
    // CGameTriggerCondition_USER_LEVEL::vf04 (0x691C20): the release to the pool ("why do you
    // about to delete already deleted !!!" and an assert when it is not in use).
    virtual void Release();                                                 // 4
    // CGameTriggerCondition_USER_LEVEL::vf05 (0x6917D0, chunk 111)
    virtual int Init(const RefTriggerCondition* pRef, CGameTrigger* pTrigger); // 5
    void ResetForPool() { Clear(); }

public:
    BYTE        m_bInUse;           // +78
    std::string m_str7C;            // +7C
    DWORD       m_dw98;             // +98

    static CChunkAllocatorST<CGameTriggerCondition_USER_LEVEL> s_Pool;
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_USER_LEVEL, m_str7C) == 0x7C);
C_ASSERT(FIELD_OFFSET(CGameTriggerCondition_USER_LEVEL, m_dw98) == 0x98);
C_ASSERT(sizeof(CGameTriggerCondition_USER_LEVEL) == 0x9C);
