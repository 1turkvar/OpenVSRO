#include "SR_GameServer/SkillArea.h"

#include <math.h>
#include <algorithm>
#include <list>
#include <map>
#include <vector>

#include "BSLib/BSDebug.h"

#include "SR_GameServer/AITactics.h"           // AI::CTactics (CCmdSource::m_pOwner)
#include "SR_GameServer/GameAI.h"              // CGameAI::m_pSquadManager, AI::CSquad
#include "SR_GameServer/GameExtern.h"          // GetSingleton_CGameAI
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GCharAutoCommandActor.h"   // GObjChar_GetDefaultRange
#include "SR_GameServer/GameServerExtern.h"    // Game_FindPCByJID
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCState.h"
#include "SR_GameServer/GSkillObject.h"
#include "SR_GameServer/skill/SkillAction.h"         // SkillOwnerMap_Find
#include "SR_GameServer/skill/SkillGlobal.h"

// SkillArea.cpp: the target collections of the area kinds 1 (around the caster, sub_58A020) and
// 2 (around the target, sub_58A7C0) of the table 0xC63F64 (sub_58CB70 calls kind n). Both walk
// the region cells within 300 of the centre: the characters (the caster with area flag 1, the
// others by the relation flags 2 / 4 / 8) and with flag 0x10 the other characters of the cells,
// within the area radius plus both BC radii of the centre. Every hit lowers the share of the next
// one by the area's percent (+0x10); the search ends at the area's maximum count (+0x0C).
// Kinds 3 / 4 (sub_58B160 / sub_58B870) are the same search with a line instead of the
// distance; kinds 6 / 7 (sub_58C170 / sub_58CA60) and the dispatcher sub_58CB70 follow.

// The chain candidates of kind 6 (0xCE2688).
std::vector<CGObjChar*> g_vecSkillChain;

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

// The range test of kinds 1 / 2: within the area radius plus both BC radii of the centre.
struct AreaDistanceRange
{
    AreaDistanceRange(CGObjChar* pCaster, const SKILL_AREA* pArea, CGObj* pCenterObj)
        : pCenter(pCenterObj), dwRadius(pCaster->GetBCRadius() + pArea->dwRadius)
    {
    }
    BOOL operator()(CGObjChar* pObj) const
    {
        return AreaDistance(GObj_Cast(pObj), pCenter)
               <= (double)(DWORD)(pObj->GetBCRadius() + dwRadius);
    }

    CGObj*  pCenter;
    DWORD   dwRadius;
};

// The range test of kinds 3 / 4 (sub_58AF60 with the area radius as the width).
struct AreaLineRange
{
    AreaLineRange(CGObjChar* pCasterChar, const float* pvDir, const SKILL_AREA* pArea)
        : pCaster(pCasterChar), fX(pvDir[0]), fY(pvDir[1]), fZ(pvDir[2]),
          nWidth((int)pArea->dwRadius)
    {
    }
    BOOL operator()(CGObjChar* pObj) const
    {
        return SkillArea_IsInLine(pCaster, pObj, fX, fY, fZ, nWidth);
    }

    CGObjChar*  pCaster;
    float       fX;
    float       fY;
    float       fZ;
    int         nWidth;
};

