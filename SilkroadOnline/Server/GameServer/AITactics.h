#pragma once

#include <winsock2.h>
#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "GameServer/AIState.h"
#include "GameServer/AITimeManager.h"
#include "GameServer/CmdSource.h"
#include "GameServer/GObj.h"                    // GOBJ_PLACE

class CGObj;
class CGObjChar;
class CGameWorld;
class CMsgBlock;
class CSkillData;
struct RefAISkill;
struct RefNestRow;
struct RefTacticsRow;

// AITactics.h: AI::CTactics, the command source of a monster (one per NPC with an AI, made in
// blocks by CGameAI). Init binds it to its owner, its reference tactics (RefTacticsRow) and its
// nest; Start sets up the skills, the actions, the timers and the custom states and enters the
// SPAWN state; Update runs the AI message of the pass or the current state; Reset gives
// everything back.

// 0xC82620: the AI tick (GetTickCount of the AI pass, set by CGameAI::Update and
// CGameAI::Initialize; GameAI.cpp).
extern DWORD g_dwAITick;

// 0xCE1EB0: the region cells the AI scans around a monster (cleared and filled by
// Map_CollectCells for every scan).
extern std::vector<void*> g_vecAICells;

// 0xCE2030: the 36 unit directions in steps of 10 degrees (X, 0, Z) the AI walks around an
// obstacle (GameAI.cpp, filled by AI_InitDirections).
extern float g_afAIDirection[36][3];

// Provided by GS75: CGameWorld::vf29 (0x5EB2E0), the squad size of the monsters of a world.
DWORD GameWorld_GetSquadMax(CGameWorld* pWorld);

namespace AI
{

class __single_inheritance CTactics;
class CSquad;

// ---------------------------------------------------------------------------------------------
// AI::CFactoryObj / AI::CAIMsg (vftables 0xAF9658 / 0xAF9668; AIMsg.cpp), the reference counted
// AI messages of CGameAI's factory (+9C). A message is a type (+10) and a byte stream (+18 read
// position, +1C size, +20 data, 256 bytes) that the handlers read while +12 is set.

class CFactoryObj
{
public:
    // Inlined by AI::CAIMsg::ctor (0x54A730): +04 .. +0C 0.
    CFactoryObj()
        : m_dw04(0), m_nRefCount(0), m_pFactory(NULL)
    {
    }
    // AI::CFactoryObj::scalar_deleting_dtor (0x54A710)
    virtual ~CFactoryObj() {}                                                   // 0
    // vf01 (0x54A6C0): +04 .. +0C 0; 0.
    virtual int Init();                                                         // 1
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
    // AI::CAIMsg::ctor (0x54A730): no type, an empty stream of 256 bytes.
    CAIMsg();
    // AI::CAIMsg::dtor (0x54A7A0, vector deleting 0x5534C0)
    virtual ~CAIMsg();                                                          // 0
    // vf03 (0x54A7F0): the stream is empty and not read; 0.
    virtual int Reset();                                                        // 3

    // sub_53D360 (size in ax, destination in edx, message in esi): wSize bytes of the stream
    // (zeros when the message is not being read; throws (int)0 past the end). Returns what
    // memcpy / memset return.
    void* Read(void* pDest, WORD wSize);

