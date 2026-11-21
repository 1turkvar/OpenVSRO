#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "GameServer/GObj.h"                    // GOBJ_PLACE

namespace AI
{
class CTactics;
}

// AIState.h: the states of the AI of a monster (CAIState and its 16 kinds). AI::CTactics owns
// one state of every kind (m_vecState, index = state ID) and runs the current one: Enter when it
// becomes current, Update every pass, Leave when another one takes over, the events (slot 5 and
// the handlers of slots 6 .. 47) in between. The custom states (IDs from 16 on, e.g.
// CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN) come from the allocators of CAIStateManager and replace a
// state of the tactics while it runs.
//
// The constructors, the state IDs (slot 1) and the destructors are defined in AIStates.cpp; the
// other slots live in GS53 (0x558B50 .. 0x55B0xx).

enum AI_STATE_ID
{
    AI_STATE_SPAWN          = 0,
    AI_STATE_IDLE           = 1,
    AI_STATE_WANDER         = 2,
    AI_STATE_BATTLE         = 3,
    AI_STATE_FLEE           = 4,
    AI_STATE_HOMING         = 5,
    AI_STATE_MOVING         = 6,
    AI_STATE_EMOTION        = 7,
    AI_STATE_HOLDON         = 8,
    AI_STATE_FOLLOW         = 9,
    AI_STATE_WATCHOUT       = 10,
    AI_STATE_PATROL         = 11,
    AI_STATE_AUTOCOMMAND    = 12,
    AI_STATE_PICKITEM       = 13,
    AI_STATE_PENDING        = 14,
    AI_STATE_DEAD           = 15,
    AI_STATE_COUNT          = 16,       // the size of the state tables of AI::CTactics
};

// The places the states and AI::CTactics keep are cleared field by field in the constructors
// (all but w0A, which keeps what the memory held).
inline void AIPlace_Clear(GOBJ_PLACE* pPlace)
{
    pPlace->z = 0.0f;
    pPlace->y = 0.0f;
    pPlace->dw00 = 0;
    pPlace->x = 0.0f;
    pPlace->dw04 = 0;
    pPlace->wRegionID = 0;
}

// ---------------------------------------------------------------------------------------------
// CAIState (vftable 0xAF86D4, 48 slots, 0x1C bytes). Slots 6 .. 47 are the event handlers of
// the states (two DWORD parameters, slot 36 a WORD and two DWORDs); their meaning is known only
// from GS53, so they keep neutral names. Slots 9 / 10 are ReturnConst_0_5 (0x559000), slots
// 37 / 39 / 40 / 41 / 43 share 0x5599A0.

class CAIState
{
public:
    // sub_558B50 (state in eax, tactics in ecx): +0C / +10 0, the next state IDLE; the state ID
    // (+08) and the duration (+14) are left to the kinds. Provided by GS53.
    explicit CAIState(AI::CTactics* pTactics);
    // CAIState::scalar_deleting_dtor (0x53DB70, the code of CTrigger's): only the vtable.
    virtual ~CAIState() {}                                                      // 0

    // The state ID (AI_STATE_*, the custom states 16 and up).
    virtual WORD GetStateID() = 0;                                              // 1