// The search of kinds 1 .. 4; pCenter is the centre of the cells (kind 1 / 3 the caster, kind 2 /
// 4 the target). TRUE when the maximum count was reached (*pdwResult: kind 1 the maximum, kind 2
// the count; kinds 3 / 4 do not use it).
template <class TRange>
BOOL CollectTargets(CGObjChar* pCaster, CGObjChar* pExcluded, const CSkillData* pSkill,
                    BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag, CGObj* pCenter,
                    const TRange& inRange, BOOL bKind2, DWORD* pdwResult)
{
    CGObj* pCasterObj = GObj_Cast(pCaster);
    SkillTargetVector& vec = TargetsOf(pTargetBlock);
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
                if (pArea->dwFlags & SKILL_AREA_PARTY)
                    bParty = TRUE;
                BOOL bRelA = FALSE;
                BOOL bRelB;
                if (bParty)
                {
                    if (SkillData_589D20(pSkill))
                    {
                        bRelA = pCaster->m_SkillBlock.IsAttackableTarget(pTarget);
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
                    bRelB = pCaster->m_SkillBlock.IsPartyMember(pTarget);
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
                        bRelA = pCaster->m_SkillBlock.IsAttackableTarget(pTarget);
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
                    bRelB = pCaster->m_SkillBlock.IsPartyMember(pTarget);
                }
                if (bRelB)
                    goto add;
            check_relation:
                if (!bRelA)
                    continue;
            add:
                if (!inRange(pTarget))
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
                bRel = pCaster->m_SkillBlock.IsAttackableTarget((CGObjChar*)pObj);
            }
            else
            {
                if (!SkillData_Get3D0(pSkill))
                    continue;
                bRel = pObj->IsMonster();
            }
            if (!bRel)
                continue;
            if (!inRange((CGObjChar*)pObj))
                continue;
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
                   AreaDistanceRange(pCaster, pArea, GObj_Cast(pCaster)), FALSE, &dwResult);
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
                   AreaDistanceRange(pCaster, pArea, GObj_Cast(pTarget)), TRUE, &dwResult);
    return dwResult;
}

// sub_58BEF0: the party list is the std::list of the members (+0x14 of the party; a member's
// info +4 starts with the JID).
DWORD SkillArea_CollectParty(CGObjChar* pCaster, CGObjChar* pExcluded, const CSkillData* pSkill,
                             BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag)
{
    CGObj* pCasterObj = GObj_Cast(pCaster);
    if (!pCasterObj->IsPC())
        return 0;
    SkillTargetVector& vec = TargetsOf(pTargetBlock);
    if (pArea->dwFlags & SKILL_AREA_CASTER)
    {
        SKILLOBJ_TARGET target;
        target.dwGameID = pCasterObj->m_dwGameID;
        target.by04 = byFlag;
        target.by05 = 100;
        vec.push_back(target);
    }
    if (!GObjPC_GetPartyID(pCasterObj))
        return 0;
    typedef std::list<BYTE*> PartyMemberList;
    PartyMemberList& members = *(PartyMemberList*)(GObjPC_GetParty(pCaster) + 0x14);
    for (PartyMemberList::iterator it = members.begin(); it != members.end(); ++it)
    {
        CGObjPC* pMember = Game_FindPCByJID(*(DWORD*)(*it + 4));
        if (!pMember)
            continue;
        CGObj* pMemberObj = GObj_Cast(pMember);
        if (pMemberObj == pCasterObj)
            continue;
        if (!SkillData_Ptr(pSkill, SKILLPTR_resu) && pMemberObj->GetLifeState() != 1)
            continue;
        WORD wMemberRegion;
        WORD wCasterRegion;
        const WORD* pMemberRegion = pMemberObj->GetRegionID(&wMemberRegion);
        const WORD* pCasterRegion = pCasterObj->GetRegionID(&wCasterRegion);
        if (!Region_IsNear(pCasterRegion, pMemberRegion))
            continue;
        GOBJ_POSITION posCaster;
        GOBJ_POSITION posMember;
        DWORD dwCasterWorld = *(DWORD*)pCasterObj->GetWorldID(&posCaster);
        if (dwCasterWorld != *(DWORD*)pMemberObj->GetWorldID(&posMember))
            continue;
        float vTo[3] = { PlaceOf(pMemberObj)->x, PlaceOf(pMemberObj)->y, PlaceOf(pMemberObj)->z };
        float vFrom[3] = { PlaceOf(pCasterObj)->x, PlaceOf(pCasterObj)->y,
                           PlaceOf(pCasterObj)->z };
        WORD wMemberRegion2;
        WORD wCasterRegion2;
        const WORD* pMemberRegion2 = pMemberObj->GetRegionID(&wMemberRegion2);
        const WORD* pCasterRegion2 = pCasterObj->GetRegionID(&wCasterRegion2);
        float vOffset[3];
        Region_GetOffset(vOffset, vTo, vFrom, pCasterRegion2, pMemberRegion2);
        if ((double)pArea->dwRadius >= Vec3_Length(vOffset))
        {
            SKILLOBJ_TARGET target;
            target.dwGameID = pMemberObj->m_dwGameID;
            target.by04 = byFlag;
            target.by05 = 100;
            vec.push_back(target);
        }
    }
    return *(DWORD*)(GObjPC_GetParty(pCaster) + 0x18);
}

