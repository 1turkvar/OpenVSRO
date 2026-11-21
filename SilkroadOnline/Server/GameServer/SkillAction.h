#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;
class CSkillData;
class CSkillAction;
class CMsg;

// SkillAction*.cpp: the handlers of the action kinds (g_apfnSkillActionHandler, SkillGlobal.h)
// and their helpers: the event of an action (ebx of SkillActionHandler) runs the stage of the
// cast (0 the check of the request, 3 the engage, 4 / 5 the hits, 6 the end ...).

// ---------------------------------------------------------------------------------------------
// Provided by GS65: CSkillAction, as far as the handlers read it. +0x14 the target block
// (sub_5AA0B0: +08 skill ID, +0C flags, +10 target ID, +3C the targets), +0x18 the parameter
// block (+08 the skill, +0C the action ID, +10 / +14 the costs, +18 a flag, +20 the state ...).

inline BYTE* SkillAction_Targets(CSkillAction* pAction)
{
    return *(BYTE**)((BYTE*)pAction + 0x14);
}
inline BYTE* SkillAction_Params(CSkillAction* pAction)
{
    return *(BYTE**)((BYTE*)pAction + 0x18);
}
inline const CSkillData* SkillAction_GetSkill(CSkillAction* pAction)
{
    return *(const CSkillData**)(SkillAction_Params(pAction) + 8);
}

// ---------------------------------------------------------------------------------------------
// The handlers (SKILL_ACTION_HANDLER)

// CheckSkillPreEngageCondition (0x586700): kind 0.
int __cdecl CheckSkillPreEngageCondition(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                         int nZero);
// sub_5857B0: kind 1.
int __cdecl SkillActionHandler_Kind1(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int nZero);
// sub_5830B0: kind 3.
int __cdecl SkillActionHandler_Kind3(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int nZero);
// sub_587260: kind 4 (3 engage and add the action to the character's skill block, 4 / 5 1, 6
// sub_587210, others asserted, 1).
int __cdecl SkillActionHandler_Kind4(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int nZero);

// ---------------------------------------------------------------------------------------------
// The helpers (SkillAction.cpp, SkillAction_Kind*.cpp)

class CGObjRelation;
class CGObjRelationMgr;

// sub_587210 (action in ecx, character in edx): the end (event 6) of a kind 4 action: 'dmgr'
// clears +0xC34 of the character, 'real' goes back through sub_59DF20 (its eax), else eax is the
// skill.
INT_PTR SkillAction_587210(CSkillAction* pAction, CGObjChar* pChar);
// sub_5872C0 (manager in eax; EngageSkill): a relation of the manager's character (m_dw10 1) in
// the manager's set; NULL (asserted) when the pool has none.
CGObjRelation* GObjRelationMgr_NewRelation(CGObjRelationMgr* pMgr);
// sub_5826B0 (manager in eax, relation pushed; sub_5829D0): a relation of sub_5872C0 leaves and
// goes back to the pool (asserted when it is not in the set), any other one only leaves.
void GObjRelationMgr_ReleaseRelation(CGObjRelationMgr* pMgr, CGObjRelation* pRelation);
// sub_5875D0 (owner in eax, key pushed; sub_58CA60, sub_5A0650): the value of the key in the
// std::map<DWORD, void*> at +4 of the owner, NULL without one.
void* SkillOwnerMap_Find(BYTE* pOwner, DWORD dwKey);
// sub_582750 (character in eax, action pushed; sub_5830B0): the summoned object of the action
// hits its target with the fixed damage of 'summ' every interval (0x30D1 to the region).
void SkillAction_SummonTick(CGObjChar* pChar, CSkillAction* pAction);
// sub_5829D0 (__cdecl; sub_5830B0): the end of an action (state +0x20 of the parameter block 1
// done, 2 cancelled): its summon or area buff, the marks on the skill block, HP / MP caps. 3.
int SkillAction_End(CGObjChar* pChar, CSkillAction* pAction);
// sub_585730 (result in eax, message in ebx), sub_5856D0 (target in eax, message in ecx),
// sub_5855F0 (hit in eax, message in esi): the attack result into the message; eax the message.
CMsg* SkillResult_Write(BYTE* pResult, CMsg* pMsg);
CMsg* SkillResultTarget_Write(BYTE* pTarget, CMsg* pMsg);
CMsg* SkillResultHit_Write(const BYTE* pHit, CMsg* pMsg);
// sub_5862B0 (place in eax, message in esi): the region (+6) and the position (+8).
CMsg* SkillPlace_Write(const BYTE* pPlace, CMsg* pMsg);

