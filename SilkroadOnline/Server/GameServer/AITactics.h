#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "GameServer/AIState.h"
#include "GameServer/AITimeManager.h"
#include "GameServer/CmdSource.h"
#include "GameServer/GObj.h"                    // GOBJ_PLACE

class CGObjChar;
class CSkillData;
struct RefAISkill;
struct RefNestRow;
struct RefTacticsRow;

// AITactics.h: AI::CTactics, the command source of a monster (one per NPC with an AI, made in
// blocks by CGameAI). Init binds it to its owner, its reference tactics (RefTacticsRow) and its
// nest; Start sets up the skills, the actions, the timers and the custom states and enters the
// SPAWN state; Update runs the AI message of the pass or the current state; Reset gives
// everything back.

// 0xC82620: the AI tick (GetTickCount of the AI pass, set by CGameAI's update and
// GameAI_Initialize). Provided by GS50.
extern DWORD g_dwAITick;

namespace AI
{

class __single_inheritance CTactics;

// ---------------------------------------------------------------------------------------------
// Provided by GS50: AI::CFactoryObj / AI::CAIMsg (vftables 0xAF9658 / 0xAF9668), the reference
// counted AI messages of the factory 0x54CB30. A message is a type (+10) and a byte stream
// (+18 read position, +1C size, +20 data) that the handlers read while +12 is set.

class CFactoryObj
{
public:
    // AI::CFactoryObj::scalar_deleting_dtor (0x54A710)
    virtual ~CFactoryObj();                                                     // 0
    // vf01 (0x54A6C0): +04 .. +0C 0.
    virtual void Init();                                                        // 1
    // vf02 (0x54A6D0): one reference less (asserts at 0); the last one gives the object back
    // to its factory. The references left.
    virtual LONG Release();                                                     // 2

public:
    DWORD           m_dw04;                 // +04
    LONG            m_nRefCount;            // +08
    void*           m_pFactory;             // +0C
};

class CAIMsg : public CFactoryObj
{
public:
    // vf03 (0x54A7F0): the stream is empty and not read.
    virtual void Reset();                                                       // 3

    // sub_53D360 (size in ax, destination in edx, message in esi): wSize bytes of the stream
    // (zeros when the message is not being read; throws (int)0 past the end). Returns what
    // memcpy / memset return.
    void* Read(void* pDest, WORD wSize);

public:
    WORD            m_wType;                // +10 the handler (1 .. 4, AI::CTactics::ProcessMsg)
    BYTE            m_bReading;             // +12
    BYTE            m_b13;                  // +13
    DWORD           m_dw14;                 // +14
    int             m_nReadPos;             // +18
    int             m_nSize;                // +1C
    BYTE            m_abData[1];            // +20 (the size is the factory's)
};

C_ASSERT(FIELD_OFFSET(CAIMsg, m_wType) == 0x10);
C_ASSERT(FIELD_OFFSET(CAIMsg, m_abData) == 0x20);

// ---------------------------------------------------------------------------------------------
// Provided by GS54: AI::CAISkill (vftable 0xAF9CF0) and its kinds, the skills a tactics uses.

class CAISkill
{
public:
    // vf00 (0x561320)
    virtual ~CAISkill();                                                        // 0
    // vf01 (0x561400; Basic 0x5619C0): forgets the skills.
    virtual void Reset();                                                       // 1
    virtual int Slot02();                                                       // 2
    // vf03 (0x5614D0): a skill of the owner with its _RefAISkill row (NULL without one).
    virtual void AddSkill(const CSkillData* pSkill, const RefAISkill* pAISkill); // 3