// sub_58AF60: the x87 order of the original is kept (the squares, the sums, the float stores).
BOOL SkillArea_IsInLine(CGObjChar* pCaster, CGObjChar* pTarget, float fDirX, float fDirY,
                        float fDirZ, int nWidth)
{
    CGObj* pCasterObj = GObj_Cast(pCaster);
    CGObj* pTargetObj = GObj_Cast(pTarget);
    float vTo[3] = { PlaceOf(pTargetObj)->x, PlaceOf(pTargetObj)->y, PlaceOf(pTargetObj)->z };
    float vFrom[3] = { PlaceOf(pCasterObj)->x, PlaceOf(pCasterObj)->y, PlaceOf(pCasterObj)->z };
    WORD wTargetRegion;
    WORD wCasterRegion;
    const WORD* pTargetRegion = pTargetObj->GetRegionID(&wTargetRegion);
    const WORD* pCasterRegion = pCasterObj->GetRegionID(&wCasterRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, vTo, vFrom, pCasterRegion, pTargetRegion);
    vOffset[1] = 0.0f;
    float fSquare = vOffset[0] * vOffset[0] + 0.0f * 0.0f + vOffset[2] * vOffset[2];
    float fDistance = (float)sqrt((double)fSquare);
    float fDirSquare = fDirY * fDirY + fDirX * fDirX + fDirZ * fDirZ;
    float fDirLength = (float)sqrt((double)fDirSquare);
    double dReach = (double)(int)pCaster->GetBCRadius() + fDirLength;
    double dDistance = fDistance;
    if ((double)(int)pTarget->GetBCRadius() + dReach < dDistance)
        return FALSE;
    float vDir[3] = { fDirX, fDirY, fDirZ };
    Vec3_Normalize(vDir);
    float fSavedDistance = fDistance;
    Vec3_Normalize(vOffset);
    float fDot = vDir[0] * vOffset[0] + vDir[1] * vOffset[1] + vDir[2] * vOffset[2];
    if (fDot < -1.0f)
        fDot = -1.0f;
    else if (!(fDot < 1.0f))
        fDot = 1.0f;
    float fAngle = (float)acos((double)fDot);
    float fSide = (float)(sin((double)fAngle) * fSavedDistance);
    DWORD dwWidth = (DWORD)(pTarget->GetBCRadius() + nWidth);
    return fSide < (double)dwWidth;
}

// sub_58C0E0
BOOL SkillArea_HasLowerHPRate(CGObjChar* pChar, CGObjChar* pOther)
{
    int nHP = pChar->GetCurHP();
    double dRate = (double)nHP / (double)pChar->GetMaxHP() * 100.0;
    int nOtherHP = pOther->GetCurHP();
    return (double)nOtherHP / (double)pOther->GetMaxHP() * 100.0 > dRate;
}

// ---------------------------------------------------------------------------------------------
// Kinds 3, 4, 6 and 7 and the dispatcher