    // Inlined by OnMsg1 .. OnMsg4: a read still open is asserted and closed, then the
    // stream is read from the start.
    void BeginRead()
    {
        if (m_bReading == 1)
        {
            BSAssertFail();
            m_bReading = 0;
            m_nReadPos = m_nSize;
        }
        m_bReading = 1;
        m_nReadPos = 0;
    }
    void EndRead()
    {
        m_bReading = 0;
        m_nReadPos = m_nSize;
    }
    // Inlined by CallForHelp / CallMonstersAround: the value is appended (throws (int)0
    // beyond the capacity).
    template <typename T> void Write(const T& value)
    {
        if (m_nSize + (int)sizeof(T) > (int)m_dwCapacity)
            throw 0;
        *(T*)(m_abData + m_nSize) = value;
        m_nSize += sizeof(T);
    }

public:
    WORD            m_wType;                // +10 the handler (1 .. 4, AI::CTactics::ProcessMsg)
    BYTE            m_bReading;             // +12
    BYTE            m_b13;                  // +13
    DWORD           m_dwCapacity;           // +14 the size of m_abData
    int             m_nReadPos;             // +18
    int             m_nSize;                // +1C
    BYTE            m_abData[0x100];        // +20
};

C_ASSERT(FIELD_OFFSET(CAIMsg, m_wType) == 0x10);
C_ASSERT(FIELD_OFFSET(CAIMsg, m_abData) == 0x20);
C_ASSERT(sizeof(CAIMsg) == 0x120);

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
    // The parameters of slots 4 .. 11 are guesses where AI::CTactics does not call them.
    // Obj::GetField_0x11 (0x561060): the current skill (+44, a CSkillData*).
    virtual DWORD GetCurrentSkill();                                            // 4
    // nullsub_4 (0x9BF500)
    virtual void Slot05();                                                      // 5
    // nullsub_4 (0x9BF500): the summon kinds act for the tactics (sub_540CF0).
    virtual int Slot06(CTactics* pTactics);                                     // 6
    // vf07 (0x561070, slots 7 and 8: 0): the skill to use against the target (*pdwSkill, a
    // CSkillData*), and whether the skill may be used now.
    virtual BYTE ChooseSkill(CTactics* pTactics, CGObjChar* pTarget, DWORD* pdwSkill); // 7
    virtual BYTE CanUseSkill(CTactics* pTactics, CGObjChar* pTarget, DWORD dwSkill);   // 8
    // nullsub_4 (0x9BF500): called with 1 after a move of the dungeon path (sub_542030).
    virtual int Slot09(int nParam);                                             // 9
    // vf10 (0x561080)
    virtual int Slot10(DWORD dwParam);                                          // 10
    // vf11 (0x5615A0): sub_541810.
    virtual int Slot11();                                                       // 11

    // sub_5615F0 (skill in ecx, tactics in edi): a 0x7070 command of every skill of the vector
    // +24 to the tactics.
    void SendSkillCmds(CTactics* pTactics);
    // sub_5616A0 (skill in eax, owner pushed): the dead skill against the last attacker.
    void UseDeadSkill(CGObjChar* pOwner);
    // sub_561890 (AI skill in ecx, skill in edx; Act_5472A0): bit 0 of +4C is set when the
    // skill's +578 is nonzero (it waits for timer 5); returns that.
    bool SetCurrentSkill(const CSkillData* pSkill);

public:
    BYTE            m_ab04[0x44 - 0x04];    // +04
    DWORD           m_dwTarget;             // +44 the current skill (CSkillData*, slot 4);
                                            //     cleared by the tactics; its +78 is a range
                                            //     (sub_540D80)
    DWORD           m_dw48;                 // +48 the range without a target (sub_540D80)
    BYTE            m_b4C;                  // +4C bit 0: waits for timer 5 (sub_542670)
    BYTE            m_ab4D[3];              // +4D
};

C_ASSERT(FIELD_OFFSET(CAISkill, m_dw48) == 0x48);
C_ASSERT(sizeof(CAISkill) == 0x50);

// AI::CAISkill_Basic::ctor and the summon kinds (vftables 0xAF9D24 .. 0xAF9DCC).
class CAISkill_Basic : public CAISkill
{
public:
    CAISkill_Basic();
    BYTE            m_ab50[0x5C - 0x50];
};
class CAISkill_Unique_Summon_A : public CAISkill
{
public:
    CAISkill_Unique_Summon_A();
    BYTE            m_ab50[0x70 - 0x50];
};
class CAISkill_Unique_Summon_B : public CAISkill
{
public:
    CAISkill_Unique_Summon_B();
    BYTE            m_ab50[0x70 - 0x50];
};
class CAISkill_Unique_Summon_C : public CAISkill
{
public:
    CAISkill_Unique_Summon_C();
    BYTE            m_ab50[0x9C - 0x50];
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
    DWORD           m_dw28;                 // +28
    DWORD           m_dw2C;                 // +2C
    DWORD           m_dw30;                 // +30 1 after a monster of it died (kind >= 2)
};

C_ASSERT(FIELD_OFFSET(CNest, m_Place) == 0x10);
C_ASSERT(FIELD_OFFSET(CNest, m_dw30) == 0x30);

