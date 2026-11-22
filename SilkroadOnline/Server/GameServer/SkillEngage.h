#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;
class CSkillAction;
class CSkillData;

// SkillEngage.cpp: the checks of a cast against its targets and the engage of a skill action
// (skill\SkillEngage of the original tree is a guess; the functions sit between 0x58CC70 and
// 0x596E50).

// sub_58CC70 (__cdecl character, target block, skill): 0x3003 without a skill; with target
// flag 1 every target (vector +0x3C) must exist, be near, not be the caster's sleep source
// (status 9), match the target kinds and groups of the skill (sub_58D7A0), be attackable by a
// hurting skill (slot 393), pass the PK relations of a player caster, 'reqa' / 'reqc' / 'mcap' /
// 'resu' / 'ca' / the link check (CGCharSkillBlock::CheckPartyLink) and accept the buff
// (CGCharSkillBlock::CanApplyBuff); with flag 2 the positions must not be empty. 0 or the error
// (ax; the upper half of eax is a leftover).
WORD Skill_CheckTargets(CGObjChar* pChar, BYTE* pTarget, const CSkillData* pSkill);
// sub_58D480 (__cdecl character, skill): the weapon and equipment requirements of a player's
// skill ('reqi' slots, else ReqCast_Weapon1 / 2; the siege weapon authority for kind 16). 0,
// 0x300D or 0x300F (ax).
WORD Skill_CheckWeapon(CGObjChar* pChar, const CSkillData* pSkill);
// sub_58D7A0 (character in ebx, target in edi, skill in esi): the target kinds and groups of the
// skill (TargetGroup_*, TargetEtc_SelectDeadBody, the motion 8 of a target only with 'da').
// Always TRUE for a non-player caster or TargetGroup_DontCare.
BOOL Skill_IsValidTarget(CGObjChar* pChar, CGObjChar* pTarget, const CSkillData* pSkill);
// CheckSkillPreEngageCondition_2 (__cdecl character, target block, kind, skill; Provided by
// chunk 8, pending): 0 or the error of the check nKind (the skill of the target block's ID when
// pSkill is NULL; 0x3003 without one).
WORD CheckSkillPreEngageCondition_2(CGObjChar* pChar, BYTE* pTarget, int nKind,
                                    const CSkillData* pSkill);
// CheckSkillPreEngageCondition_2_wrap (0x58D8D0; action in eax): SkillGlobal.h.

// EngageSkill (0x593540; character in eax, action in edi): SkillGlobal.h.
// The parts of the engage (Provided by chunk 8, pending): sub_593800 (parameter block in ecx;
// caster, target block pushed: the attack of the parameter block's hit result; declared in
// GSkillObject.h as SkillAttack_593800), sub_593F50 (__stdcall character, action), sub_594AC0
// (__stdcall character, action, 0) and sub_596E50 (action pushed).
void SkillEngage_593F50(CGObjChar* pChar, CSkillAction* pAction);
void SkillEngage_594AC0(CGObjChar* pChar, CSkillAction* pAction, int nZero);
void SkillEngage_596E50(CSkillAction* pAction);