namespace
{

// The range of a skill (+0x92, Action_Range).
inline WORD SkillData_GetRange(const CSkillData* pSkill)
{
    return *(const WORD*)((const BYTE*)pSkill + 0x92);
}

// A target entry with the given share (kinds 6 / 7; no share is taken off).
inline void PushTarget(SkillTargetVector& vec, CGObj* pObj, BYTE byFlag, BYTE byShare)
{
    SKILLOBJ_TARGET target;
    target.dwGameID = pObj->m_dwGameID;
    target.by04 = byFlag;
    target.by05 = byShare;
    vec.push_back(target);
}

// The relation test of kind 6 (sub_58C170). The party part is the one of kinds 1 .. 4; without
// the party flag a skill block relation of exactly 1 only skips two players that are not
// hostile, any other non-zero relation is taken at once.
BOOL IsChainCandidate(CGObjChar* pCaster, CGObjChar* pObj, const CSkillData* pSkill,
                      DWORD dwFlags, BOOL* pbParty)
{
    CGObj* pCasterObj = GObj_Cast(pCaster);
    CGObj* pObjObj = GObj_Cast(pObj);
    if (dwFlags & SKILL_AREA_PARTY)
        *pbParty = TRUE;
    BOOL bRelA = FALSE;
    BOOL bRelB = FALSE;
    if (*pbParty)
    {
        if (SkillData_589D20(pSkill))
        {
            bRelA = pCaster->m_SkillBlock.IsAttackableTarget(pObj);
            if (bRelA)
            {
                if (dwFlags & SKILL_AREA_08)
                    goto check_party;
                bRelA = FALSE;
                *pbParty = FALSE;
            }
        }
        else if (pCasterObj->IsPC() && pObjObj->IsPC()
                 && GObjPC_IsHostileTo((CGObjPC*)pObj, (CGObjPC*)pCaster))
        {
            return FALSE;
        }
        bRelB = pCaster->m_SkillBlock.IsPartyMember(pObj);
        if (bRelB && !(dwFlags & SKILL_AREA_04))
        {
            *pbParty = FALSE;
            return bRelA != FALSE;
        }
    check_party:
        if (*pbParty || bRelB)
            return TRUE;
        return bRelA != FALSE;
    }
    if ((dwFlags & SKILL_AREA_08) && SkillData_589D20(pSkill))
    {
        bRelA = pCaster->m_SkillBlock.IsAttackableTarget(pObj);
        if (bRelA == 1)
        {
            if (!pCasterObj->IsPC() || !pObjObj->IsPC())
                return TRUE;
            return GObjPC_IsHostileTo((CGObjPC*)pObj, (CGObjPC*)pCaster) != FALSE;
        }
        if (bRelA)
            return TRUE;
    }
    if (!(dwFlags & SKILL_AREA_04))
        return FALSE;
    return pCaster->m_SkillBlock.IsPartyMember(pObj) != FALSE;
}

// The squared length of the offset from pFrom to pTo (y * y + x * x + z * z, float); the
// region of pTo is taken first.
float OffsetSquare(CGObj* pTo, CGObj* pFrom)
{
    float vTo[3] = { PlaceOf(pTo)->x, PlaceOf(pTo)->y, PlaceOf(pTo)->z };
    float vFrom[3] = { PlaceOf(pFrom)->x, PlaceOf(pFrom)->y, PlaceOf(pFrom)->z };
    WORD wToRegion;
    WORD wFromRegion;
    const WORD* pToRegion = pTo->GetRegionID(&wToRegion);
    const WORD* pFromRegion = pFrom->GetRegionID(&wFromRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, vTo, vFrom, pFromRegion, pToRegion);
    return vOffset[1] * vOffset[1] + vOffset[0] * vOffset[0] + vOffset[2] * vOffset[2];
}

} // namespace

// sub_58B160
DWORD SkillArea_CollectLine(CGObjChar* pCaster, CGObjChar* pTarget, const CSkillData* pSkill,
                            BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag)
{
    if (!pTarget)
        return 0;
    SkillTargetVector& vec = TargetsOf(pTargetBlock);
    if (vec.size() > 1)
        return 0;
    CGObj* pCasterObj = GObj_Cast(pCaster);
    float vDir[3];
    if (!(pTargetBlock[0x0C] & 0x40))
    {
        CGObj* pTargetObj = GObj_Cast(pTarget);
        float vTo[3] = { PlaceOf(pTargetObj)->x, PlaceOf(pTargetObj)->y,
                         PlaceOf(pTargetObj)->z };
        float vFrom[3] = { PlaceOf(pCasterObj)->x, PlaceOf(pCasterObj)->y,
                           PlaceOf(pCasterObj)->z };
        WORD wTargetRegion;
        WORD wCasterRegion;
        const WORD* pTargetRegion = pTargetObj->GetRegionID(&wTargetRegion);
        const WORD* pCasterRegion = pCasterObj->GetRegionID(&wCasterRegion);
        Region_GetOffset(vDir, vTo, vFrom, pCasterRegion, pTargetRegion);
    }
    else
    {
        // The point of the block (+0x2C region, +0x30 position); the target takes part.
        pTarget = NULL;
        vec.clear();
        float vFrom[3] = { PlaceOf(pCasterObj)->x, PlaceOf(pCasterObj)->y,
                           PlaceOf(pCasterObj)->z };
        WORD wCasterRegion;
        const WORD* pCasterRegion = pCasterObj->GetRegionID(&wCasterRegion);
        Region_GetOffset(vDir, (const float*)(pTargetBlock + 0x30), vFrom, pCasterRegion,
                         (const WORD*)(pTargetBlock + 0x2C));
    }
    vDir[1] = 0.0f;
    Vec3_Normalize(vDir);
    WORD wRange = SkillData_GetRange(pSkill);
    if (!wRange)
        wRange = GObjChar_GetDefaultRange(pCaster);
    float fRange = (float)(int)wRange;
    vDir[0] = vDir[0] * fRange;
    vDir[1] = fRange * vDir[1];
    vDir[2] = fRange * vDir[2];
    DWORD dwResult;
    CollectTargets(pCaster, pTarget, pSkill, pTargetBlock, pArea, byFlag, pCasterObj,
                   AreaLineRange(pCaster, vDir, pArea), FALSE, &dwResult);
    return 0;
}