// ---------------------------------------------------------------------------------------------
// A target of a tactics (20 bytes; +BC the current one, +D0 the one in reserve). sub_545550 is
// its copy, sub_545580 the swap of two (std::swap).

struct AI_TARGET
{
    DWORD           dwID;                   // +00 the game ID
    DWORD           dw04;                   // +04
    DWORD           dwAggro;                // +08 compared when the reserve may take over
    BYTE            b0C;                    // +0C
    BYTE            bSet;                   // +0D 1 when set by a new target
    WORD            w0E;                    // +0E
    DWORD           dwTime;                 // +10 the AI tick it was set
};

C_ASSERT(sizeof(AI_TARGET) == 0x14);

// ---------------------------------------------------------------------------------------------
// AI::CTactics (vftable 0xAF879C, 26 slots, 0x1D0 bytes; CGameAI makes 50000 of them,
// sub_54D5E0)

class CTactics : public CCmdSource
{
public:
    // The actions (+E8, 16 per tactics, chosen by SetupActions and slots 18 .. 21;
    // AITacticsExtRoutine.cpp) and the scan handlers (+128, 8, set by the constructor;
    // AITacticsHandler.cpp), with two / five DWORD parameters.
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
    // vf18 (0x5471B0; AITacticsExtRoutine.cpp): the actions of a pet (8, 10, 11, 13), else
    // action 8 of a monster; returns IsPet.
    virtual int Slot18();                                                       // 18
    // vf19 (0x547200): the actions 4 and 8 of a COS, with 10 and 13 for a mercenary; returns
    // IsMercenary.
    virtual int Slot19();                                                       // 19
    // vf20 (0x547240): no actions 1, 2, 4, 6, 7, 9, 11; action 8 follows the leader. Returns
    // the empty action.
    virtual PFN_ACTION Slot20();                                                // 20
    // vf21 (0x547280): kind 16 scans the monsters (action 4); other kinds assert (the assert's
    // result). Kind 16 returns 0 (the original leaves the caller's eax).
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
    // vf25 (0x5400C0): the battle range (+160) in BATTLE, three times the BC radius (+158)
    // otherwise.
    virtual float Slot25();                                                     // 25

    // sub_53D860 (in eax): every m_wPosCheckInterval ms the position check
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
    // sub_53FE30 (in esi): the handler of the AI message's type, then the message is
    // released; 1, 0 without a message.
    int ProcessMsg();
    // sub_53FF30 (state in edi, dwParam2 in ebx, tactics in esi, dwParam1 pushed): Leave of the
    // current state, Enter of the new one (IDLE when that fails). Nothing changes while DEAD
    // (NULL). Returns the current state.
    CAIState* ChangeState(int nState, DWORD dwParam1, DWORD dwParam2);