// ---------------------------------------------------------------------------------------------
// Provided by GS63: the skill block of a character (CGObjChar +0xA30). SkillBlock_FindBuff
// (sub_59EF90), Buff_End (sub_59EFF0) and SkillBlock_AddAction (sub_59E220): GSkillObject.h.

// sub_59DF20 (__stdcall block, mask, action ID; edi, ebx the second and third value of 'real',
// esi 1).
int SkillBlock_59DF20(BYTE* pBlock, DWORD dwMask, DWORD dwActionID, DWORD dwValue1,
                      DWORD dwValue2, int nOne);
// sub_59DE00 (block in edx, value in edi, the parameter block or NULL in esi): GCharSkillBlock.cpp.
void SkillBlock_59DE00(BYTE* pBlock, DWORD dwValue, BYTE* pParams);
// sub_59DC00 (block in edi; value, flag pushed).
void SkillBlock_59DC00(BYTE* pBlock, DWORD dwValue, int nFlag);
// sub_59E3C0 / sub_59E350 / sub_59E430 (block in eax, action pushed): the action leaves the
// lists +0x2D4 / +0x2C8 / +0x2E0 of the block.
void SkillBlock_59E3C0(BYTE* pBlock, CSkillAction* pAction);
void SkillBlock_59E350(BYTE* pBlock, CSkillAction* pAction);
void SkillBlock_59E430(BYTE* pBlock, CSkillAction* pAction);

// ---------------------------------------------------------------------------------------------
// Provided by GS81: the manager 0xD6A9B4 (GetSingleton_D6A9B4, GameExtern.h). sub_6159E0
// (Manager_D6A9B4.cpp; manager in ecx, RefObjID in edx): 1 for a monster with a fixed damage; sub_615A20 (manager in
// ecx, RefObjID in esi): that damage.
class CManager_D6A9B4;
int Manager_D6A9B4_Sub6159E0(CManager_D6A9B4* pMgr, DWORD dwRefObjID);
int Manager_D6A9B4_Sub615A20(CManager_D6A9B4* pMgr, DWORD dwRefObjID);

// sub_5862E0 (first in eax, action in ebx, character in edi; 'tel2', 'tel3' pushed): the
// destination of a moving attack ('tele' / 'tel2' / 'tel3'); 1 and the place in the parameter
// block, 0 when there is no target or the move is refused.
int SkillAction_CalcMoveDest(const DWORD* pTel, CSkillAction* pAction, CGObjChar* pChar,
                             const DWORD* pTel2, const DWORD* pTel3);

// ---------------------------------------------------------------------------------------------
// Provided by GS62 / GS63 / GS65 / GS90

// sub_59AE10 (block in eax; kind, error, action ID, 0 pushed): the result of a cast to the
// player (0xB070) or the command source.
void SkillBlock_SendResult(BYTE* pBlock, BYTE byKind, WORD wError, DWORD dwActionID, int nZero);
// sub_59E8F0 (__stdcall block, state, target block; parameter block in eax): the cast is
// announced.
void SkillBlock_59E8F0(BYTE* pBlock, WORD wState, BYTE* pTargetBlock, BYTE* pParams);
// sub_5AA270: a place block (+6 region, +8 .. +10 the integer position) from its pool.
BYTE* SkillPlace_New();
// sub_64C700 (the cool times of a player at +0x1F40 in ecx, skill in edx): the reuse delay
// starts.
void GObjPC_StartCoolTime(BYTE* pCoolTimes, const CSkillData* pSkill);
// sub_5AA2D0: a flight block (+8 the start tick, +0xC the flight time) from its pool.
BYTE* SkillFlight_New();