    // sub_5615F0 (skill in ecx, tactics in edi): a 0x7070 command of every skill of the vector
    // +24 to the tactics.
    void SendSkillCmds(CTactics* pTactics);
    // sub_5616A0 (skill in eax, owner pushed): the dead skill against the last attacker.
    void UseDeadSkill(CGObjChar* pOwner);

public:
    BYTE            m_ab04[0x44 - 0x04];    // +04
    DWORD           m_dwTarget;             // +44 cleared by the tactics
};

// AI::CAISkill_Basic::ctor and the summon kinds (vftables 0xAF9D24 .. 0xAF9DCC).
class CAISkill_Basic : public CAISkill
{
public:
    CAISkill_Basic();
    BYTE            m_ab48[0x5C - 0x48];
};
class CAISkill_Unique_Summon_A : public CAISkill
{
public:
    CAISkill_Unique_Summon_A();
    BYTE            m_ab48[0x70 - 0x48];
};
class CAISkill_Unique_Summon_B : public CAISkill
{
public:
    CAISkill_Unique_Summon_B();
    BYTE            m_ab48[0x70 - 0x48];
};
class CAISkill_Unique_Summon_C : public CAISkill
{
public:
    CAISkill_Unique_Summon_C();
    BYTE            m_ab48[0x9C - 0x48];
};

C_ASSERT(sizeof(CAISkill_Basic) == 0x5C);
C_ASSERT(sizeof(CAISkill_Unique_Summon_A) == 0x70);
C_ASSERT(sizeof(CAISkill_Unique_Summon_C) == 0x9C);

// ---------------------------------------------------------------------------------------------
// Provided by GS54: AI::CNest (vftable 0xAF9C3C), the nest a monster was spawned from.

class CNest
{
public:
    virtual ~CNest();                                                           // 0
    virtual BYTE Slot01(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3);        // 1
    virtual BOOL Slot02();                                                      // 2
    virtual BOOL Slot03();                                                      // 3
    // vf04 (0x560D00): the monster with the tactics ID left the nest.
    virtual BYTE OnLeave(CGObjChar* pOwner, DWORD dwTacticsID);                 // 4

public:
    DWORD           m_dw04;                 // +04
    RefNestRow*     m_pRef;                 // +08
    DWORD           m_dw0C;                 // +0C
    GOBJ_PLACE      m_Place;                // +10
};

C_ASSERT(FIELD_OFFSET(CNest, m_Place) == 0x10);

// ---------------------------------------------------------------------------------------------
// AI::CTactics (vftable 0xAF879C, 26 slots, 0x1D0 bytes; CGameAI makes 50000 of them,
// sub_54D5E0)

class CTactics : public CCmdSource
{
public:
    // The actions (+E8, 16 per tactics, chosen by SetupActions and slots 18 .. 21) and the
    // handlers (+128, 8, set by the constructor). They are members of GS50 (0x546330 ..
    // 0x54A570) with two / five DWORD parameters.
    typedef int (CTactics::*PFN_ACTION)(DWORD dwParam1, DWORD dwParam2);
    typedef int (CTactics::*PFN_HANDLER)(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3,
                                         DWORD dwParam4, DWORD dwParam5);

    // AI::CTactics::ctor (0x53EA60): the timers, the basic skill, the 16 states and the
    // handlers.
    CTactics();
    // AI::CTactics::dtor (0x53F130, deleting 0x54E640): Reset, then the states and the skills.
    virtual ~CTactics();                                                        // 0

    // nullsub_4 (0x9BF500)
    virtual void Slot03() {}                                                    // 3
    // vf05 (0x53FD70): a command message of CGameAI's pool with the opcode.
    virtual CMsg* AllocCmdMsg(WORD wOpcode);                                    // 5
    // vf06 (0x53FDA0): the message back to CGameAI's pool (what the pool leaves in eax).
    virtual LONG ReleaseCmdMsg(CMsg* pMsg);                                     // 6
    // vf07 (0x53FDD0): to the current state (asserts and answers 1 without one).
    virtual int OnEvent(int nEvent, DWORD dwParam1, DWORD dwParam2);            // 7
    // vf08 (0x53F3B0): Reset (slot 13), then CGameAI deletes the tactics after the pass.
    // Returns the delete reservation's result (only al is defined in the original).
    virtual DWORD_PTR Destroy();                                                // 8
    // vf09 (0x53D840): the tactics ID (slot 23).
    virtual DWORD Slot09();                                                     // 9
    // ReturnConst_1_3 (0x5ECFD0)
    virtual BOOL Register()                                                     // 10
    {
        return TRUE;
    }