    // AITacticsTarget.cpp: the targets, the squad and the AI messages.
    // sub_53FFE0 (tactics in eax, target ID in ecx, bForce pushed): the target and its squad
    // (bForce for the tactics flags 4 / 0x80); FALSE when the squad refused it (the targets are
    // cleared). ID 0: out of the squad, the targets cleared, TRUE.
    bool SetTarget(DWORD dwTargetID, BYTE bForce);
    // sub_540C50 (in eax, bForce pushed): out of the old squad, into the squad of the current
    // target; TRUE when there is no target or no squad took the tactics.
    BOOL JoinTargetSquad(BYTE bForce);
    // sub_540C40 (in eax): the squad size of the owner's game world (CGameWorld slot 29).
    DWORD GetSquadMax();
    // sub_540CB0 (in edi): out of the squad (+A4 / +A8 cleared); 0.
    int LeaveSquad();
    // sub_540DA0 (ID in eax, tactics in edi): the character of the game ID when it is a valid
    // target, else 0.
    CGObjChar* FindValidTarget(DWORD dwID);
    // sub_540DC0 (character in eax, tactics in edi): the character when it is a valid target,
    // else 0.
    CGObjChar* CheckValidTarget(CGObjChar* pChar);
    // sub_540DE0 (tactics in edi, character in esi): the character when it is alive (life
    // state 1) and the tactics has an owner that is a COS or a cart, or the body mode is not
    // 2 .. 4 and (not 6 / 7 or the tactics flag 0x200); else 0.
    CGObjChar* IsValidTarget(CGObjChar* pChar);
    // sub_545680 (bMode in al, tactics in ecx, ID pushed): the target to attack. Mode 0: the
    // current one. Mode 1: the reserve takes over when the current one is not valid; a valid
    // reserve swaps with the current one when it has more aggro or the current one was set
    // twice the skill value +48 ms ago. Other modes: the ID becomes the target (the current
    // one goes into reserve) when the current one is not valid or is farther away.
    CGObjChar* SelectTarget(BYTE bMode, DWORD dwID);
    // sub_541E00 (tactics in eax, out in ebx, target in edi): the scan range: the home range,
    // grown or shrunk by the level difference to the target; 1.
    BYTE GetScanRange(DWORD* pdwRange, CGObjChar* pTarget);
    // sub_540580 (tactics in esi, target in edi): the up to 10 nearest monsters within the
    // scan range go to m_vec80; TRUE when there are none.
    bool CollectNearMonsters(CGObjChar* pTarget);
    // sub_540860 (range in ecx; tactics, vector pushed): the game IDs of the up to 10 nearest
    // monsters (not "MOB_AUTOMOB") within the range; TRUE when there are none.
    bool CollectNearestMonsters(const DWORD* pdwRange, std::vector<DWORD>* pvecID);
    // sub_5405B0 (__thiscall, ecx unused; tactics, flags, handler, vector, range pushed): the
    // vector holds one 0; the players (flag 1) and the other objects (flags 0x1E) of the
    // cells within the range go to the handler; TRUE when the handler set the first entry.
    bool ScanCells(DWORD dwFlags, BYTE byHandler, std::vector<DWORD>* pvecResult,
                   DWORD* pdwRange);
    // sub_541200 (__stdcall): the monsters within the nest radius (500 without a nest) get
    // the AI message 1 (help against the target), the owner the emotion 12, and timer 11 is
    // due in 3 s. What eax holds: the reference tactics when it does not call (+21 == 2), 0
    // without a message, else the timer's result.
    DWORD_PTR CallForHelp();
    // sub_5415A0 (tactics in eax, block pushed): the monsters of the owner's block (not the
    // owner) and of the block get the AI message 4; the release result of the message, 0
    // without one.
    LONG CallMonstersAround(CMsgBlock* pBlock);
    // sub_540120 / sub_540340 / sub_540430 / sub_540500 (message in eax, tactics pushed): the
    // AI message types 1 (help), 2 (attack for a time), 3 (flee for a time), 4 (gather around).
    int OnMsg1(CAIMsg* pMsg);
    int OnMsg2(CAIMsg* pMsg);
    int OnMsg3(CAIMsg* pMsg);
    int OnMsg4(CAIMsg* pMsg);

    // AITacticsState.cpp: the state, timer and skill helpers.
    // sub_540CF0 (in eax): slot 6 of the AI skill with the tactics.
    int SkillSlot06();
    // sub_541810 (in eax): slot 11 of the AI skill.
    int SkillSlot11();
    // sub_540D00 (bCurrent in al, dwRandom in edx, dwNow in ecx; tactics, ID, interval
    // pushed): CAITimeManager::SetTimer.
    int SetTimer(int nID, UINT nInterval, UINT dwRandom, DWORD dwNow, BYTE bCurrent);
    // sub_540D80 (tactics in eax, out in edx / esi): the skill range +48 twice, the first one
    // the target's +78 when the skill has a target; 1.
    BYTE GetSkillRanges(DWORD* pdwRange, DWORD* pdwDefault);
    // sub_542670 (in esi): while bit 0 of the skill flags is set, 0 until timer 5 is due (then
    // it is reset and the bit flipped); 1 otherwise.
    BYTE CheckSkillWait();
    // sub_540D20 (in eax): 1 when the tactics went to PENDING.
    BYTE CheckPending();
    // sub_540E60 (in esi): the owner's place check of its region (TRUE without a region).
    bool CheckPosition();
    // sub_541DC0 (target in ecx, tactics in edi, skill in esi): the battle range becomes the
    // target's BC radius + the owner's + the skill range; 0 without one of them.
    BYTE SetSkillBattleRange(CGObjChar* pTarget, const CSkillData* pSkill);
    // sub_541D70 (in esi): the HP grade of the owner (0 .. 4).
    int GetHPGrade();

