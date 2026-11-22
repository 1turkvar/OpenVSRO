#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GObj.h"                    // GOBJ_PLACE

namespace AI
{
class CTactics;
}

// AIState.h: the states of the AI of a monster (CAIState and its 16 kinds). AI::CTactics owns
// one state of every kind (m_vecState, index = state ID) and runs the current one: Enter when it
// becomes current, Update every pass, Leave when another one takes over, the events in between.
// The custom states (IDs from 16 on, e.g. CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN) come from the
// allocators of CAIStateManager (AIStateManager.h) and replace a state of the tactics while it
// runs.
//
// Two event channels reach a state:
// - OnEvent (slot 5): the command source events (CSNM) the game objects send through
//   AI::CTactics::OnEvent; each one goes to one handler slot (OnCSNM<event>).
// - OnAIEvent (slot 36): the AI events 33 .. 43 the states raise themselves, mostly from
//   Update; each one goes to slot 37 .. 47 (OnAIEvent<event>). 2 means the state changed.
//
// The slots of CAIState are in AIState.cpp, the constructors and the slots of the kinds in
// AIStates.cpp.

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

    // The custom states (CAIStateManager, allocator index ID - 16).
    AI_STATE_CUSTOM_FIRST               = 16,
    AI_STATE_CUSTOM_SPAWN_SUMMON_SHYTAN = 17,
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
// CAIState (vftable 0xAF86D4, 48 slots, 0x1C bytes)

class CAIState
{
public:
    // sub_558B30 (in eax; the element constructor of the custom states): no tactics, +0C / +10
    // 0, the next state IDLE.
    CAIState();
    // sub_558B50 (state in eax, tactics in ecx): the same with the tactics. The state ID (+08)
    // and the duration (+14) are left to the kinds.
    explicit CAIState(AI::CTactics* pTactics);
    // CAIState::scalar_deleting_dtor (0x53DB70, the code of CTrigger's): only the vtable.
    virtual ~CAIState() {}                                                      // 0

    // The state ID (AI_STATE_*; CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN answers SPAWN's 0).
    virtual WORD GetStateID() = 0;                                              // 1

    // vf02 (0x558B70): the start time is now, no duration; 0. Below 0 the tactics falls back to
    // IDLE.
    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2
    // vf03 (0x558B90): -1 when the duration is over, 0 otherwise.
    virtual int Update();                                                       // 3
    // ReturnConst_0_6 (0x559C70)
    virtual int Leave()                                                         // 4
    {
        return 0;
    }
    // vf05 (0x558BB0): the command source events 0, 2, 4 .. 6, 8 .. 31 to their handlers (the
    // others are asserted; 0).
    virtual int OnEvent(int nEvent, DWORD dwParam1, DWORD dwParam2);            // 5

