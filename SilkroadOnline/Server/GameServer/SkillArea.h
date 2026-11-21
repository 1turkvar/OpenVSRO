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