// sub_58B870
DWORD SkillArea_CollectLineToTarget(CGObjChar* pCaster, CGObjChar* pTarget,
                                    const CSkillData* pSkill, BYTE* pTargetBlock,
                                    const SKILL_AREA* pArea, BYTE byFlag)
{
    if (!pTarget)
        return 0;
    SkillTargetVector& vec = TargetsOf(pTargetBlock);
    if (vec.size() > 1)
        return 0;
    CGObj* pCasterObj = GObj_Cast(pCaster);
    CGObj* pTargetObj = GObj_Cast(pTarget);
    float vTo[3] = { PlaceOf(pTargetObj)->x, PlaceOf(pTargetObj)->y, PlaceOf(pTargetObj)->z };
    float vFrom[3] = { PlaceOf(pCasterObj)->x, PlaceOf(pCasterObj)->y, PlaceOf(pCasterObj)->z };
    WORD wTargetRegion;
    WORD wCasterRegion;
    const WORD* pTargetRegion = pTargetObj->GetRegionID(&wTargetRegion);
    const WORD* pCasterRegion = pCasterObj->GetRegionID(&wCasterRegion);
    float vDir[3];
    Region_GetOffset(vDir, vTo, vFrom, pCasterRegion, pTargetRegion);
    DWORD dwResult;
    CollectTargets(pCaster, pTarget, pSkill, pTargetBlock, pArea, byFlag, pTargetObj,
                   AreaLineRange(pCaster, vDir, pArea), FALSE, &dwResult);
    return 0;
}

