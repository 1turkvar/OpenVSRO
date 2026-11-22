#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;
class CSkillData;

namespace Skill
{
struct sTargetHitResult;
}

// SkillAttack.cpp: the attack of a skill on its targets (sub_58E5F0; declared as
// SkillAttack_58E5F0 in GSkillObject.h) and the abnormal states one hit gives its target
// (sub_590680).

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
