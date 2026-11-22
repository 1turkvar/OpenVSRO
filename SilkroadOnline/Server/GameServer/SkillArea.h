#pragma once

#include <winsock2.h>
#include <windows.h>

class CGObjChar;
class CSkillData;
struct SKILL_AREA;

// SkillArea.cpp: the target collections of the area kinds 1 and 2 (the table 0xC63F64 that
// sub_58CB70 calls; kinds 3 .. 7 are sub_58B160 .. sub_58CA60 of GS61). The targets go into the
// std::vector<SKILLOBJ_TARGET> at +0x3C of the target block. eax: the index of the cell the
// search ended at, or (the maximum count reached) the maximum (kind 1) / the count (kind 2).

// sub_58A020 (__cdecl): around the caster; a monster caster starts with an empty list.
DWORD SkillArea_CollectAroundCaster(CGObjChar* pCaster, CGObjChar* pExcluded,
                                    const CSkillData* pSkill, BYTE* pTargetBlock,
                                    const SKILL_AREA* pArea, BYTE byFlag);
// sub_58A7C0 (__cdecl): around the target (0 without one; nothing when the list has more than
// one entry; a 0x3D0 skill against a player empties it first).
DWORD SkillArea_CollectAroundTarget(CGObjChar* pCaster, CGObjChar* pTarget,
                                    const CSkillData* pSkill, BYTE* pTargetBlock,
                                    const SKILL_AREA* pArea, BYTE byFlag);
// sub_58BEF0 (__cdecl; one of the kinds 3 .. 7 of the table): the caster (area flag 1) and the
// living members of the caster's party (any member with 'resu') in the near regions of the same
// world within the area radius. eax: 0 when the caster is no player or has no party, else the
// head node of the party's member list (what the loop leaves).
DWORD SkillArea_CollectParty(CGObjChar* pCaster, CGObjChar* pExcluded, const CSkillData* pSkill,
                             BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag);
// sub_58B160 (__cdecl; kind 3): the line from the caster towards the target (or, with flag 0x40
// of the target block, towards the point +0x30 in the region +0x2C; the target is then not
// excluded and the list is emptied), Y dropped, as long as the skill's range (the default range
// without one). Nothing without a target or when the list has more than one entry. The cells
// around the caster; every hit lies within the area radius of the line (SkillArea_IsInLine).
// eax: only its upper half reaches sub_58CB70's result (ignored by every caller); 0 here.
DWORD SkillArea_CollectLine(CGObjChar* pCaster, CGObjChar* pTarget, const CSkillData* pSkill,
                            BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag);
// sub_58B870 (__cdecl; kind 4): the same along the whole offset from the caster to the target
// (not normalized, Y kept); the cells around the target.
DWORD SkillArea_CollectLineToTarget(CGObjChar* pCaster, CGObjChar* pTarget,
                                    const CSkillData* pSkill, BYTE* pTargetBlock,
                                    const SKILL_AREA* pArea, BYTE byFlag);
// sub_58C170 (__cdecl; kind 6): the chain. The candidates (area flags 4 / 5: the caster and the
// living party members; else the characters of the cells within (count + 1) * radius, at most
// 450, of the target) go into g_vecSkillChain. With 'eshp' and no target the candidate with the
// lowest HP rate within the radius of the caster becomes the target. Then count - 1 times the
// candidate nearest to the target (within the radius) is added with the lowered share.
// eax: the area flags (no target), the list size (more than one entry), else 0 (see
// SkillArea_CollectLine).
DWORD SkillArea_CollectChain(CGObjChar* pCaster, CGObjChar* pTarget, const CSkillData* pSkill,
                             BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag);
// sub_58CA60 (__cdecl; kind 7): a monster caster's squad. The caster (area flag 1) and the
// monsters of the AI squad attacking the target. eax: the IsMonster result of the caster when it
// is 0 or there is no target, 0 without a squad, else see the definition.
DWORD SkillArea_CollectSquad(CGObjChar* pCaster, CGObjChar* pTarget, const CSkillData* pSkill,
                             BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag);

// The collection of an area kind (0xC63F60 + 4 * kind; kinds 1 .. 7).
typedef DWORD (*PFN_SKILL_AREA_COLLECT)(CGObjChar* pCaster, CGObjChar* pTarget,
                                        const CSkillData* pSkill, BYTE* pTargetBlock,
                                        const SKILL_AREA* pArea, BYTE byFlag);
extern const PFN_SKILL_AREA_COLLECT g_apfnSkillAreaCollect[8];

// sub_58CB70 (caster in ebx, target block in edi; skill, area, flag pushed): the targets of the
// area (kind +4, asserted above 7; kind 5 also for the area flags 4 / 5 exactly) through the
// table. The first entry of the list (a character) is the target, its game ID goes to +0x14 of
// the block; a player caster remembers the skill ID (+0x2EC of its skill block). 0x3006 without
// a skill, else 0 (ax; the upper half of eax is what the collection left).
WORD SkillArea_CollectTargets(CGObjChar* pCaster, BYTE* pTargetBlock, const CSkillData* pSkill,
                              const SKILL_AREA* pArea, BYTE byFlag);

// sub_58AF60 (caster in ebx, target in edi; direction, width pushed): TRUE when the target lies
// within nWidth plus its BC radius of the line from the caster along the direction (Y ignored)
// and not farther than both BC radii plus the direction's length (kinds 3 / 4).
BOOL SkillArea_IsInLine(CGObjChar* pCaster, CGObjChar* pTarget, float fDirX, float fDirY,
                        float fDirZ, int nWidth);
// sub_58C0E0 (character in edi, other in esi): TRUE when the other's HP percentage is higher.
BOOL SkillArea_HasLowerHPRate(CGObjChar* pChar, CGObjChar* pOther);