// sub_58C170: the candidates leave g_vecSkillChain only when the first target is chosen; the
// later ones (and the ones beyond the reach) are set to NULL.
DWORD SkillArea_CollectChain(CGObjChar* pCaster, CGObjChar* pTarget, const CSkillData* pSkill,
                             BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag)
{
    CGObj* pCasterObj = GObj_Cast(pCaster);
    SkillTargetVector& vec = TargetsOf(pTargetBlock);
    int nCount = (int)pArea->dwMaxCount;
    g_vecSkillChain.erase(g_vecSkillChain.begin(), g_vecSkillChain.end());
    BYTE byShare = (BYTE)(100 - (BYTE)pArea->dw10);
    float fReach = (float)((double)(nCount + 1) * (double)pArea->dwRadius);
    if (fReach > 450.0)
        fReach = 450.0f;
    BOOL bParty = FALSE;
    DWORD dwFlags = pArea->dwFlags;
    if (dwFlags == 4 || dwFlags == 5)
    {
        if (dwFlags & SKILL_AREA_CASTER)
            g_vecSkillChain.push_back(pCaster);
        // BUG(GS-1331): the party pointer (+0x1CB8) is read for any caster.
        BYTE* pParty = GObjPC_GetParty(pCaster);
        if (pParty)
        {
            typedef std::list<BYTE*> PartyMemberList;
            PartyMemberList& members = *(PartyMemberList*)(pParty + 0x14);
            for (PartyMemberList::iterator it = members.begin(); it != members.end(); ++it)
            {
                CGObjChar* pMember = (CGObjChar*)Game_FindPCByJID(*(DWORD*)(*it + 4));
                if (pMember && pMember != pCaster && pMember != pTarget
                    && GObj_Cast(pMember)->GetLifeState() == 1)
                {
                    g_vecSkillChain.push_back(pMember);
                }
            }
        }
    }
    else
    {
        if (!pTarget)
            return dwFlags;
        if (vec.size() > 1)
            return (DWORD)vec.size();
        GOBJ_PLACE place = *PlaceOf(GObj_Cast(pTarget));
        SkillCells_Reserve();
        GOBJ_POSITION pos;
        Map_CollectCells(&g_vecSkillCells, &place, (const DWORD*)pCasterObj->GetWorldID(&pos),
                         fReach);
        for (DWORD i = 0; !g_vecSkillCells.empty() && i < g_vecSkillCells.size(); ++i)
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
                if (pObj == GObj_Cast(pTarget) || pObj->GetLifeState() != 1)
                    continue;
                if (pObj == pCasterObj && pTarget != pCaster)
                {
                    if (dwFlags & SKILL_AREA_CASTER)
                        g_vecSkillChain.push_back((CGObjChar*)pObj);
                    continue;
                }
                if (IsChainCandidate(pCaster, (CGObjChar*)pObj, pSkill, dwFlags, &bParty))
                    g_vecSkillChain.push_back((CGObjChar*)pObj);
            }
            if (!(dwFlags & SKILL_AREA_OBJECTS))
                continue;
            for (DWORD n = 0; n < dwObjs; ++n, ++itObj)
            {
                CGObj* pObj = itObj->second;
                if (!pObj->IsChar() || pObj == pCasterObj || pObj == GObj_Cast(pTarget)
                    || pObj->GetLifeState() != 1 || pObj->GetRefObjID() == g_dwAutoMobRefObjID
                    || pObj->IsSilkPet())
                {
                    continue;
                }
                BOOL bRel;
                if (SkillData_589D20(pSkill))
                {
                    bRel = pCaster->m_SkillBlock.IsAttackableTarget((CGObjChar*)pObj);
                }
                else
                {
                    if (!SkillData_Get3D0(pSkill))
                        continue;
                    bRel = pObj->IsMonster();
                }
                if (bRel)
                    g_vecSkillChain.push_back((CGObjChar*)pObj);
            }
        }
    }

    if (SkillData_Ptr(pSkill, SKILLPTR_eshp) && !pTarget)
    {
        // The first target: the lowest HP rate within the radius of the caster.
        if (g_vecSkillChain.empty())
            return 0;
        std::sort(g_vecSkillChain.begin(), g_vecSkillChain.end(), SkillArea_HasLowerHPRate);
        std::vector<CGObjChar*>::iterator it = g_vecSkillChain.begin();
        for (;; ++it)
        {
            if (it == g_vecSkillChain.end())
                return 0;
            float fSquare = OffsetSquare(GObj_Cast(*it), pCasterObj);
            if ((double)pArea->dwRadius >= sqrt((double)fSquare))
                break;
        }
        pTarget = *it;
        g_vecSkillChain.erase(it);
        PushTarget(vec, GObj_Cast(pTarget), byFlag, 100);
    }
    if (!pTarget)
        return 0;

    // Every further target is the nearest candidate to the first one.
    for (int n = 0; n < nCount - 1; ++n)
    {
        float fBest = 10000.0f;
        std::vector<CGObjChar*>::iterator itEnd = g_vecSkillChain.end();
        std::vector<CGObjChar*>::iterator itBest = itEnd;
        for (std::vector<CGObjChar*>::iterator it = g_vecSkillChain.begin(); it != itEnd; ++it)
        {
            if (!*it)
                continue;
            float fDistance = (float)sqrt((double)OffsetSquare(GObj_Cast(*it),
                                                               GObj_Cast(pTarget)));
            if (fReach >= (double)fDistance)
            {
                if ((double)pArea->dwRadius >= fDistance && fBest > fDistance)
                {
                    fBest = fDistance;
                    itBest = it;
                }
            }
            else
            {
                *it = NULL;
            }
        }
        if (itBest == g_vecSkillChain.end())
            return 0;
        AddTarget(vec, GObj_Cast(*itBest), byFlag, &byShare, pArea);
        *itBest = NULL;
    }
    return 0;
}

