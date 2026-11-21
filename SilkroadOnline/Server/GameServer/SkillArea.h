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
// sub_58AF60 (caster in ebx, target in edi; direction, width pushed): TRUE when the target lies
// within nWidth plus its BC radius of the line from the caster along the direction (Y ignored)
// and not farther than both BC radii plus the direction's length (kinds 3 / 4).
BOOL SkillArea_IsInLine(CGObjChar* pCaster, CGObjChar* pTarget, float fDirX, float fDirY,
                        float fDirZ, int nWidth);
// sub_58C0E0 (character in edi, other in esi): TRUE when the other's HP percentage is higher.
BOOL SkillArea_HasLowerHPRate(CGObjChar* pChar, CGObjChar* pOther);
