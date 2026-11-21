#pragma once

#include <winsock2.h>
#include <windows.h>
#include <deque>
#include <list>

class CGObjChar;
class CSkillData;
class CSkillAction;

// SkillGlobal.cpp (skill\SkillGlobal.cpp): the skill system's globals and its start (sub_5893E0:
// the parameters of every reference skill, the level chains, the basic attacks of the weapons,
// the IDs of the skill actions), the action handler table (SkillActionHandler) and the kind
// tests of a skill's parameters.

// ---------------------------------------------------------------------------------------------
// The parameters of a skill. CSkillData is the _RefSkill row (RefRecords.h, 0x230 bytes; Param1
// at +0x168 is the action kind, Param2 .. Param50 the coded parameters) followed by the pointers
// sub_587630 sets: for every known code the pointer to its values (the DWORD after the code) at
// a fixed offset, NULL when the skill has no such parameter.

enum
{
    SKILLDATA_PARAM_FIRST   = 0x16C,    // Param2
    SKILLDATA_PTR_FIRST     = 0x230,    // the parsed pointers (0x37C bytes cleared)
    SKILLDATA_PTR_SIZE      = 0x37C,
    SKILLDATA_PREV_LEVEL    = 0x59C,    // the skill of the group one level lower
    SKILLDATA_NEXT_LEVEL    = 0x5A0,    // the skill of the group one level higher
    SKILLDATA_CHAIN         = 0x5A4,    // the skill of Basic_ChainCode
    SKILLDATA_CHAINED_FROM  = 0x5A8,    // the skill whose Basic_ChainCode this one is
};

inline const DWORD* SkillData_Ptr(const CSkillData* pSkill, int nOffset)
{
    return *(const DWORD* const*)((const BYTE*)pSkill + nOffset);
}

// The kinds of a parsed code (the table of sub_587630).
enum
{
    SKILLPARAM_PTR      = 0,    // the pointer to the values
    SKILLPARAM_FLAGS    = 1,    // the pointer; a first value 4 / 8 / 12 gets bits 1 | 2, a first
                                // value 1 / 2 / 3 bits 4 | 8
};

// sub_587630 (skill in esi): parses Param2 .. Param50 of the skill into the pointers +0x230 ..
// +0x5AB (0x16C on, at most 50 DWORDs; 0xC63F60 / 0xC826BC hold the count and the position).
// eax: the last position, the position of 'ssou' (the parse ends there) or BSAssertFail's result
// when the five 'reqi' / 'setv' slots are taken.
INT_PTR SkillData_ParseParams(CSkillData* pSkill);

extern DWORD g_nSkillParamCount;            // 0xC63F60 (1 statically)
extern const DWORD* g_pSkillParamPos;       // 0xC826BC

// sub_589D20 (skill in eax): TRUE for a skill that hurts its target (any of the damage or
// state-effect parameters) and has no 'abnb'.
BOOL SkillData_589D20(const CSkillData* pSkill);
// sub_589EE0 (skill in eax): TRUE with one of the pointers +0x248, +0x400, +0x234, +0x238.
BOOL SkillData_589EE0(const CSkillData* pSkill);
// sub_589F10 (skill in eax): TRUE for a skill with a state-effect parameter (the list of
// sub_589D20 without its first entries) and without +0x230.
BOOL SkillData_589F10(const CSkillData* pSkill);

// ---------------------------------------------------------------------------------------------
// The actions of a skill (Param1, +0x168): the handler of the kind gets the event of the action
// (ebx), the character (esi) and the action (edi).

typedef int (__cdecl* SKILL_ACTION_HANDLER)(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                            int nZero);

// 0xC63C7C: kinds 0, 1, 3 and 4 have a handler.
extern SKILL_ACTION_HANDLER g_apfnSkillActionHandler[7];
// 0xC826B8: the kind of the last action handled.
extern DWORD g_dwSkillActionKind;