    // AITacticsMove.cpp: the moves.
    // sub_540EE0 (direction in ebx, tactics in esi): the 0x7023 turn command (the angle of the
    // direction as 0 .. 65535).
    BOOL SendTurnCmd(const float* pvDir);
    // sub_540F70 (direction in eax, tactics in esi, distance pushed): the 0x7021 move command
    // to the place fDist along the direction.
    BOOL SendMoveCmd(const float* pvDir, float fDist);
    // sub_541110 (tactics in eax; the place by value): the 0x7022 warp command; refused (and
    // logged) from the field into a dungeon.
    BYTE SendWarpCmd(GOBJ_PLACE place);
    // sub_5411A0 (tactics in edi): the 0x7070 skill command (skill, 1, target game ID).
    BOOL SendSkillCmd(DWORD dwSkillID, DWORD dwTarget);
    // sub_541820 (tactics in esi, ecx unused): action 10 with the address of the parameter (a
    // float distance; the pet / mercenary action reads it); the 0x704F command (2 or 3) when
    // the owner's run mode (+155) differs from its result; 0.
    int UpdateRunMode(float fParam);
    // sub_541730 (tactics in eax): a move of a monster that can run, by more than 0.01: the
    // place is kept (+19C, and +184 when it stands) and the move command goes out; 0.
    int MoveTo(float* pvDir, float fDist);
    // sub_541890 (direction in edi, place in esi; tactics, tries pushed): the first free step
    // from the place, turning by 30 degrees (m_nTurnSign) after each blocked one; the
    // direction is the last one tried. 1 after more than *pbTries blocked steps, else 0.
    int FindFreeStep(float* pvDir, const GOBJ_PLACE* pPlace, const BYTE* pbTries);
    // sub_541AA0 (tactics in eax, direction in ebx; place, distance pushed): 2 while the owner
    // moves, else FindDetour.
    int CheckDetour(float* pvDir, const GOBJ_PLACE* pPlace, float* pfDist);
    // sub_541AE0 (direction in ebx, place in esi; tactics, distance pushed): when the step is
    // blocked, the first free one of the 36 directions after the direction's (distance 15 ..
    // 20; it becomes 20); 1 when all are blocked.
    int FindDetour(float* pvDir, const GOBJ_PLACE* pPlace, float* pfDist);
    // sub_541ED0 (tactics in eax, place in edx): TRUE when the place lies ahead of the owner
    // (the X / Z dot product of the offsets to it and to the place +19C is above 0).
    bool IsAhead(const GOBJ_PLACE* pPlace);
    // sub_541F60 (tactics in eax, place in edx): TRUE when the place is less than 5 away.
    bool IsNear(const GOBJ_PLACE* pPlace);
    // sub_545860 (direction in ebx; tactics, distance pushed): a random wander direction (45 ..
    // 135 degrees off the owner's, towards the leader +14C) and distance (45 .. 125); reversed
    // when blocked. FALSE when the owner cannot move.
    BYTE GetWanderDirection(float* pvDir, float* pfDist);
    // sub_545C50 (tactics in eax, place in ecx): +16C becomes a random place between the home
    // and the place; the navigation result of the move there.
    DWORD SetHomingPlace(const GOBJ_PLACE* pPlace);
    // sub_545E50 (tactics in ebx, distance pushed): TRUE when the distance is within the
    // pursuit range of the reference tactics (+7C), less what the home is out of reach.
    bool IsInPursuitRange(float fDist);
    // sub_545F70 (place in eax, tactics in ecx): TRUE when the place is within the home radius
    // (x 1.5 for the tactics kind +80 == 1).
    bool IsInHomeRadius(const GOBJ_PLACE* pPlace);
    // sub_542030 (dest in ecx, place in ebx; tactics pushed): a move towards the destination
    // through the portals of the dungeon blocks (pDest becomes the portal point); 0 when the
    // move went out, 1 on a failure (asserted, mostly logged).
    int MoveInDungeon(GOBJ_PLACE* pDest, GOBJ_PLACE* pPlace);

