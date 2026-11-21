#include "GameServer/SkillArea.h"

#include <math.h>
#include <vector>

#include "GameServer/GameMath.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjPCState.h"
#include "GameServer/GSkillObject.h"
#include "GameServer/SkillGlobal.h"

// SkillArea.cpp: the target collections of the area kinds 1 (around the caster, sub_58A020) and
// 2 (around the target, sub_58A7C0) of the table 0xC63F64 (sub_58CB70 calls kind n). Both walk
// the region cells within 300 of the centre: the characters (the caster with area flag 1, the
// others by the relation flags 2 / 4 / 8) and with flag 0x10 the other characters of the cells,
// within the area radius plus both BC radii of the centre. Every hit lowers the share of the next
// one by the area's percent (+0x10); the search ends at the area's maximum count (+0x0C).

namespace
{

typedef std::vector<SKILLOBJ_TARGET> SkillTargetVector;

inline SkillTargetVector& TargetsOf(BYTE* pTargetBlock)
{
    return *(SkillTargetVector*)(pTargetBlock + 0x3C);
}
inline GOBJ_PLACE* PlaceOf(CGObj* pObj)
{
    return (GOBJ_PLACE*)((BYTE*)pObj + 0x7C);
}

// The distance of pObj to the centre, as the original computes it (float).
float AreaDistance(CGObj* pObj, CGObj* pCenter)
{
    float vTo[3] = { PlaceOf(pObj)->x, PlaceOf(pObj)->y, PlaceOf(pObj)->z };
    float vFrom[3] = { PlaceOf(pCenter)->x, PlaceOf(pCenter)->y, PlaceOf(pCenter)->z };
    WORD wObjRegion;
    WORD wCenterRegion;
    const WORD* pObjRegion = pObj->GetRegionID(&wObjRegion);
    const WORD* pCenterRegion = pCenter->GetRegionID(&wCenterRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, vTo, vFrom, pCenterRegion, pObjRegion);
    float fSquare = vOffset[1] * vOffset[1] + vOffset[0] * vOffset[0] + vOffset[2] * vOffset[2];
    return (float)sqrt(fSquare);
}

// The entry of a hit; the share of the next one (fistp, truncated) goes back into *pbyShare.
void AddTarget(SkillTargetVector& vec, CGObj* pObj, BYTE byFlag, BYTE* pbyShare,
               const SKILL_AREA* pArea)
{
    SKILLOBJ_TARGET target;
    target.dwGameID = pObj->m_dwGameID;
    target.by04 = byFlag;
    target.by05 = *pbyShare;
    DWORD dwShare = (100 - pArea->dw10) * *pbyShare;
    *pbyShare = (BYTE)(int)((double)dwShare / 100.0);
    vec.push_back(target);
}

// The search of both kinds; pCenter is the caster (kind 1) or the target (kind 2). TRUE when the
// maximum count was reached (*pdwResult: kind 1 the maximum, kind 2 the count).
BOOL CollectTargets(CGObjChar* pCaster, CGObjChar* pExcluded, const CSkillData* pSkill,
                    BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag, CGObj* pCenter,
                    BOOL bKind2, DWORD* pdwResult)
{
    CGObj* pCasterObj = GObj_Cast(pCaster);
    SkillTargetVector& vec = TargetsOf(pTargetBlock);
    DWORD dwRadius = pCaster->GetBCRadius() + pArea->dwRadius;
    GOBJ_PLACE place = *PlaceOf(pCenter);
    BYTE byShare = (BYTE)(100 - (BYTE)pArea->dw10);
    BOOL bParty = FALSE;
    SkillCells_Reserve();
    GOBJ_POSITION pos;
    Map_CollectCells(&g_vecSkillCells, &place, (const DWORD*)pCasterObj->GetWorldID(&pos), 300.0f);

    DWORD i = 0;
    for (; !g_vecSkillCells.empty() && i < g_vecSkillCells.size(); ++i)
    {
        void* pCell = g_vecSkillCells[i];
        GObjUserMap::iterator itChar;
        GObjUserMap::iterator itObj;
        DWORD dwChars;
        DWORD dwObjs;
        itChar = *RegionCell_GetChars(pCasterObj, pCell, &itChar, &dwChars);
        itObj = *RegionCell_GetObjects(pCasterObj, pCell, &itObj, &dwObjs);

        for (DWORD n = 0; n < dwChars; ++n, ++itChar)
        {
            CGObj* pObj = itChar->second;
            if (pObj == GObj_Cast(pExcluded) || pObj->GetLifeState() != 1)
                continue;
            if (pObj == pCasterObj)
            {
                if (!(pArea->dwFlags & SKILL_AREA_CASTER))
                    continue;
                AddTarget(vec, pObj, byFlag, &byShare, pArea);
            }
            else
            {
                CGObjChar* pTarget = (CGObjChar*)pObj;
                BYTE* pCasterBlock = GObjChar_GetSkillBlock(pCaster);
                if (pArea->dwFlags & SKILL_AREA_PARTY)
                    bParty = TRUE;
                BOOL bRelA = FALSE;
                BOOL bRelB;
                if (bParty)
                {
                    if (SkillData_589D20(pSkill))
                    {
                        bRelA = SkillBlock_5A1AD0(pCasterBlock, pTarget);
                        if (bRelA)
                        {
                            if (pArea->dwFlags & SKILL_AREA_08)
                            {
                                bRelB = FALSE;
                                goto check_party;
                            }
                            bRelA = FALSE;
                            bParty = FALSE;
                        }
                    }
                    else if (pCasterObj->IsPC() && pObj->IsPC()
                             && GObjPC_IsHostileTo((CGObjPC*)pTarget, (CGObjPC*)pCaster))
                    {
                        continue;
                    }
                    bRelB = SkillBlock_5A1B70(pTarget, pCasterBlock);
                    if (bRelB && !(pArea->dwFlags & SKILL_AREA_04))
                    {
                        bParty = FALSE;
                        goto check_relation;
                    }
                check_party:
                    if (bParty)
                        goto add;
                }
                else
                {
                    if ((pArea->dwFlags & SKILL_AREA_08) && SkillData_589D20(pSkill))
                    {
                        bRelA = SkillBlock_5A1AD0(pCasterBlock, pTarget);
                        if (pCasterObj->IsPC() && pObj->IsPC()
                            && !GObjPC_IsHostileTo((CGObjPC*)pTarget, (CGObjPC*)pCaster))
                        {
                            continue;
                        }
                        if (bRelA)
                            goto add;
                    }
                    if (!(pArea->dwFlags & SKILL_AREA_04))
                        continue;
                    bRelB = SkillBlock_5A1B70(pTarget, pCasterBlock);
                }
                if (bRelB)
                    goto add;
            check_relation:
                if (!bRelA)
                    continue;
            add:
                if (!(AreaDistance(pObj, pCenter) <= (double)(DWORD)(pObj->GetBCRadius() + dwRadius)))
                    continue;
                AddTarget(vec, pObj, byFlag, &byShare, pArea);
            }
            if (pArea->dwMaxCount && vec.size() >= pArea->dwMaxCount)
            {
                *pdwResult = bKind2 ? (DWORD)vec.size() : pArea->dwMaxCount;
                return TRUE;
            }
        }

        if (!(pArea->dwFlags & SKILL_AREA_OBJECTS))
            continue;
        for (DWORD n = 0; n < dwObjs; ++n, ++itObj)
        {
            CGObj* pObj = itObj->second;
            if (!pObj->IsChar() || pObj == pCasterObj || pObj == GObj_Cast(pExcluded)
                || pObj->GetLifeState() != 1 || pObj->GetRefObjID() == g_dwAutoMobRefObjID
                || pObj->IsSilkPet())
            {
                continue;
            }
            BOOL bRel;
            if (SkillData_589D20(pSkill))
            {
                bRel = SkillBlock_5A1AD0(GObjChar_GetSkillBlock(pCaster), (CGObjChar*)pObj);
            }
            else
            {
                if (!SkillData_Get3D0(pSkill))
                    continue;
                bRel = pObj->IsMonster();
            }
            if (!bRel)
                continue;
            if (!(AreaDistance(pObj, pCenter)
                  <= (double)(DWORD)(((CGObjChar*)pObj)->GetBCRadius() + dwRadius)))
            {
                continue;
            }
            AddTarget(vec, pObj, byFlag, &byShare, pArea);
            if (pArea->dwMaxCount && vec.size() >= pArea->dwMaxCount)
            {
                *pdwResult = bKind2 ? (DWORD)vec.size() : pArea->dwMaxCount;
                return TRUE;
            }
        }
    }
    *pdwResult = i;
    return FALSE;
}

} // namespace