// SkillActionHandler (0x589B50; event in ebx, action in edi, character in esi): 1 without an
// action; the result of the kind's handler; 2 (a player is disconnected) for kind 4 without an
// event ("Macro Detected!") and for a kind without a handler ("ActionList empty!").
int SkillActionHandler(int nEvent, CGObjChar* pChar, CSkillAction* pAction);

// sub_589C60 (character in esi): TRUE for a mercenary, the siege objects 1, 4 (slot 243) and 3
// (slot 245) and a monster. Only the first test checks the pointer.
int GObjChar_589C60(CGObjChar* pChar);
// sub_589CC0 (character in esi): sub_589C60 with "alive (life state 1) siege object 1" first.
int GObjChar_589CC0(CGObjChar* pChar);

// sub_5874D0 (target in esi): the damage factor of the monster's kind (slot 192: 0 normal 1.0,
// 1 1.3, else logged 1.0; kept in 0.1 .. 10) for its class (slot 75: 4 .. 6 x1.5, 7 x1.8, 2
// and unknown classes 1.0).
float GObjChar_GetMonsterClassFactor(CGObjChar* pTarget);

// ---------------------------------------------------------------------------------------------
// The start of the skill system

// The basic attack of a weapon kind (0xC82638, 32 entries cleared by sub_5893E0): 1 punch, 2 / 3
// Chinese sword and blade, 4 / 5 spear and glaive, 6 bow, 7 European sword, 8 two-handed sword,
// 9 axe, 10 warlock wand, 11 staff, 12 crossbow, 13 dagger, 14 harp, 15 cleric wand.
extern DWORD g_adwBasicAttackSkillID[32];
extern DWORD g_dwChFortressWeaponSkillID;   // 0xC8262C SKILL_CH_FORTRESSWEAPON
extern DWORD g_dwEuFortressWeaponSkillID;   // 0xC82630 SKILL_EU_FORTRESSWEAPON
extern DWORD g_dwAutoMobRefObjID;           // 0xC82628 MOB_AUTOMOB
// 0xCE266C: the skills SKILL_OP_HARMONY_A_01 (sub_589390).
extern std::list<CSkillData*> g_listHarmonySkill;

// The IDs of the skill actions (0xCE2650; dynamic initializer sub_587310, atexit sub_587390):
// the free IDs from dwNextID on, grown by dwGrowCount when they run low (sub_5A9420).
struct SKILL_ACTION_ID_POOL
{
    DWORD               dwGrowCount;        // +00 5000, 50000 after sub_5893E0
    DWORD               dwNextID;           // +04 1
    std::deque<DWORD>   deqFree;            // +08

    SKILL_ACTION_ID_POOL()
    {
        dwNextID = 1;
        dwGrowCount = 5000;
    }
};

extern SKILL_ACTION_ID_POOL g_SkillActionIDPool;

// sub_5873E0 (count in edi): the next nCount IDs (0 skipped) become free; eax: the new next ID.
DWORD SkillActionIDPool_Grow(DWORD nCount);
// sub_589390 (__cdecl): a SKILL_OP_HARMONY_A_01 skill goes into g_listHarmonySkill.
void SkillData_RegisterHarmony(CSkillData* pSkill);
// sub_5893E0 (InitializeGame): the parameters of every skill (Action_CastingTime +=
// Action_PreparingTime, ReqCast_Weapon1/2 asserted), the level and chain links, the basic
// attacks, 500000 action IDs and MOB_AUTOMOB.
void SkillSystem_Initialize();

// ---------------------------------------------------------------------------------------------
// Provided by GS61

// CheckSkillPreEngageCondition_2_wrap (0x58D8D0; action in eax): CheckSkillPreEngageCondition_2
// of the action's target block (+0x14) and skill (+0x18 -> +8).
WORD CheckSkillPreEngageCondition_2_wrap(CSkillAction* pAction, CGObjChar* pChar, int nKind);
// EngageSkill (0x593540; character in eax, action in edi).
void EngageSkill(CGObjChar* pChar, CSkillAction* pAction);