    // vf12 (0x53F2A0): binds the owner (not a player), the reference tactics, the nest (its
    // place, else pPlace, is the home) and the home radius; 0 (and the tactics is deleted)
    // for a player or without a reference.
    virtual BYTE Init(CGObjChar* pOwner, RefTacticsRow* pRef, CNest* pNest,
                      const GOBJ_PLACE* pPlace, float fRadius);                 // 12
    // vf13 (0x53F3E0): the queued commands, the message and the summon skill go; with an owner
    // the nest, the custom states, the squad and the timers are released. Returns what the
    // original leaves in eax: 0 with an owner, else the restored basic skill, else the result
    // of the message's release, else 0 (the command queue's).
    virtual INT_PTR Reset();                                                    // 13
    // vf14 (0x53FEA0): the pass of the tactics; always 1.
    virtual BYTE Update();                                                      // 14
    // vf15 (0x53F4D0): the skills, the custom states, the actions and the timers are set up
    // and the SPAWN state is entered. Returns the current state (as eax), the result of the
    // assert without a reference.
    virtual int Start();                                                        // 15
    // vf16 (0x53FB90): SetupSkills.
    virtual RefTacticsRow* InitSkills();                                        // 16
    // vf17 (0x53FC00): the actions of the reference tactics and of the owner's region; returns
    // the owner (left in eax by the region test).
    virtual CGObjChar* SetupActions();                                          // 17
    // Provided by GS50: vf18 (0x5471B0), vf19 (0x547200), vf20 (0x547240), vf21 (0x547280),
    // more actions.
    virtual int Slot18();                                                       // 18
    virtual int Slot19();                                                       // 19
    virtual PFN_ACTION Slot20();                                                // 20
    virtual BOOL Slot21(DWORD dwParam1, DWORD dwParam2);                        // 21
    // vf22 (0x53D850): the tactics ID; returns it.
    virtual DWORD SetID(DWORD dwID);                                            // 22
    // Obj::GetField_0xA (0x823DB0, identical code folded)
    virtual DWORD GetID()                                                       // 23
    {
        return m_dwID;
    }
    // vf24 (0x53FE00): the AI message of the next pass (one reference more; the previous one
    // released). NULL changes nothing. No result: the original leaves the previous message's
    // release result in eax when there was one, otherwise the caller's eax.
    virtual void SetMsg(CAIMsg* pMsg);                                          // 24
    // Provided by GS49: vf25 (0x5400C0), the battle range (+160) in BATTLE, three times the
    // range +158 otherwise.
    virtual float Slot25();                                                     // 25

    // sub_53D860 (in eax): every m_wPosCheckInterval ms the position check of GS49
    // (sub_540E60); -1 between two checks, else 1 when the check gives 1, 0 otherwise.
    int CheckPositionTimer();
    // sub_53F780 (__stdcall): the summon skill of the summoning tactics, the skills of the
    // owner's reference object and of _RefObjCharExtraSkill, the ranges. Returns m_pRef.
    RefTacticsRow* SetupSkills();
    // sub_53FA70 (skill in edi, tactics in esi): a skill the owner's type / class may use goes
    // to the AI skill (the ranges grow with it).
    void AddSkill(const CSkillData* pSkill);
    // sub_53FB20 (in eax): out of the squad, the squad data cleared; 0.
    int ResetSquad();
    // sub_53FBA0 (in eax): the target of the AI skill cleared; returns the AI skill.
    CAISkill* ClearSkillTarget();
    // sub_53FBC0 (in eax; CAIState_SPAWN::Enter): the skill commands of the AI skill. No
    // result: the original leaves the tactics or CAISkill::SendSkillCmds' eax (callers ignore
    // it).
    void SendSkillCmds();
    // sub_53FBE0 (CAIState_DEAD::Update): the dead skill of the AI skill. No result: the
    // original leaves the AI skill or CAISkill::UseDeadSkill's eax (callers ignore it).
    void UseDeadSkill();
    // sub_53FD40 (in esi): the nest is told that the monster left (the ID by slot 9); no nest
    // any more. Returns the nest's answer, 0 without a nest.
    BYTE ReleaseNest();
    // sub_53FE30 (in esi): the handler of the AI message's type (GS49), then the message is
    // released; 1, 0 without a message.
    int ProcessMsg();
    // sub_53FF30 (state in edi, dwParam2 in ebx, tactics in esi, dwParam1 pushed): Leave of the
    // current state, Enter of the new one (IDLE when that fails). Nothing changes while DEAD
    // (NULL). Returns the current state.
    CAIState* ChangeState(int nState, DWORD dwParam1, DWORD dwParam2);

