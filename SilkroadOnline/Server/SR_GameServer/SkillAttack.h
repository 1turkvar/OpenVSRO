#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;
class CSkillData;

namespace Skill
{
struct sTargetHitResult;
}

// SkillAttack.cpp: the attack of a skill on its targets (sub_58E5F0) and the abnormal states one
// hit gives its target (sub_590680).

// 0xC63C94: a value per level 0 .. 140 (the low WORD goes to +0x24 of a burn, status index 2;
// 'bu' +8 is the level). Chunk 109 reads it too.
extern const DWORD g_adwBurnValueByLevel[141];

// sub_590680 (target hit result in edx, target in ecx, attacker in esi; skill, shield pushed):
// the abnormal states of the skill that the target gets: the "resist" states 'fz', 'fb', 'es',
// 'bu', 'ps', 'zb' (the target's resistance parameters 27 .. 32 and 145 .. 150), the "level"
// states 'se' .. 'csmp' (the level difference, the target's resistances of
// CGCharSkillBlock::GetStatusResist) and 'tb'. Every state that the attacker's roll grants is
// added to pHit->listStatus. pdwShield is the 'pw' value of the target's shield (bit 8: the
// resist states and most level states are blocked unless the skill has 'st'; any shield
// keeps 'st' away). eax: the mask of the states (bit 0x1000000 for 'tb'); 0 for a vehicle, a
// fixed damage target (by05 2) or a siege structure.
DWORD SkillAttack_ApplyAbnormalStates(Skill::sTargetHitResult* pHit, CGObjChar* pTarget,
                                      CGObjChar* pAttacker, const CSkillData* pSkill,
                                      const DWORD* pdwShield);

// sub_58E5F0 (__cdecl): the attack of the action's skill (pParamBlock +8) on the targets of
// pTargetBlock (+0x3C the SKILLOBJ_TARGET vector, +0x0C flags): the hit result +0x50 of the
// parameter block gets one target hit result per character target (and one for its shield),
// each with 'mc' hits (sSingleHitResult): the flags (critical), the shield, the block, 'ck',
// the damage by the target's damage kind, the abnormal states, 'ko' / 'kb', the target's
// answering buffs (CGCharSkillBlock::ApplyDefenderBuffs), the threat and the death (+0x40 of
// the parameter block). A skill without 'att' / 'ck' hits only with one of the parameters of
// its state effects (no damage formulae then). eax: a leftover; every caller ignores it.
void SkillAttack_HitTargets(CGObjChar* pCaster, BYTE* pTargetBlock, BYTE* pParamBlock);
// sub_58E540 (target in eax): TRUE (al) when the target can be knocked down: its reference
// allows it (Knockdown bit 0), it is not down already (motion 8); a player not riding (life
// state +0x0E 1 asserts a ride), not in motion 18 / 4 and without a shield; the owner of a
// vehicle / cart not riding.
BYTE SkillAttack_CanKnockDown(CGObjChar* pTarget);
// sub_593800 (parameter block in ecx; caster, target block pushed; EngageSkill and
// CGSkillObject): the hit result (+0x50) of the parameter block takes effect on each character
// target: the damage return blocks (+0x70 / +0x74) go to the skill blocks of their characters,
// the party split (+0x78) to each living party member (a copy each); for a hurting skill
// (SkillData_589D20) 'dmgt' drains HP / MP to the caster, a shield hit (+0x10) wears the
// target's 'pw' block, else the Hwan points of a kill, the damage (slot 319), the link heal and
// the sleep / 'e' states end; then the hit's states, the berserk rolls, the knock (+0x24 move,
// +0x3C motion) and the threat event of a monster-like target (event 2 of its command source).
void SkillAttack_ApplyHitResult(BYTE* pParamBlock, CGObjChar* pCaster, BYTE* pTargetBlock);