    // The handlers of OnEvent (the CSNM event in the name). 1 when the event was taken (some
    // senders test for it).
    // vf06 (0x558EA0): attacked (param 1: the attack, game ID first, the aggro +08).
    virtual int OnCSNM02(DWORD dwParam1, DWORD dwParam2);                       // 6
    // vf07 (0x558F20): the owner died (param 2: the kind; from 2 on the nest is told).
    virtual int OnCSNM00(DWORD dwParam1, DWORD dwParam2);                       // 7
    // vf08 (0x558F70): the summon skill timer (param 1: the interval, -1: due now).
    virtual int OnCSNM04(DWORD dwParam1, DWORD dwParam2);                       // 8
    // ReturnConst_0_5 (0x559000)
    virtual int OnCSNM05(DWORD dwParam1, DWORD dwParam2)                        // 9
    {
        return 0;
    }
    // ReturnConst_0_5 (0x559000): the owner started to move.
    virtual int OnCSNM06(DWORD dwParam1, DWORD dwParam2)                        // 10
    {
        return 0;
    }
    // vf11 (0x559010): the owner stopped; 1 when it is stuck (AI event 40 changed the state).
    virtual int OnCSNM08(DWORD dwParam1, DWORD dwParam2);                       // 11
    // vf12 (0x559140) / vf13 (0x559190): a COS lost / got its owner.
    virtual int OnCSNM09(DWORD dwParam1, DWORD dwParam2);                       // 12
    virtual int OnCSNM10(DWORD dwParam1, DWORD dwParam2);                       // 13
    // vf14 (0x5591B0): a leader (param 1: kind BYTE, game ID +04).
    virtual int OnCSNM11(DWORD dwParam1, DWORD dwParam2);                       // 14
    // vf15 (0x559260): the leader (param 1: its game ID) left.
    virtual int OnCSNM12(DWORD dwParam1, DWORD dwParam2);                       // 15
    // vf16 (0x5592B0): the owner changed its block (param 1).
    virtual int OnCSNM13(DWORD dwParam1, DWORD dwParam2);                       // 16
    // vf17 (0x559310): an auto command failed (param 1: sAutoCommand*, param 2: the error).
    virtual int OnCSNM16(DWORD dwParam1, DWORD dwParam2);                       // 17
    // vf18 (0x559450): an auto command was queued.
    virtual int OnCSNM17(DWORD dwParam1, DWORD dwParam2);                       // 18
    // vf19 (0x559470): a gold pet attacks (param 1: the target ID).
    virtual int OnCSNM18(DWORD dwParam1, DWORD dwParam2);                       // 19
    // vf20 (0x5594F0): move to a place (param 1: GOBJ_PLACE*).
    virtual int OnCSNM22(DWORD dwParam1, DWORD dwParam2);                       // 20
    // vf21 (0x559580) / vf22 (0x5595A0): follow / watch out.
    virtual int OnCSNM23(DWORD dwParam1, DWORD dwParam2);                       // 21
    virtual int OnCSNM24(DWORD dwParam1, DWORD dwParam2);                       // 22
    // vf23 (0x5595C0): attack (param 1: the target ID).
    virtual int OnCSNM25(DWORD dwParam1, DWORD dwParam2);                       // 23
    // vf24 (0x559600): hold on.
    virtual int OnCSNM26(DWORD dwParam1, DWORD dwParam2);                       // 24
    // vf25 (0x559620): patrol to a place (param 1: GOBJ_PLACE*).
    virtual int OnCSNM27(DWORD dwParam1, DWORD dwParam2);                       // 25
    // vf26 (0x559670): pick an item (param 1: its game ID).
    virtual int OnCSNM28(DWORD dwParam1, DWORD dwParam2);                       // 26
    // vf27 (0x5596A0): the 0x3091 command.
    virtual int OnCSNM29(DWORD dwParam1, DWORD dwParam2);                       // 27
    // vf28 (0x5594C0): an attack was refused.
    virtual int OnCSNM19(DWORD dwParam1, DWORD dwParam2);                       // 28
    // vf29 (0x559BB0): attacked, seen by the AI (param 1: the attack, game ID first).
    virtual int OnCSNM14(DWORD dwParam1, DWORD dwParam2);                       // 29
    // vf30 (0x5592D0): "CAIState::OnCSNM_Activate_AI" in its log.
    virtual int OnCSNM15(DWORD dwParam1, DWORD dwParam2);                       // 30
    // vf31 (0x5596F0): the target (param 1); not reached through OnEvent.
    virtual int SetTarget(DWORD dwParam1, DWORD dwParam2);                      // 31
    // vf32 (0x559710) / vf33 (0x559760): an abnormal state started (param 1: its kind, param
    // 2: the caster for kind 9) / ended.
    virtual int OnCSNM20(DWORD dwParam1, DWORD dwParam2);                       // 32
    virtual int OnCSNM21(DWORD dwParam1, DWORD dwParam2);                       // 33
    // vf34 (0x559770) / vf35 (0x559790): the AI was switched on / off.
    virtual int OnCSNM30(DWORD dwParam1, DWORD dwParam2);                       // 34
    virtual int OnCSNM31(DWORD dwParam1, DWORD dwParam2);                       // 35