    // AITacticsExtRoutine.cpp: the actions (+E8).
    int Act_5472A0(DWORD dwParam1, DWORD dwParam2);
    int Act_5473C0(DWORD dwParam1, DWORD dwParam2);
    int Act_547570(DWORD dwParam1, DWORD dwParam2);
    int Act_547860(DWORD dwParam1, DWORD dwParam2);
    int Act_5478F0(DWORD dwParam1, DWORD dwParam2);
    int Act_547AD0(DWORD dwParam1, DWORD dwParam2);
    int Act_547C70(DWORD dwParam1, DWORD dwParam2);
    int Act_547F40(DWORD dwParam1, DWORD dwParam2);
    int Act_548090(DWORD dwParam1, DWORD dwParam2);
    int Act_548120(DWORD dwParam1, DWORD dwParam2);
    int Act_5481A0(DWORD dwParam1, DWORD dwParam2);
    int Act_548270(DWORD dwParam1, DWORD dwParam2);
    int Act_548340(DWORD dwParam1, DWORD dwParam2);
    int Act_5483C0(DWORD dwParam1, DWORD dwParam2);
    int Act_5484B0(DWORD dwParam1, DWORD dwParam2);
    int Act_5485B0(DWORD dwParam1, DWORD dwParam2);
    int Act_5487B0(DWORD dwParam1, DWORD dwParam2);
    int Act_5488B0(DWORD dwParam1, DWORD dwParam2);
    int Act_548950(DWORD dwParam1, DWORD dwParam2);
    int Act_5489B0(DWORD dwParam1, DWORD dwParam2);
    int Act_548A30(DWORD dwParam1, DWORD dwParam2);
    int Act_548BE0(DWORD dwParam1, DWORD dwParam2);
    int Act_549040(DWORD dwParam1, DWORD dwParam2);
    int Act_549460(DWORD dwParam1, DWORD dwParam2);
    int Act_5496C0(DWORD dwParam1, DWORD dwParam2);
    int Act_549970(DWORD dwParam1, DWORD dwParam2);
    int Act_549AC0(DWORD dwParam1, DWORD dwParam2);
    int Act_549F80(DWORD dwParam1, DWORD dwParam2);
    int Act_54A440(DWORD dwParam1, DWORD dwParam2);
    int Act_54A570(DWORD dwParam1, DWORD dwParam2);
    // AITacticsHandler.cpp: the scan handlers (+128; flags, result vector, object, range,
    // best distance).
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
    std::vector<DWORD> m_vec80;             // +80 the game IDs of the nearest monsters
    CAIState*       m_pCurState;            // +90
    DWORD           m_bStarted;             // +94 Start .. Reset
    CAIMsg*         m_pMsg;                 // +98
    CAISkill*       m_pSkill;               // +9C
    CAISkill*       m_pSavedSkill;          // +A0 the basic skill while a summon skill runs
    CSquad*         m_pSquad;               // +A4
    DWORD           m_dwSquadSlot;          // +A8
    BYTE            m_bAC;                  // +AC
    BYTE            m_abAD[3];              // +AD
    DWORD           m_dwB0;                 // +B0
    DWORD           m_dwB4;                 // +B4
    DWORD           m_dwB8;                 // +B8
    union
    {
        DWORD       m_adwSquadData[10];     // +BC cleared as DWORDs
        AI_TARGET   m_aTarget[2];           // +BC the current target, +D0 the reserve
    };
    DWORD           m_dwE4;                 // +E4 -1 after Start
    PFN_ACTION      m_apfnAction[16];       // +E8
    PFN_HANDLER     m_apfnHandler[8];       // +128
    BYTE            m_b148;                 // +148
    BYTE            m_ab149[3];             // +149
    DWORD           m_dw14C;                // +14C the game ID of a leader (wander, pending)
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
C_ASSERT(FIELD_OFFSET(CTactics, m_aTarget[1]) == 0xD0);
C_ASSERT(FIELD_OFFSET(CTactics, m_dwE4) == 0xE4);
C_ASSERT(FIELD_OFFSET(CTactics, m_apfnAction) == 0xE8);
C_ASSERT(FIELD_OFFSET(CTactics, m_apfnHandler) == 0x128);
C_ASSERT(FIELD_OFFSET(CTactics, m_wPosCheckInterval) == 0x150);
C_ASSERT(FIELD_OFFSET(CTactics, m_Place16C) == 0x16C);
C_ASSERT(FIELD_OFFSET(CTactics, m_fHomeRadius) == 0x1CC);
C_ASSERT(sizeof(CTactics) == 0x1D0);

} // namespace AI