// sub_58CA60. eax after the member loop: what the iterator increment (sub_550400) left (the
// address of the local iterator); 0 here.
DWORD SkillArea_CollectSquad(CGObjChar* pCaster, CGObjChar* pTarget, const CSkillData* pSkill,
                             BYTE* pTargetBlock, const SKILL_AREA* pArea, BYTE byFlag)
{
    DWORD dwResult = (DWORD)GObj_Cast(pCaster)->IsMonster();
    if (!dwResult || !pTarget)
        return dwResult;
    SkillTargetVector& vec = TargetsOf(pTargetBlock);
    vec.clear();
    if (pArea->dwFlags & SKILL_AREA_CASTER)
        PushTarget(vec, GObj_Cast(pCaster), byFlag, 100);
    DWORD dwTargetID = GObj_Cast(pTarget)->m_dwGameID;
    AI::CSquad* pSquad = (AI::CSquad*)SkillOwnerMap_Find(
        (BYTE*)GetSingleton_CGameAI()->m_pSquadManager, dwTargetID);
    if (!pSquad)
        return 0;
    DWORD dwCount = (DWORD)pSquad->m_mapMember.size();
    if (!dwCount)
        return (DWORD)(DWORD_PTR)&pSquad->m_mapMember;
    std::map<DWORD, AI::CTactics*>::iterator it = pSquad->m_mapMember.begin();
    for (DWORD n = 0; n < dwCount; ++n, ++it)
    {
        CGObjChar* pMember = it->second->m_pOwner;
        if (pMember != pCaster && GObj_Cast(pMember)->IsMonster())
            PushTarget(vec, GObj_Cast(pMember), byFlag, 100);
    }
    return 0;
}

// 0xC63F60 + 4 * kind; the DWORD before kind 1 is the value 1 (not a function).
const PFN_SKILL_AREA_COLLECT g_apfnSkillAreaCollect[8] =
{
    NULL,
    SkillArea_CollectAroundCaster,          // 1 sub_58A020
    SkillArea_CollectAroundTarget,          // 2 sub_58A7C0
    SkillArea_CollectLine,                  // 3 sub_58B160
    SkillArea_CollectLineToTarget,          // 4 sub_58B870
    SkillArea_CollectParty,                 // 5 sub_58BEF0
    SkillArea_CollectChain,                 // 6 sub_58C170
    SkillArea_CollectSquad,                 // 7 sub_58CA60
};

// sub_58CB70. A kind of 0 is asserted and still called (the DWORD 1 at 0xC63F60).
WORD SkillArea_CollectTargets(CGObjChar* pCaster, BYTE* pTargetBlock, const CSkillData* pSkill,
                              const SKILL_AREA* pArea, BYTE byFlag)
{
    if (pArea->dw04 > 7)
        BSAssertFail();
    if (!pSkill)
        return 0x3006;
    *(DWORD*)(pTargetBlock + 0x14) = 0;
    CGObjChar* pTarget = NULL;
    SkillTargetVector& vec = TargetsOf(pTargetBlock);
    if (!vec.empty())
    {
        CGObjChar* pObj = Game_FindObjectByID(vec[0].dwGameID);
        if (pObj && GObj_Cast(pObj)->IsChar())
        {
            pTarget = pObj;
            *(DWORD*)(pTargetBlock + 0x14) = GObj_Cast(pObj)->m_dwGameID;
        }
    }
    int nKind = (int)pArea->dw04;
    if (nKind != 5 && nKind != 6)
    {
        if (pArea->dwFlags == 4 || pArea->dwFlags == 5)
            nKind = 5;
    }
    if (pCaster && GObj_Cast(pCaster)->IsPC() == 1)
    {
        DWORD dwSkillID = SkillData_GetID(pSkill);
        if (pCaster->m_SkillBlock.m_dwLastSkillID != dwSkillID)
            pCaster->m_SkillBlock.m_dwLastSkillID = dwSkillID;
    }
    if (nKind <= 0)
        BSAssertFail();
    // BUG(GS-1330): nKind 0 calls the DWORD 1 before the table.
    g_apfnSkillAreaCollect[nKind](pCaster, pTarget, pSkill, pTargetBlock, pArea, byFlag);
    return 0;
}