    // vf36 (0x5597B0): the AI events 33 .. 43 to slots 37 .. 47 (others asserted; 0).
    virtual int OnAIEvent(WORD wEvent, DWORD dwParam1, DWORD dwParam2);         // 36
    // 0x5599A0 (slots 37 / 39 / 40 / 41 / 43): back to IDLE; 2.
    virtual int OnAIEvent33(DWORD dwParam1, DWORD dwParam2);                    // 37
    // vf38 (0x559900): a valid target within the pursuit range: BATTLE (2).
    virtual int OnAIEvent34(DWORD dwParam1, DWORD dwParam2);                    // 38
    virtual int OnAIEvent35(DWORD dwParam1, DWORD dwParam2);                    // 39
    virtual int OnAIEvent36(DWORD dwParam1, DWORD dwParam2);                    // 40
    virtual int OnAIEvent37(DWORD dwParam1, DWORD dwParam2);                    // 41
    // vf42 (0x559980): HOMING; 2.
    virtual int OnAIEvent38(DWORD dwParam1, DWORD dwParam2);                    // 42
    virtual int OnAIEvent39(DWORD dwParam1, DWORD dwParam2);                    // 43
    // vf44 (0x5599C0): a pet or mercenary warps to its leader, others leave the nest; IDLE.
    virtual int OnAIEvent40(DWORD dwParam1, DWORD dwParam2);                    // 44
    // vf45 (0x559A80): a monster that cannot move forgets its skill target.
    virtual int OnAIEvent41(DWORD dwParam1, DWORD dwParam2);                    // 45
    // vf46 (0x559AD0): param 1 (BYTE) 1: IDLE; 2 / 3: the run mode command.
    virtual int OnAIEvent42(DWORD dwParam1, DWORD dwParam2);                    // 46
    // vf47 (0x559B80): param 1 (BYTE) 0: FOLLOW.
    virtual int OnAIEvent43(DWORD dwParam1, DWORD dwParam2);                    // 47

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
    CAIStateT()
    {
        m_wStateID = STATE_ID;
    }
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
// The kinds (vftables 0xAF880C .. 0xAF948C): the slots listed below, the others are CAIState's.

// vftable 0xAF880C, 0x1C bytes
class CAIState_SPAWN : public CAIStateT<AI_STATE_SPAWN>
{
public:
    // CAIState_SPAWN::ctor_2 (0x55B030): CAIState's sub_558B30, then the ID.
    CAIState_SPAWN() {}
    // CAIState_SPAWN::ctor (0x53DB90)
    explicit CAIState_SPAWN(AI::CTactics* pTactics);

    // vf02 (0x559C00): -1 without a reference tactics or with its flag 8; the skill commands.
    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2
    // vf03 (0x559C40): after 3 s the AI event 33.
    virtual int Update();                                                       // 3
};

// vftable 0xAF88D4, 0x1C bytes (made by the allocator of CAIStateManager, ID 17).
class CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN : public CAIState_SPAWN
{
public:
    // CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN::ctor (0x55B090): SPAWN's, then the ID 17.
    CAISTATE_CUSTOM_SPAWN_SUMMON_SHYTAN();

    // ReturnConst_0_6 (0x559C70)
    virtual int Update()                                                        // 3
    {
        return 0;
    }
    // vf30 (0x55B010): IDLE; 1.
    virtual int OnCSNM15(DWORD dwParam1, DWORD dwParam2);                       // 30
};

// vftable 0xAF899C, 0x1C bytes
class CAIState_IDLE : public CAIStateT<AI_STATE_IDLE>
{
public:
    // CAIState_IDLE::ctor (0x53DD20)
    explicit CAIState_IDLE(AI::CTactics* pTactics);

    // vf02 (0x559C80): a random duration, no target; a monster out of its home radius goes home
    // (AI event 38).
    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2
    // sub_55A8B0 (also EMOTION's): the scan (action 4) and action 8; AI event 33 when over.
    virtual int Update();                                                       // 3
    // vf41 (0x559CF0): WANDER at random (never for mercenaries, some pets, a COS whose owner
    // rides, siege objects), else IDLE again; 2.
    virtual int OnAIEvent37(DWORD dwParam1, DWORD dwParam2);                    // 41
};

// vftable 0xAF8A64, 0x1C bytes
class CAIState_WANDER : public CAIStateT<AI_STATE_WANDER>
{
public:
    // CAIState_WANDER::ctor (0x53DDF0)
    explicit CAIState_WANDER(AI::CTactics* pTactics);

    // vf02 (0x559DF0): -1 for an owner that cannot move or a COS that is no mercenary; a
    // random step.
    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2
    // vf03 (0x559EB0)
    virtual int Update();                                                       // 3
    // vf11 (0x559F70): CAIState's; IDLE when it did not take the event.
    virtual int OnCSNM08(DWORD dwParam1, DWORD dwParam2);                       // 11
};

// vftable 0xAF8B2C, 0x1C bytes
class CAIState_BATTLE : public CAIStateT<AI_STATE_BATTLE>
{
public:
    // CAIState_BATTLE::ctor (0x53DED0)
    explicit CAIState_BATTLE(AI::CTactics* pTactics);