// sub_58A020 (__cdecl)
DWORD SkillArea_CollectAroundCaster(CGObjChar* pCaster, CGObjChar* pExcluded,
                                    const CSkillData* pSkill, BYTE* pTargetBlock,
                                    const SKILL_AREA* pArea, BYTE byFlag)
{
    if (GObj_Cast(pCaster)->IsMonster())
    {
        SkillTargetVector& vec = TargetsOf(pTargetBlock);
        vec.erase(vec.begin(), vec.end());
    }
    DWORD dwResult;
    CollectTargets(pCaster, pExcluded, pSkill, pTargetBlock, pArea, byFlag, GObj_Cast(pCaster),
                   FALSE, &dwResult);
    return dwResult;
}

// sub_58A7C0 (__cdecl): pTarget is the centre and is not taken itself.
DWORD SkillArea_CollectAroundTarget(CGObjChar* pCaster, CGObjChar* pTarget,
                                    const CSkillData* pSkill, BYTE* pTargetBlock,
                                    const SKILL_AREA* pArea, BYTE byFlag)
{
    if (!pTarget)
        return 0;
    SkillTargetVector& vec = TargetsOf(pTargetBlock);
    if (vec.size() > 1)
        return (DWORD)vec.size();
    if (SkillData_Get3D0(pSkill) && GObj_Cast(pTarget)->IsPC())
        vec.clear();
    DWORD dwResult;
    CollectTargets(pCaster, pTarget, pSkill, pTargetBlock, pArea, byFlag, GObj_Cast(pTarget),
                   TRUE, &dwResult);
    return dwResult;
}
