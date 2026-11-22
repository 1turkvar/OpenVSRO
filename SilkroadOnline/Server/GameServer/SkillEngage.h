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
// CheckSkillPreEngageCondition_2 (0x58D8F0; __cdecl character, target block, kind, skill): 0 or
// the first error of the checks (the skill of the target block's ID when pSkill is NULL; 0x3003
// without one): the sleep / stone states (0x3009; not for target flags 0x20), 'rpkt', 'qest'
// (skill objects / monsters nearby: 0x3037 / 0x3038), 'msch' (0x3031 / 0x3006 / 0x3008 /
// 0x3009 / 0x3039), 'hide' (0x3031 / 0x3028), 'reqc' (0x3036 / 0x3034 / 0x3032), the teleports,
// then by the bits of nKind: 1 the cool time (0x3005), 4 the weapon (Skill_CheckWeapon), 8 the
// targets (Skill_CheckTargets, 0x3009 / 0x3018 / 0x3006), 0x10 the HP / MP costs (0x3013 /
// 0x3004), 2 the buff rules (0x300C, CheckPartyLink), 0x20 the ammunition (0x300E), 0x40 every
// target exists (0x3006) and is in sight (0x3010).
WORD CheckSkillPreEngageCondition_2(CGObjChar* pChar, BYTE* pTarget, int nKind,
                                    const CSkillData* pSkill);
// CheckSkillPreEngageCondition_2_wrap (0x58D8D0; action in eax): SkillGlobal.h.

// EngageSkill (0x593540; character in eax, action in edi): SkillGlobal.h.
// The parts of the engage: sub_593800 (SkillAttack_ApplyHitResult, SkillAttack.h), sub_593F50,
// SkillEngage_ApplyCharParams (sub_594AC0) and sub_596E50.
// sub_593F50 (__cdecl character, action): the effects of the skill on the targets of the
// action: 'mcap' (a dead monster gives the caster an item), 'msch' (the transformation; the
// action becomes the transform buff +0x1F0), 'tran' (HP / MP), 'heal' (by efr1 [1]: 6 the
// target shares, 7 the lowest HP percentage or every target, else the living targets; the
// caster without targets), the buff data (0xB0BD), 'resu' (the resurrection request to dead
// players) and the cure ('curt' / 'curl' / 'rcur'). eax: a leftover; EngageSkill ignores it.
void SkillEngage_ApplyEffects(CGObjChar* pChar, CSkillAction* pAction);
// sub_594AC0 (__cdecl character, action, bNoStatsSend; EngageSkill passes 0, on the COS owner
// for a COS with Target_Required): the parameters of the skill on the character, keyed by the
// action. Target kind 1 (+0x20): a player's 'reqi' must match (else +0x10 of the action is
// cleared and nothing else happens), 'skc' / 'onff' / 'rpkt' / 'dgmp' / 'expi' / 'expu' / 'tant';
// kind 2: the links and 'stns'. Then 'stri' / 'inti', 'spda' (the shield), 'dmgr', the stat
// parameters 'defp' .. 'dcmp', the speed ('hste' / 'hst2' / 'hst3'), 'hide', 'dtt' / 'dttp' /
// 'msid', CParamKeeper::Update, the speed and stats updates, 'spi' / 'hwit' / 'msr' / 'bldr'
// and CGCharSkillBlock::AddSkillParams. eax: a leftover; EngageSkill ignores it.
void SkillEngage_ApplyCharParams(CGObjChar* pChar, CSkillAction* pAction, BOOL bNoStatsSend);
// sub_596E50 (character in ebx, action pushed; a monster's 'ssou'): each of the nine entries
// (reference object 1-2-3-1 only, else an assert) spawns min .. max monsters (at most 50) at a
// random angle within the radius of the caster plus the reference's +0xEE plus 30; the bosses
// MOB_SD_HAROERIS / MOB_SD_SETH use their INS_DEFAULT points (the drop monsters are linked to
// them). Each summon gets event 11 (2, the summoner). al: 0; EngageSkill ignores it.
void SkillEngage_SummonMonsters(CGObjChar* pChar, CSkillAction* pAction);