    // Provided by GS53.
    // vf02 (0x558B70): the start time is now, no duration; 0. Below 0 the tactics falls back to
    // IDLE.
    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2
    // vf03 (0x558B90): -1 when the duration is over, 0 otherwise.
    virtual int Update();                                                       // 3
    // ReturnConst_0_6 (0x559C70)
    virtual int Leave();                                                        // 4
    // vf05 (0x558BB0): the events of AI::CTactics::OnEvent (slot 7 of the command source).
    virtual int OnEvent(int nEvent, DWORD dwParam1, DWORD dwParam2);            // 5
    virtual int Slot06(DWORD dwParam1, DWORD dwParam2);                         // 6
    virtual int Slot07(DWORD dwParam1, DWORD dwParam2);                         // 7
    virtual int Slot08(DWORD dwParam1, DWORD dwParam2);                         // 8
    virtual int Slot09(DWORD dwParam1, DWORD dwParam2);                         // 9
    virtual int Slot10(DWORD dwParam1, DWORD dwParam2);                         // 10
    virtual int Slot11(DWORD dwParam1, DWORD dwParam2);                         // 11
    virtual int Slot12(DWORD dwParam1, DWORD dwParam2);                         // 12
    virtual int Slot13(DWORD dwParam1, DWORD dwParam2);                         // 13
    virtual int Slot14(DWORD dwParam1, DWORD dwParam2);                         // 14
    virtual int Slot15(DWORD dwParam1, DWORD dwParam2);                         // 15
    virtual int Slot16(DWORD dwParam1, DWORD dwParam2);                         // 16
    virtual int Slot17(DWORD dwParam1, DWORD dwParam2);                         // 17
    virtual int Slot18(DWORD dwParam1, DWORD dwParam2);                         // 18
    virtual int Slot19(DWORD dwParam1, DWORD dwParam2);                         // 19
    virtual int Slot20(DWORD dwParam1, DWORD dwParam2);                         // 20
    virtual int Slot21(DWORD dwParam1, DWORD dwParam2);                         // 21
    virtual int Slot22(DWORD dwParam1, DWORD dwParam2);                         // 22
    virtual int Slot23(DWORD dwParam1, DWORD dwParam2);                         // 23
    virtual int Slot24(DWORD dwParam1, DWORD dwParam2);                         // 24
    virtual int Slot25(DWORD dwParam1, DWORD dwParam2);                         // 25
    virtual int Slot26(DWORD dwParam1, DWORD dwParam2);                         // 26
    virtual int Slot27(DWORD dwParam1, DWORD dwParam2);                         // 27
    virtual int Slot28(DWORD dwParam1, DWORD dwParam2);                         // 28
    virtual int Slot29(DWORD dwParam1, DWORD dwParam2);                         // 29
    virtual int Slot30(DWORD dwParam1, DWORD dwParam2);                         // 30
    virtual int Slot31(DWORD dwParam1, DWORD dwParam2);                         // 31
    virtual int Slot32(DWORD dwParam1, DWORD dwParam2);                         // 32
    virtual int Slot33(DWORD dwParam1, DWORD dwParam2);                         // 33
    virtual int Slot34(DWORD dwParam1, DWORD dwParam2);                         // 34
    virtual int Slot35(DWORD dwParam1, DWORD dwParam2);                         // 35
    virtual int Slot36(WORD wParam, DWORD dwParam1, DWORD dwParam2);            // 36
    virtual int Slot37(DWORD dwParam1, DWORD dwParam2);                         // 37
    virtual int Slot38(DWORD dwParam1, DWORD dwParam2);                         // 38
    virtual int Slot39(DWORD dwParam1, DWORD dwParam2);                         // 39
    virtual int Slot40(DWORD dwParam1, DWORD dwParam2);                         // 40
    virtual int Slot41(DWORD dwParam1, DWORD dwParam2);                         // 41
    virtual int Slot42(DWORD dwParam1, DWORD dwParam2);                         // 42
    virtual int Slot43(DWORD dwParam1, DWORD dwParam2);                         // 43
    virtual int Slot44(DWORD dwParam1, DWORD dwParam2);                         // 44
    virtual int Slot45(DWORD dwParam1, DWORD dwParam2);                         // 45
    virtual int Slot46(DWORD dwParam1, DWORD dwParam2);                         // 46
    virtual int Slot47(DWORD dwParam1, DWORD dwParam2);                         // 47

public:
    AI::CTactics*   m_pTactics;             // +04
    WORD            m_wStateID;             // +08 set by the kinds
    WORD            m_w0A;                  // +0A
    DWORD           m_dw0C;                 // +0C
    DWORD           m_dwStartTime;          // +10 the AI tick of Enter
    DWORD           m_dwDuration;           // +14 0: no limit
    DWORD           m_dwNextState;          // +18 the state to go back to (IDLE)
};

C_ASSERT(FIELD_OFFSET(CAIState, m_wStateID) == 0x08);
C_ASSERT(FIELD_OFFSET(CAIState, m_dwNextState) == 0x18);
C_ASSERT(sizeof(CAIState) == 0x1C);

// The step every kind shares: the constructor stores the state ID after the base, slot 1
// returns it (CAIState_SPAWN::vf01 0x53DC40, ReturnConst_1_2 0x506380 for IDLE, the other
// vf01 functions 0x53DE50 .. 0x53E9E0).
template <WORD STATE_ID>
class CAIStateT : public CAIState
{
public:
    explicit CAIStateT(AI::CTactics* pTactics)
        : CAIState(pTactics)
    {
        m_wStateID = STATE_ID;
    }

    virtual WORD GetStateID()                                                   // 1
    {
        return STATE_ID;
    }
};

// ---------------------------------------------------------------------------------------------
// The kinds (vftables 0xAF880C .. 0xAF948C). Every slot listed below is Provided by GS53; the
// others are CAIState's.

// vftable 0xAF880C, 0x1C bytes
class CAIState_SPAWN : public CAIStateT<AI_STATE_SPAWN>
{
public:
    // CAIState_SPAWN::ctor (0x53DB90)
    explicit CAIState_SPAWN(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x559C00
    virtual int Update();                                                       // 3 0x559C40
};

// vftable 0xAF88D4, 0x1C bytes (made by the allocators of CAIStateManager, ctor 0x55B090 in
// GS53).
class CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN : public CAIState_SPAWN
{
public:
    // Provided by GS53 (0x55B090).
    explicit CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN(AI::CTactics* pTactics);