    // vf02 (0x559FB0): the battle timers 3 / 4 / 5, the turn sign, the nearest monsters.
    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2
    // vf03 (0x55A090)
    virtual int Update();                                                       // 3
    // vf04 (0x55A240): out of the squad; 0.
    virtual int Leave();                                                        // 4
    // vf06 (0x55A2E0)
    virtual int OnCSNM02(DWORD dwParam1, DWORD dwParam2);                       // 6
    // ReturnConst_0_5 (0x559000)
    virtual int OnCSNM18(DWORD dwParam1, DWORD dwParam2)                        // 19
    {
        return 0;
    }
    // vf23 (0x55A360)
    virtual int OnCSNM25(DWORD dwParam1, DWORD dwParam2);                       // 23
    // ReturnConst_0_5 (0x559000)
    virtual int OnCSNM29(DWORD dwParam1, DWORD dwParam2)                        // 27
    {
        return 0;
    }
    // vf29 (0x55A320)
    virtual int OnCSNM14(DWORD dwParam1, DWORD dwParam2);                       // 29
    // vf32 (0x55A390)
    virtual int OnCSNM20(DWORD dwParam1, DWORD dwParam2);                       // 32
    // vf44 (0x55A250): the reference tactics kind 2 warps to the target; 2.
    virtual int OnAIEvent40(DWORD dwParam1, DWORD dwParam2);                    // 44
};

// vftable 0xAF8BF4, 0x1C bytes
class CAIState_FLEE : public CAIStateT<AI_STATE_FLEE>
{
public:
    // CAIState_FLEE::ctor (0x53DFB0)
    explicit CAIState_FLEE(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55A450
    virtual int Update();                                                       // 3 0x55A4A0
    // vf04 (0x55A520): no target; 0.
    virtual int Leave();                                                        // 4
};

// vftable 0xAF8CBC (49 slots), 0x20 bytes
class CAIState_HOMING : public CAIStateT<AI_STATE_HOMING>
{
public:
    // CAIState_HOMING::ctor (0x53E090)
    explicit CAIState_HOMING(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55A540
    virtual int Update();                                                       // 3 0x55A690
    // vf48 (0x55A720): the time to walk home is over.
    virtual bool IsHomingTimeOver();                                            // 48

public:
    DWORD           m_dwHomingTime;         // +1C not initialised; the ms to walk home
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
    // ReturnConst_0_6 (0x559C70)
    virtual int Update()                                                        // 3
    {
        return 0;
    }
};

// vftable 0xAF8FDC, 0x1C bytes
class CAIState_FOLLOW : public CAIStateT<AI_STATE_FOLLOW>
{
public:
    // CAIState_FOLLOW::ctor (0x53E410)
    explicit CAIState_FOLLOW(AI::CTactics* pTactics);

    virtual int Enter(DWORD dwParam1, DWORD dwParam2);                          // 2 0x55A930
    virtual int Update();                                                       // 3 0x55A960
    // vf26 (0x55A9D0): not while the owner moves.
    virtual int OnCSNM28(DWORD dwParam1, DWORD dwParam2);                       // 26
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
    GOBJ_PLACE      m_Place;                // +1C the owner's place at Enter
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
    BYTE            m_byPlace;              // +1C not initialised; the place walked to (0 / 1)
    BYTE            m_ab1D[3];              // +1D
    GOBJ_PLACE      m_aPlace[2];            // +20 the owner's place and the tactics +16C
};

C_ASSERT(FIELD_OFFSET(CAIState_PATROL, m_aPlace) == 0x20);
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
    virtual int OnCSNM28(DWORD dwParam1, DWORD dwParam2);                       // 26 0x55AEA0

    // sub_55ADB0 (ID in eax, error in edi): the item of the game ID when nobody owns it; NULL
    // with the error 3 (no item) or 0x1812 (owned).
    static CGObj* FindItem(DWORD dwItemID, WORD* pwError);
    // sub_55ADF0 (state in ebx; item ID, error pushed): the 0xB0C5 pick result (2, 8, the
    // error, the pet, the item) to the pet's owner; nothing for item 0.
    void SendPickResult(DWORD dwItemID, int nError);

public:
    DWORD           m_dwItemID;             // +1C not initialised; the item to pick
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
    DWORD           m_bDeadSkillUsed;       // +1C 0 by Enter, 1 after the dead skill
};

C_ASSERT(sizeof(CAIState_DEAD) == 0x20);

typedef std::vector<CAIState*> AIStateVector;