    // Provided by GS49.
    // sub_540C40 (in eax): the squad size of the owner (slot 29 of its +98 object).
    DWORD GetSquadMax();
    // sub_540CB0 (in edi): out of the squad (+A4 / +A8 cleared); 0.
    int LeaveSquad();
    // sub_540D20 (in eax): 1 when the tactics went to PENDING.
    BYTE CheckPending();
    // sub_540E60 (in esi): the owner's place check of its region.
    bool CheckPosition();
    // sub_540120 / sub_540340 / sub_540430 / sub_540500 (message in eax, tactics pushed): the
    // AI message types 1 .. 4.
    int OnMsg1(CAIMsg* pMsg);
    int OnMsg2(CAIMsg* pMsg);
    int OnMsg3(CAIMsg* pMsg);
    int OnMsg4(CAIMsg* pMsg);

    // Provided by GS50: the actions (+E8) and handlers (+128).
    int Act_5472A0(DWORD dwParam1, DWORD dwParam2);
    int Act_5473C0(DWORD dwParam1, DWORD dwParam2);
    int Act_547570(DWORD dwParam1, DWORD dwParam2);
    int Act_547860(DWORD dwParam1, DWORD dwParam2);
    int Act_5478F0(DWORD dwParam1, DWORD dwParam2);
    int Act_547AD0(DWORD dwParam1, DWORD dwParam2);
    int Act_548090(DWORD dwParam1, DWORD dwParam2);
    int Act_548120(DWORD dwParam1, DWORD dwParam2);
    int Act_5481A0(DWORD dwParam1, DWORD dwParam2);
    int Act_548270(DWORD dwParam1, DWORD dwParam2);
    int Act_548340(DWORD dwParam1, DWORD dwParam2);
    int Act_5483C0(DWORD dwParam1, DWORD dwParam2);
    int Act_5484B0(DWORD dwParam1, DWORD dwParam2);
    int Act_5485B0(DWORD dwParam1, DWORD dwParam2);
    int Act_548950(DWORD dwParam1, DWORD dwParam2);
    int Act_5489B0(DWORD dwParam1, DWORD dwParam2);
    int Act_548BE0(DWORD dwParam1, DWORD dwParam2);
    int Act_549460(DWORD dwParam1, DWORD dwParam2);
    int Act_5496C0(DWORD dwParam1, DWORD dwParam2);
    int Act_549970(DWORD dwParam1, DWORD dwParam2);
    int Act_549AC0(DWORD dwParam1, DWORD dwParam2);
    int Act_54A440(DWORD dwParam1, DWORD dwParam2);
    int Act_54A570(DWORD dwParam1, DWORD dwParam2);
    int Handler_546330(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3, DWORD dwParam4,
                       DWORD dwParam5);
    int Handler_546460(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3, DWORD dwParam4,
                       DWORD dwParam5);
    int Handler_5464E0(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3, DWORD dwParam4,
                       DWORD dwParam5);
    int Handler_546790(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3, DWORD dwParam4,
                       DWORD dwParam5);
    int Handler_546A30(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3, DWORD dwParam4,
                       DWORD dwParam5);
    int Handler_546CA0(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3, DWORD dwParam4,
                       DWORD dwParam5);
    int Handler_546E60(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3, DWORD dwParam4,
                       DWORD dwParam5);
    int Handler_547070(DWORD dwParam1, DWORD dwParam2, DWORD dwParam3, DWORD dwParam4,
                       DWORD dwParam5);
    // ReturnConst_0_5 (0x559000, the code of CAIState slots 9 / 10): no action.
    int Act_None(DWORD dwParam1, DWORD dwParam2)
    {
        return 0;
    }

public:
    WORD            m_wMaxSkillRange;       // +24 the largest range of the skills
    WORD            m_w26;                  // +26
    DWORD           m_dwID;                 // +28 the tactics ID (CGameAI's key)
    RefTacticsRow*  m_pRef;                 // +2C
    CNest*          m_pNest;                // +30
    CAITimeManager  m_TimeManager;          // +34
    AIStateVector   m_vecState;             // +60 by state ID
    AIStateVector   m_vecSavedState;        // +70 the states the custom states replaced
    std::vector<DWORD> m_vec80;             // +80 only freed here
    CAIState*       m_pCurState;            // +90
    DWORD           m_bStarted;             // +94 Start .. Reset
    CAIMsg*         m_pMsg;                 // +98
    CAISkill*       m_pSkill;               // +9C
    CAISkill*       m_pSavedSkill;          // +A0 the basic skill while a summon skill runs
    void*           m_pSquad;               // +A4 AI::CSquad (GS49)
    DWORD           m_dwSquadSlot;          // +A8
    BYTE            m_bAC;                  // +AC
    BYTE            m_abAD[3];              // +AD
    DWORD           m_dwB0;                 // +B0
    DWORD           m_dwB4;                 // +B4
    DWORD           m_dwB8;                 // +B8
    DWORD           m_adwSquadData[10];     // +BC +BC the squad target ID (GS49)
    DWORD           m_dwE4;                 // +E4 -1 after Start
    PFN_ACTION      m_apfnAction[16];       // +E8
    PFN_HANDLER     m_apfnHandler[8];       // +128
    BYTE            m_b148;                 // +148
    BYTE            m_ab149[3];             // +149
    DWORD           m_dw14C;                // +14C
    WORD            m_wPosCheckInterval;    // +150 1000 .. 1999 ms
    WORD            m_w152;                 // +152
    DWORD           m_dwPosCheckTime;       // +154
    float           m_fBCRadius;            // +158 the owner's BC radius
    float           m_fHomeRange;           // +15C BC radius + reference +14
    float           m_fBattleRange;         // +160 BC radius + parameter 33, the skill ranges
    int             m_nTurnSign;            // +164 1 or -1
    BYTE            m_b168;                 // +168
    BYTE            m_ab169[3];             // +169
    GOBJ_PLACE      m_Place16C;             // +16C
    GOBJ_PLACE      m_SpawnPlace;           // +184 the owner's place at Start
    GOBJ_PLACE      m_Place19C;             // +19C the same
    GOBJ_PLACE      m_HomePlace;            // +1B4 the nest's place or the place of Init
    float           m_fHomeRadius;          // +1CC
};

C_ASSERT(sizeof(CTactics::PFN_ACTION) == 4);
C_ASSERT(FIELD_OFFSET(CTactics, m_TimeManager) == 0x34);
C_ASSERT(FIELD_OFFSET(CTactics, m_vecState) == 0x60);
C_ASSERT(FIELD_OFFSET(CTactics, m_pCurState) == 0x90);
C_ASSERT(FIELD_OFFSET(CTactics, m_adwSquadData) == 0xBC);
C_ASSERT(FIELD_OFFSET(CTactics, m_apfnAction) == 0xE8);
C_ASSERT(FIELD_OFFSET(CTactics, m_apfnHandler) == 0x128);
C_ASSERT(FIELD_OFFSET(CTactics, m_wPosCheckInterval) == 0x150);
C_ASSERT(FIELD_OFFSET(CTactics, m_Place16C) == 0x16C);
C_ASSERT(FIELD_OFFSET(CTactics, m_fHomeRadius) == 0x1CC);
C_ASSERT(sizeof(CTactics) == 0x1D0);

} // namespace AI