    virtual int Update();                                                       // 3 0x559C70
    virtual int Slot30(DWORD dwParam1, DWORD dwParam2);                         // 30 0x55B010
};

// vftable 0xAF899C, 0x1C bytes
class CAIState_IDLE : public CAIStateT<AI_STATE_IDLE>
{
public:
    // CAIState_IDLE::ctor (0x53DD20)
    explicit CAIState_IDLE(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x559C80
    virtual int Update();                                                       // 3 0x55A8B0
    virtual int Slot41(DWORD dwParam1, DWORD dwParam2);                         // 41 0x559CF0
};

// vftable 0xAF8A64, 0x1C bytes
class CAIState_WANDER : public CAIStateT<AI_STATE_WANDER>
{
public:
    // CAIState_WANDER::ctor (0x53DDF0)
    explicit CAIState_WANDER(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x559DF0
    virtual int Update();                                                       // 3 0x559EB0
    virtual int Slot11(DWORD dwParam1, DWORD dwParam2);                         // 11 0x559F70
};

// vftable 0xAF8B2C, 0x1C bytes. Slots 19 and 27 are ReturnConst_0_5 (0x559000).
class CAIState_BATTLE : public CAIStateT<AI_STATE_BATTLE>
{
public:
    // CAIState_BATTLE::ctor (0x53DED0)
    explicit CAIState_BATTLE(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x559FB0
    virtual int Update();                                                       // 3 0x55A090
    virtual int Leave();                                                        // 4 0x55A240
    virtual int Slot06(DWORD dwParam1, DWORD dwParam2);                         // 6 0x55A2E0
    virtual int Slot19(DWORD dwParam1, DWORD dwParam2);                         // 19 0x559000
    virtual int Slot23(DWORD dwParam1, DWORD dwParam2);                         // 23 0x55A360
    virtual int Slot27(DWORD dwParam1, DWORD dwParam2);                         // 27 0x559000
    virtual int Slot29(DWORD dwParam1, DWORD dwParam2);                         // 29 0x55A320
    virtual int Slot32(DWORD dwParam1, DWORD dwParam2);                         // 32 0x55A390
    virtual int Slot44(DWORD dwParam1, DWORD dwParam2);                         // 44 0x55A250
};

// vftable 0xAF8BF4, 0x1C bytes
class CAIState_FLEE : public CAIStateT<AI_STATE_FLEE>
{
public:
    // CAIState_FLEE::ctor (0x53DFB0)
    explicit CAIState_FLEE(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55A450
    virtual int Update();                                                       // 3 0x55A4A0
    virtual int Leave();                                                        // 4 0x55A520
};

// vftable 0xAF8CBC (49 slots), 0x20 bytes
class CAIState_HOMING : public CAIStateT<AI_STATE_HOMING>
{
public:
    // CAIState_HOMING::ctor (0x53E090)
    explicit CAIState_HOMING(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55A540
    virtual int Update();                                                       // 3 0x55A690
    virtual bool Slot48();                                                      // 48 0x55A720

public:
    DWORD           m_dw1C;                 // +1C not initialised
};

C_ASSERT(sizeof(CAIState_HOMING) == 0x20);

// vftable 0xAF8D84, 0x1C bytes
class CAIState_MOVING : public CAIStateT<AI_STATE_MOVING>
{
public:
    // CAIState_MOVING::ctor (0x53E170)
    explicit CAIState_MOVING(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55A730
    virtual int Update();                                                       // 3 0x55A810
};

// vftable 0xAF8E4C, 0x1C bytes
class CAIState_EMOTION : public CAIStateT<AI_STATE_EMOTION>
{
public:
    // CAIState_EMOTION::ctor (0x53E250)
    explicit CAIState_EMOTION(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55A880
    virtual int Update();                                                       // 3 0x55A8B0 (IDLE's)
};

// vftable 0xAF8F14, 0x1C bytes
class CAIState_HOLDON : public CAIStateT<AI_STATE_HOLDON>
{
public:
    // CAIState_HOLDON::ctor (0x53E330)
    explicit CAIState_HOLDON(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55AF20
    virtual int Update();                                                       // 3 0x559C70
};

// vftable 0xAF8FDC, 0x1C bytes
class CAIState_FOLLOW : public CAIStateT<AI_STATE_FOLLOW>
{
public:
    // CAIState_FOLLOW::ctor (0x53E410)
    explicit CAIState_FOLLOW(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55A930
    virtual int Update();                                                       // 3 0x55A960
    virtual int Slot26(DWORD dwParam1, DWORD dwParam2);                         // 26 0x55A9D0
};

// vftable 0xAF90A4, 0x34 bytes
class CAIState_WATCHOUT : public CAIStateT<AI_STATE_WATCHOUT>
{
public:
    // CAIState_WATCHOUT::ctor (0x53E4F0)
    explicit CAIState_WATCHOUT(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55AA10
    virtual int Update();                                                       // 3 0x55AA60

public:
    GOBJ_PLACE      m_Place;                // +1C
};

C_ASSERT(sizeof(CAIState_WATCHOUT) == 0x34);

// vftable 0xAF916C, 0x50 bytes
class CAIState_PATROL : public CAIStateT<AI_STATE_PATROL>
{
public:
    // CAIState_PATROL::ctor (0x53E5E0)
    explicit CAIState_PATROL(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55AA90
    virtual int Update();                                                       // 3 0x55AB30

public:
    DWORD           m_dw1C;                 // +1C not initialised
    GOBJ_PLACE      m_Place1;               // +20
    GOBJ_PLACE      m_Place2;               // +38
};

C_ASSERT(FIELD_OFFSET(CAIState_PATROL, m_Place1) == 0x20);
C_ASSERT(sizeof(CAIState_PATROL) == 0x50);

// vftable 0xAF9234, 0x1C bytes
class CAIState_PENDING : public CAIStateT<AI_STATE_PENDING>
{
public:
    // CAIState_PENDING::ctor (0x53E6E0)
    explicit CAIState_PENDING(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55AF40
    virtual int Update();                                                       // 3 0x55AF60
};

// vftable 0xAF92FC, 0x20 bytes
class CAIState_PICKITEM : public CAIStateT<AI_STATE_PICKITEM>
{
public:
    // CAIState_PICKITEM::ctor (0x53E7C0)
    explicit CAIState_PICKITEM(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55AB70
    virtual int Update();                                                       // 3 0x55AC20
    virtual int Leave();                                                        // 4 0x55AD60
    virtual int Slot26(DWORD dwParam1, DWORD dwParam2);                         // 26 0x55AEA0

public:
    DWORD           m_dw1C;                 // +1C not initialised
};

C_ASSERT(sizeof(CAIState_PICKITEM) == 0x20);

// vftable 0xAF93C4, 0x24 bytes
class CAIState_AUTOCOMMAND : public CAIStateT<AI_STATE_AUTOCOMMAND>
{
public:
    // CAIState_AUTOCOMMAND::ctor (0x53E8A0)
    explicit CAIState_AUTOCOMMAND(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55AEE0
    virtual int Update();                                                       // 3 0x55AF00

public:
    DWORD           m_dw1C;                 // +1C not initialised
    DWORD           m_dw20;                 // +20 not initialised
};

C_ASSERT(sizeof(CAIState_AUTOCOMMAND) == 0x24);

// vftable 0xAF948C, 0x20 bytes
class CAIState_DEAD : public CAIStateT<AI_STATE_DEAD>
{
public:
    // CAIState_DEAD::ctor (0x53E980)
    explicit CAIState_DEAD(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55AFC0
    virtual int Update();                                                       // 3 0x55AFF0

public:
    DWORD           m_dw1C;                 // +1C not initialised; the update sets it to 1
};

C_ASSERT(sizeof(CAIState_DEAD) == 0x20);

// ---------------------------------------------------------------------------------------------
// Provided by GS53: CAIStateManager (vftable 0xAF9AB4; 0xD6A978), the allocators of the custom
// states (+08 std::vector<CAIStateAllocator*>, index state ID - 16) and the custom state IDs of
// every tactics (sub_55B6A0).

typedef std::vector<CAIState*> AIStateVector;

class CAIStateManager;

// 0xD6A978
extern CAIStateManager* g_pAIStateManager;

inline CAIStateManager* GetSingleton_CAIStateManager()
{
    if (!g_pAIStateManager)
        BSAssertFail();
    return g_pAIStateManager;
}

// sub_55B480 (manager in ebx; tactics, its states, its saved states pushed): every state the
// tactics has a custom state for is saved and replaced by one of the custom state's allocator
// (with the tactics); 1.
int AIStateManager_InstallCustomStates(CAIStateManager* pMgr, AI::CTactics* pTactics,
                                       AIStateVector* pStates, AIStateVector* pSaved);
// sub_55B5A0 (manager in ebx, tactics in eax; states, saved states pushed): the saved states go
// back, the custom states to their allocators; 1.
int AIStateManager_RestoreStates(CAIStateManager* pMgr, AI::CTactics* pTactics,
                                 AIStateVector* pStates, AIStateVector* pSaved);
