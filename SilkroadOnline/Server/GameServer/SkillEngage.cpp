#include "GameServer/SkillEngage.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefRecords.h"
#include "ServerCommon/ReferenceData.h"         // CReferenceData::FindRefObj, m_mapSkill
#include "GameServer/AINest.h"                  // RefTypeID_IsMobTID4_4
#include "GameServer/GameMath.h"                // Region_IsNear, Region_GetOffset
#include "GameServer/GameRefDataLookup.h"       // GameReferenceData_FindAA4Record
#include "GameServer/GameServerExtern.h"        // Game_FindObjectByID
#include "GameServer/GCharAutoCommandActor.h"   // GObjChar_GetWeaponTypeID
#include "GameServer/GCharSkillBlock.h"
#include "GameServer/GameWorldExtern.h"         // g_pCC387C, GObj_Place
#include "GameServer/GItem.h"
#include "GameServer/GItemEquip.h"              // GObjPC_IsInFreeBattleTeam
#include "GameServer/GItemExpendable.h"         // GameObjIDAllocator_CanSee
#include "GameServer/GItemExpendableUse.h"      // GObjPC_4E4D00
#include "GameServer/GObjChar.h"
#include "GameServer/GObjCOS.h"
#include "GameServer/GObjMob.h"                 // CGObjMob::SetSummoned
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Basic.h"            // GObjChar_GetSlot7TypeID, GObjChar_GetArmorTypeID
#include "GameServer/GObjPC_Calls.h"            // GObjPC_CheckSiegeWeaponAuthority
#include "GameServer/GObjPCState.h"             // GObjPC_GetRelationMask ...
#include "GameServer/MsgBlock.h"                // CMsgBlock::GetObjLayerObjs
#include "GameServer/GSkillObject.h"            // Map_CollectCells, g_vecSkillCells
#include "GameServer/ObjRelation.h"
#include "GameServer/SkillAction.h"             // GObjRelationMgr_NewRelation
#include "GameServer/SkillAttack.h"             // SkillAttack_ApplyHitResult
#include "GameServer/SkillData.h"
#include "GameServer/SkillGlobal.h"
#include "GameServer/TradeMgr.h"                // Trs_PostWaitResponse

// 0xC82624 (AISkill.cpp): the skill traces are logged.
extern DWORD g_bLogDeadSkill;

namespace
{

inline const RefSkill* Row(const CSkillData* pSkill)
{
    return reinterpret_cast<const RefSkill*>(pSkill);
}
inline const DWORD* Ptr(const CSkillData* pSkill, int nOffset)
{
    return SkillData_Ptr(pSkill, nOffset);
}
inline CGObj* Obj(CGObjChar* pChar)
{
    return GObj_Cast(pChar);
}
// The code name of a character's reference object (record +0x18 -> +0x14).
inline const char* CodeNameOf(CGObjChar* pChar)
{
    const RefObjCommon* pRef =
        *(const RefObjCommon* const*)((const BYTE*)Obj(pChar)->m_pRecord + 0x18);
    return pRef->CodeName128.c_str();
}
// The party of a player (+0x1CB8).
inline void* PartyOf(CGObjChar* pChar)
{
    return ((CGObjPC*)pChar)->m_pParty;
}
// The owner of a COS (+0x1CD8).
inline CGObjChar* COSOwnerOf(CGObjChar* pChar)
{
    return ((CGObjCOS*)pChar)->m_pOwner;
}

// The 8-byte targets (vector +0x3C) and the 14-byte positions (vector +0x4C) of a target block.
inline Skill::sSkillPreEngageData* Targets(BYTE* pTarget)
{
    return (Skill::sSkillPreEngageData*)pTarget;
}

// sub_58CC70's relation test of a player caster against a player (or a COS owner) target.
// 0 to go on, else the error.
WORD CheckPKRelation(CGObjChar* pChar, CGObjChar* pTarget, const CSkillData* pSkill)
{
    CGObjChar* pOther = pTarget;
    if (Obj(pTarget)->IsCOS() && COSOwnerOf(pTarget))
        pOther = COSOwnerOf(pTarget);
    DWORD dwLastSelf;
    DWORD dwLastOther;
    BYTE byMaskSelf = GObjPC_GetRelationMask((CGObjPC*)pChar, &dwLastSelf);
    BYTE byMaskOther = GObjPC_GetRelationMask((CGObjPC*)pOther, &dwLastOther);
    int nRelation =
        GObjPC_GetCommonRelation(byMaskSelf, byMaskOther, (CGObjPC*)pChar, (CGObjPC*)pOther);
    if (GObjPC_GetPartyID(Obj(pOther)) == GObjPC_GetPartyID(Obj(pChar))
        && GObjPC_GetPartyID(Obj(pOther)))
    {
        return 0;
    }
    if (GObjPC_CanAttackInRelation(nRelation, (CGObjPC*)pChar, (CGObjPC*)pOther, 1))
    {
        if (!SkillData_589D20(pSkill))
            return 0x3006;
    }
    else if (nRelation == 16)
    {
        if (dwLastOther == 8)
        {
            if (dwLastSelf == 8)
            {
                if (!SkillData_589D20(pSkill))
                    return 0x3006;
                return 0;
            }
            if (!SkillData_589D20(pSkill))
                return 0x3006;
            return 0;
        }
    }
    else if (SkillData_589D20(pSkill))
    {
        return 0x3006;
    }
    if (dwLastOther == dwLastSelf)
        return 0;
    if (!SkillData_589D20(pSkill))
        return 0x3006;
    return 0;
}

} // namespace

// sub_58CC70 (__cdecl). The target vector is walked with checked iterators (Xinvarg / Xran).
// The relation part reads the out values of GObjPC_GetRelationMask in the binary's order.
WORD Skill_CheckTargets(CGObjChar* pChar, BYTE* pTarget, const CSkillData* pSkill)
{
    if (!pSkill)
        return 0x3003;
    Skill::sSkillPreEngageData* pBlock = Targets(pTarget);
    if (pBlock->byFlag & 1)
    {
        if (pBlock->vecTargets.empty())
            return 0x3006;
        DWORD dwSleepSource = 0;
        if (pChar->m_AbnormalStatus.m_dwMask & 0x200)
        {
            sGCharAbnormalStatus status(pChar->m_AbnormalStatus.m_aStatus[9]);
            if (status.byActive)
                dwSleepSource = status.dwCasterID;
        }
        for (std::vector<SKILLOBJ_TARGET>::iterator it = pBlock->vecTargets.begin();
             it != pBlock->vecTargets.end(); ++it)
        {
            DWORD dwTargetID = it->dwGameID;
            CGObjChar* pTargetChar = Game_FindObjectByID(dwTargetID);
            if (!pTargetChar || Obj(pTargetChar)->IsSilkPet())
                return 0x3006;
            WORD wTargetRegion;
            WORD wCharRegion;
            const WORD* pTargetRegion = Obj(pTargetChar)->GetRegionID(&wTargetRegion);
            const WORD* pCharRegion = Obj(pChar)->GetRegionID(&wCharRegion);
            if (!Region_IsNear(pCharRegion, pTargetRegion))
                return 0x3006;
            if (!Obj(pTargetChar)->IsChar())
            {
                if (Row(pSkill)->Target_Required && Row(pSkill)->TargetType_Animal)
                    return 0x3006;
                continue;
            }
            if (dwSleepSource == dwTargetID)
                return 0x3006;
            if (!Row(pSkill)->TargetEtc_SelectDeadBody)
            {
                if (!Ptr(pSkill, SKILLPTR_resu)
                    && (Obj(pTargetChar)->GetLifeState() == 2
                        || Obj(pTargetChar)->GetLifeState() == 3))
                {
                    return 0x3006;
                }
                if (Obj(pTargetChar)->IsSiegeStruct())
                {
                    if (GObjChar_Slot405(pTargetChar))
                        return 0x3006;
                    if (Obj(pChar)->IsPC() == 1)
                    {
                        DWORD dwSkillID = (DWORD)Row(pSkill)->ID;
                        if (pChar->m_SkillBlock.GetBasicAttackSkillID() != dwSkillID
                            && !Row(pSkill)->TargetType_Building)
                        {
                            return 0x3006;
                        }
                        pChar->m_SkillBlock.m_dwLastSkillID = dwSkillID;
                    }
                    if (!Obj(pTargetChar)->IsSiegeStructType6()
                        && !Obj(pTargetChar)->IsSiegeStructType5()
                        && !Obj(pTargetChar)->GetCurHP())
                    {
                        return 0x3006;
                    }
                }
                else if (Obj(pTargetChar)->IsSiegeObjectType2() == 1
                         && Obj(pChar)->IsPC() == 1)
                {
                    DWORD dwSkillID = (DWORD)Row(pSkill)->ID;
                    if (pChar->m_SkillBlock.GetBasicAttackSkillID() != dwSkillID)
                        return 0x3006;
                    pChar->m_SkillBlock.m_dwLastSkillID = dwSkillID;
                }
            }
            if (SkillData_589D20(pSkill))
            {
                DWORD dwError = 0;
                if (!pChar->CheckAttackable((int)(DWORD_PTR)pTargetChar, 0,
                                            (int)(DWORD_PTR)&dwError))
                {
                    return (WORD)dwError;
                }
            }
            if (!Skill_IsValidTarget(pChar, pTargetChar, pSkill))
                return 0x3006;
            if (pChar->m_AbnormalStatus.m_dwMask & 0x200)
            {
                sGCharAbnormalStatus status(pChar->m_AbnormalStatus.m_aStatus[9]);
                if (Game_FindObjectByID(status.dwCasterID) == pTargetChar)
                    return 0x3006;
            }
            BYTE* pAction1E8 = (BYTE*)pChar->m_SkillBlock.m_pAction1E8;
            if (pAction1E8 && *(DWORD*)(*(BYTE**)(pAction1E8 + 0x18) + 0x28) != dwTargetID)
                return 0x3006;
            if (Obj(pTargetChar)->IsCOS() && !COSOwnerOf(pTargetChar))
                BSAssertFail();
            if (Obj(pTargetChar)->IsPC() || (Obj(pTargetChar)->IsCOS() && COSOwnerOf(pTargetChar)))
            {
                if (Obj(pChar)->IsPC() && pChar != pTargetChar && !pChar->IsGM())
                {
                    WORD wError = CheckPKRelation(pChar, pTargetChar, pSkill);
                    if (wError)
                        return wError;
                }
                // 'resu': the target's level must not exceed its first value.
                const DWORD* pResu = Ptr(pSkill, SKILLPTR_resu);
                if (pResu && Obj(pChar)->IsPC() && *pResu
                    && (DWORD)Obj(pTargetChar)->GetLevel() > *pResu)
                {
                    return 0x3012;
                }
            }
            const DWORD* pReqa = Ptr(pSkill, SKILLPTR_reqa);
            if (pReqa && Obj(pTargetChar)->GetMotionState() != 8
                && !(pTargetChar->m_AbnormalStatus.m_dwMask & *pReqa))
            {
                return 0x3006;
            }
            const BYTE* pReqc = (const BYTE*)Ptr(pSkill, SKILLPTR_reqc);
            if (pReqc)
            {
                if ((pReqc[0] & 1) && Obj(pTargetChar)->GetMotionState() != 8)
                    return 0x3006;
                if ((*(const BYTE*)Ptr(pSkill, SKILLPTR_reqc) & 8)
                    && GObjPC_GetPartyID(Obj(pChar)) != GObjPC_GetPartyID(Obj(pTargetChar)))
                {
                    return 0x3006;
                }
            }
            const DWORD* pMsch = Ptr(pSkill, SKILLPTR_msch);
            if (pMsch && pMsch[0] == 2)
            {
                if (Obj(pTargetChar)->IsPC())
                {
                    CGItem* pItem = pTargetChar->GetInventoryItem(8);
                    if (pItem && GObj_Cast(pItem)->IsJobSuit())
                        return 0x3039;
                    if (GObjPC_IsInFreeBattleTeam((CGObjPC*)pTargetChar))
                        return 0x3039;
                }
                if (Ptr(pSkill, SKILLPTR_msch)[1] < (DWORD)Obj(pTargetChar)->GetLevel())
                    return 0x3035;
                if (Obj(pTargetChar)->IsPC()
                    && (pTargetChar->IsGM() || Obj(pTargetChar)->m_pLifeState[0x0C] == 2))
                {
                    return 0x3039;
                }
            }
            if (Ptr(pSkill, SKILLPTR_lnks))
            {
                WORD wError = pChar->m_SkillBlock.CheckPartyLink(pSkill, pTargetChar);
                if (wError)
                    return wError;
            }
            if (pChar == pTargetChar && pChar->m_SkillBlock.m_pCasting)
            {
                BYTE* pParams = *(BYTE**)((BYTE*)pChar->m_SkillBlock.m_pCasting + 0x18);
                if (!pParams)
                    return 0x3009;
                if (*(const CSkillData**)(pParams + 8) == pSkill)
                    goto NextTarget;
            }
            if (!pTargetChar->m_SkillBlock.CanApplyBuff(pSkill, pChar))
                return 0x300C;
NextTarget:
            if (Obj(pTargetChar)->IsMonster())
            {
                if (Ptr(pSkill, SKILLPTR_ca) && Obj(pTargetChar)->GetMonsterClass())
                    return 0x3033;
                if (Ptr(pSkill, SKILLPTR_mcap))
                {
                    if (Obj(pTargetChar)->GetMonsterClass())
                        return 0x3033;
                    const BYTE* pRef =
                        *(const BYTE* const*)((const BYTE*)Obj(pTargetChar)->m_pRecord + 0x18);
                    if (!pRef)
                        return 0x3006;
                    WORD wTypeID = *(const WORD*)(pRef + 0x80);
                    if (AI::RefTypeID_IsMobTID4_4(&wTypeID))
                        return 0x3006;
                    if (TypeID_Is1_2_1_2(&wTypeID))
                        return 0x3006;
                    if (TypeID_Is1_2_1_3(&wTypeID))
                        return 0x3006;
                    if (*Ptr(pSkill, SKILLPTR_mcap) < (DWORD)pRef[0x198])
                        return 0x3035;
                }
            }
        }
    }
    if (pBlock->byFlag & 2)
    {
        if (pBlock->vecPos.empty())
            return 0x3006;
    }
    return 0;
}

// sub_58D480 (__cdecl). The two results are kept apart: a (var_18) for the 'reqi' checks and b
// (var_14) for the weapon kinds; b wins unless it is 0.
WORD Skill_CheckWeapon(CGObjChar* pChar, const CSkillData* pSkill)
{
    if (!Obj(pChar)->IsPC())
        return 0;
    WORD wErrorA = 0;
    WORD wErrorB = 0;
    WORD wWeapon = 0;
    const DWORD* const* ppReqi = (const DWORD* const*)((const BYTE*)pSkill + SKILLPTR_reqi);
    if (ppReqi[0])
    {
        WORD wSlot7;
        GObjChar_GetSlot7TypeID(&wSlot7, pChar);
        GObjChar_GetWeaponTypeID(&wWeapon, pChar);
        BOOL bMatched = FALSE;
        int nMatchCount = 0;
        int i = 0;
        for (; i < 5; ++i)
        {
            const DWORD* pReq = ppReqi[i];
            if (!pReq || bMatched)
                break;
            switch (pReq[0])
            {
            case 1:
            case 2:
            case 3:
            case 9:
            case 10:
            case 11:
                if (pReq[1])
                {
                    WORD wArmor;
                    GObjChar_GetArmorTypeID((int)pReq[1], pChar, &wArmor);
                    if ((DWORD)(wArmor >> 11) == pReq[1] && ((CGObjPC*)pChar)->vf400(pReq[1]))
                    {
                        wErrorA = 0;
                        bMatched = TRUE;
                    }
                }
                else
                {
                    for (int n = 1;;)
                    {
                        WORD wArmor;
                        GObjChar_GetArmorTypeID(n, pChar, &wArmor);
                        if (pReq[0] != (DWORD)((wArmor >> 7) & 0x0F))
                        {
                            wErrorA = 0;
                            break;
                        }
                        if (!((CGObjPC*)pChar)->vf400(n))
                        {
                            bMatched = FALSE;
                            wErrorA = 0x300F;
                            break;
                        }
                        bMatched = TRUE;
                        if (++n > 6)
                            break;
                    }
                }
                break;
            case 4:
                if ((DWORD)(wSlot7 >> 11) == pReq[1])
                {
                    if (((CGObjPC*)pChar)->vf399())
                    {
                        wErrorA = 0;
                        bMatched = TRUE;
                    }
                    else
                    {
                        bMatched = FALSE;
                        wErrorA = 0x300F;
                    }
                }
                break;
            case 6:
                if ((DWORD)(wWeapon >> 11) == pReq[1])
                {
                    if (pChar->vf372())
                    {
                        wErrorA = 0;
                        bMatched = TRUE;
                    }
                    else
                    {
                        bMatched = FALSE;
                        wErrorA = 0x300F;
                    }
                }
                break;
            case 14:
                if (pReq[1] == 1)
                {
                    CGItem* pItem = pChar->GetAvatarInventoryItem(4);
                    if (pItem && GItem_IsAvatarPeriodValid(pItem))
                        bMatched = TRUE;
                }
                break;
            default:
                break;
            }
            if (Ptr(pSkill, SKILLPTR_reqn))
            {
                if (!bMatched)
                    goto Failed;
                bMatched = FALSE;
                ++nMatchCount;
            }
        }
        if ((i < 5 && nMatchCount && nMatchCount == i) || bMatched)
            goto Compare;
Failed:
        if (wErrorA)
            return wErrorA;
        return 0x300D;
    }
    if (Row(pSkill)->ReqCast_Weapon1 == 0xFF && Row(pSkill)->ReqCast_Weapon2 == 0xFF)
        return 0;
    {
        BYTE byKind = (BYTE)((*GObjChar_GetWeaponTypeID(&wWeapon, pChar) >> 11) & 0x1F);
        if (!byKind)
            byKind = 1;
        const BYTE* pReqWeapon = &Row(pSkill)->ReqCast_Weapon1;
        int k = 0;
        for (; k < 2; ++k)
        {
            if (pReqWeapon[k] != 0xFF && pReqWeapon[k] == byKind)
                break;
        }
        if (k == 2)
            wErrorB = 0x300D;
        else if (byKind == 16)
            GObjPC_CheckSiegeWeaponAuthority((CGObjPC*)pChar, &wErrorB);
    }
    if (!pChar->vf372())
        return 0x300F;
Compare:
    if (wErrorB == wErrorA)
        return wErrorB;
    if (!wErrorB)
        return wErrorA;
    return wErrorB;
}

// sub_58D7A0
BOOL Skill_IsValidTarget(CGObjChar* pChar, CGObjChar* pTarget, const CSkillData* pSkill)
{
    const RefSkill* pRow = Row(pSkill);
    if (pRow->TargetGroup_DontCare || !Obj(pChar)->IsPC())
        return TRUE;
    if (Obj(pTarget)->IsNPCNPC()
        || ((pRow->TargetGroup_Ally || pRow->TargetGroup_Party) && !Obj(pTarget)->IsPC())
        || (!pRow->TargetGroup_Self && pChar == pTarget)
        || (pRow->TargetEtc_SelectDeadBody && Obj(pTarget)->GetLifeState() == 1))
    {
        return FALSE;
    }
    if (pRow->TargetGroup_Enemy_M)
    {
        if (!pRow->TargetGroup_Enemy_P && Obj(pTarget)->IsPC())
            return FALSE;
    }
    else if (Obj(pTarget)->IsMonster())
    {
        return FALSE;
    }
    if (pRow->TargetGroup_Enemy_P && !pRow->TargetGroup_Enemy_M && !Obj(pTarget)->IsPC())
        return FALSE;
    if (!pRow->TargetGroup_Ally && !pRow->TargetGroup_Self && pRow->TargetGroup_Party)
    {
        if (!PartyOf(pChar) || !PartyOf(pTarget))
            return FALSE;
        if (GObjPC_GetPartyID(Obj(pChar)) != GObjPC_GetPartyID(Obj(pTarget)))
            return FALSE;
    }
    return Obj(pTarget)->GetMotionState() != 8 || Ptr(pSkill, SKILLPTR_da);
}

namespace
{

// The three boss skills that a sleeping caster may still use.
const char* const s_apszSleepSkill[3] =
{
    "MSKILL_SD_HAROERIS_ATTACK04",
    "MSKILL_SD_SETH_ATTACK04",
    "MSKILL_SD_SETH_ATTACK10",
};

// sub_404CA0 (asserts) + sub_46C1F0 on the skill map +0x888 of the reference data: NULL for an
// unknown ID.
const CSkillData* FindRefSkill(DWORD dwSkillID)
{
    const CReferenceData::RefSkillMap& skills =
        reinterpret_cast<CReferenceData*>(GetSingleton_CGameReferenceData())->m_mapSkill;
    CReferenceData::RefSkillMap::const_iterator it = skills.find(dwSkillID);
    return it == skills.end() ? NULL : reinterpret_cast<const CSkillData*>(it->second);
}

// The distance between the places of two objects across their regions (the x87 sum of the
// squares stored as a float, then sqrtf).
double DistanceBetween(CGObj* pObj, CGObj* pFrom)
{
    const GOBJ_PLACE& placeObj = *(const GOBJ_PLACE*)((const BYTE*)pObj + 0x7C);
    const GOBJ_PLACE& placeFrom = *(const GOBJ_PLACE*)((const BYTE*)pFrom + 0x7C);
    float vTo[3];
    float vFrom[3];
    vTo[0] = placeObj.x;
    vTo[1] = placeObj.y;
    vTo[2] = placeObj.z;
    vFrom[0] = placeFrom.x;
    vFrom[1] = placeFrom.y;
    vFrom[2] = placeFrom.z;
    WORD wObjRegion;
    WORD wFromRegion;
    const WORD* pObjRegion = pObj->GetRegionID(&wObjRegion);
    const WORD* pFromRegion = pFrom->GetRegionID(&wFromRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, vTo, vFrom, pFromRegion, pObjRegion);
    float fSquare = vOffset[0] * vOffset[0] + vOffset[1] * vOffset[1] + vOffset[2] * vOffset[2];
    return (double)sqrtf(fSquare);
}

// The 'qest' test of sub_58D8F0: no skill object nearer than efr3[2] and no monster nearer than
// five times that (the cells within 5 * efr3[2]). 0, 0x3037 or 0x3038.
WORD CheckQuestSkillArea(CGObjChar* pChar, const CSkillData* pSkill)
{
    SkillCells_Reserve();
    float fRange = (float)((double)Ptr(pSkill, SKILLPTR_efr3)[2] * 5.0);
    GOBJ_POSITION pos;
    Map_CollectCells(&g_vecSkillCells, &GObj_Place(Obj(pChar)),
                     (const DWORD*)Obj(pChar)->GetWorldID(&pos), fRange);
    for (DWORD i = 0; !g_vecSkillCells.empty() && i < g_vecSkillCells.size(); ++i)
    {
        CMsgBlock* pCell = (CMsgBlock*)g_vecSkillCells[i];
        if (!pCell)
            continue;
        LayerObjMap::iterator it;
        DWORD dwCount;
        pCell->GetObjLayerObjs(Obj(pChar), &it, &dwCount);
        for (DWORD n = 0; n < dwCount; ++n, ++it)
        {
            CGObj* pObj = it->second;
            if (!pObj)
                continue;
            if (pObj->IsSkillObject())
            {
                double dDist = DistanceBetween(pObj, Obj(pChar));
                if ((double)Ptr(pSkill, SKILLPTR_efr3)[2] > dDist)
                    return 0x3037;
            }
            else if (pObj->IsMonster())
            {
                double dDist = DistanceBetween(pObj, Obj(pChar));
                if ((double)(Ptr(pSkill, SKILLPTR_efr3)[2] * 5) > dDist)
                    return 0x3038;
            }
        }
    }
    return 0;
}

// The sleep / stone / stun states of sub_58D8F0 (not for target flags 0x20): TRUE when the cast
// is cancelled (0x3009). A sealing stone ("MOB_RM_SEALSTONE" in the code name) ignores the
// states 0x40 / 0x4041.
BOOL IsCastStoppedByState(CGObjChar* pChar, const CSkillData* pSkill, BOOL bSleepSkill)
{
    DWORD dwMask = pChar->m_AbnormalStatus.m_dwMask;
    if ((dwMask & 0x40) && !bSleepSkill && !Ptr(pSkill, SKILLPTR_nmf))
    {
        if (g_bLogDeadSkill)
        {
            LogPrintf(0x3000000,
                      "CheckSkillPreEngageCondition() -- Skill Cancel (Sleep)  [target:%s]",
                      CodeNameOf(pChar));
        }
        if (!strstr(Obj(pChar)->GetCodeName(), "MOB_RM_SEALSTONE"))
            return TRUE;
    }
    if (pChar->m_SkillBlock.m_dw214)
    {
        if (g_bLogDeadSkill)
        {
            LogPrintf(0x3000000,
                      "CheckSkillPreEngageCondition() -- Skill Cancel (StoneSkill)  [target:%s]",
                      CodeNameOf(pChar));
        }
        return TRUE;
    }
    if ((pChar->m_AbnormalStatus.m_dwMask & 0x4041) && !Ptr(pSkill, SKILLPTR_nmf))
    {
        if (!strstr(Obj(pChar)->GetCodeName(), "MOB_RM_SEALSTONE"))
            return TRUE;
    }
    return FALSE;
}

} // namespace

// CheckSkillPreEngageCondition_2 (0x58D8F0): the checks run in the binary's order; each error
// returns at once. The final 0 is "xor ax, ax" (the upper half of eax is a leftover).
WORD CheckSkillPreEngageCondition_2(CGObjChar* pChar, BYTE* pTarget, int nKind,
                                    const CSkillData* pSkill)
{
    CGCharSkillBlock* pBlock = &pChar->m_SkillBlock;
    if (!pSkill)
    {
        pSkill = FindRefSkill(Targets(pTarget)->dwSkillID);
        if (!pSkill)
            return 0x3003;
    }
    BOOL bSleepSkill = FALSE;
    for (int k = 0; k < 3; ++k)
    {
        const char* pszCode = Row(pSkill)->Basic_Code.c_str();
        int nConst = lstrlenA(s_apszSleepSkill[k]);
        int nCode = lstrlenA(pszCode);
        if (CompareStringA(0x400, 0x10001, pszCode, nCode, s_apszSleepSkill[k], nConst)
            == CSTR_EQUAL)
        {
            bSleepSkill = TRUE;
            break;
        }
    }
    if (Targets(pTarget)->byFlag != 0x20 && IsCastStoppedByState(pChar, pSkill, bSleepSkill))
        return 0x3009;
    if (Ptr(pSkill, SKILLPTR_rpkt) && pBlock->m_pAction1F8)
        return 0x3009;
    if (Ptr(pSkill, SKILLPTR_qest))
    {
        WORD wError = CheckQuestSkillArea(pChar, pSkill);
        if (wError)
            return wError;
    }

    // 'msch': the transformation (1: into the reference object of +0x20, 2: the job suit test).
    const DWORD* pMsch = Ptr(pSkill, SKILLPTR_msch);
    if (pMsch)
    {
        if (Obj(pChar)->GetBodyMode() == 1)
            return 0x3031;
        if (pMsch[0] == 1)
        {
            const RefObjChar* pRef = (const RefObjChar*)reinterpret_cast<CReferenceData*>(
                GetSingleton_CGameReferenceData())->FindRefObj(*(int*)(pTarget + 0x20));
            if (!pRef)
                return 0x3006;
            if (Obj(pChar)->GetLevel() < pRef->Lvl)
                return 0x3008;
            if (pChar->IsRiding() || pChar->m_AsyncJobMgr.FindJob(1)
                || Obj(pChar)->GetMotionState() == 4)
            {
                return 0x3009;
            }
        }
        else if (pMsch[0] == 2)
        {
            CGItem* pSuit = pChar->GetInventoryItem(8);
            if ((pSuit && GObj_Cast(pSuit)->IsJobSuit())
                || GObjPC_IsInFreeBattleTeam((CGObjPC*)pChar))
            {
                return 0x3039;
            }
        }
    }

    // 'hide': not on a body mode 1 (unless 'trap'); a player in life state +0x0D not at all.
    const DWORD* pHide = Ptr(pSkill, SKILLPTR_hide);
    if (pHide)
    {
        if (!Ptr(pSkill, SKILLPTR_trap) && Obj(pChar)->GetBodyMode() == 1)
            return 0x3031;
        if (Obj(pChar)->IsPC())
        {
            DWORD dwHide = *Ptr(pSkill, SKILLPTR_hide);
            if ((dwHide == 1 || dwHide == 2) && Obj(pChar)->m_pLifeState[0x0D])
                return 0x3028;
        }
    }

    // 'reqc': bit 4 HP at most 30 % ((double)0.3f), bit 0x10 target flag 0x10, bit 0x20 the
    // flag 0 of the skill block.
    const DWORD* pReqc = Ptr(pSkill, SKILLPTR_reqc);
    if (pReqc)
    {
        if (*(const BYTE*)pReqc & 4)
        {
            double dCurHP = (double)pChar->GetCurHP();
            if ((double)pChar->GetMaxHP() * 0.300000011920929 < dCurHP)
                return 0x3036;
        }
        DWORD dwReqc = *Ptr(pSkill, SKILLPTR_reqc);
        if ((dwReqc & 0x10) && !(Targets(pTarget)->byFlag & 0x10))
            return 0x3034;
        if ((dwReqc & 0x20) && !pBlock->IsFlag0Set())
            return 0x3032;
    }

    // The teleports: not while state 0x80 ('tele' / 'tel3') or with a shield ('tele' / 'tel2'
    // / 'tel3').
    if ((pChar->m_AbnormalStatus.m_dwMask & 0x80)
        && (Ptr(pSkill, SKILLPTR_tele) || Ptr(pSkill, SKILLPTR_tel3)))
    {
        return 0x3009;
    }
    if (pBlock->m_pShieldBuff
        && (Ptr(pSkill, SKILLPTR_tele) || Ptr(pSkill, SKILLPTR_tel2) || Ptr(pSkill, SKILLPTR_tel3)))
    {
        return 0x3009;
    }

    if (Obj(pChar)->IsPC() && (nKind & 1)
        && !((CGObjPC*)pChar)->m_Block1F40.IsSkillReady(pSkill, nKind & 0x80, 0))
    {
        return 0x3005;
    }
    if (Obj(pChar)->IsPC() && (Ptr(pSkill, SKILLPTR_ao) || Ptr(pSkill, SKILLPTR_pw)))
    {
        switch (Obj(pChar)->GetMotionState())
        {
        case 4:
        case 18:
        case 8:
        case 15:
        case 17:
            return 0x3009;
        }
        if (Obj(pChar)->IsPC() && Obj(pChar)->m_pLifeState[0x0E] == 1)
            return 0x3009;
    }

    if (nKind & 4)
    {
        WORD wError = Skill_CheckWeapon(pChar, pSkill);
        if (wError)
            return wError;
    }
    if (nKind & 8)
    {
        if (Row(pSkill)->Target_Required == 1)
        {
            WORD wError = Skill_CheckTargets(pChar, pTarget, pSkill);
            if (wError)
                return wError;
        }
        else
        {
            // A hurting skill without a target: only in a region that allows it (+0x128 ->
            // +0x10 -> BYTE +2), else 0x3009 ('qest') or 0x3018.
            if (SkillData_589D20(pSkill))
            {
                const DWORD* pQest = Ptr(pSkill, SKILLPTR_qest);
                if ((pQest || Row(pSkill)->Basic_Activity != 1)
                    && !(*(BYTE**)((BYTE*)Obj(pChar)->m_pRegion + 0x10))[2])
                {
                    return pQest ? 0x3009 : 0x3018;
                }
            }
            if (Obj(pChar)->IsPC() && (Targets(pTarget)->byFlag & 1))
                return 0x3006;
        }
    }

    // The costs: HP / MP plus their percentages of the maximum; a player's MP by parameter 141.
    if (nKind & 0x10)
    {
        int nHP = (WORD)Row(pSkill)->Consume_HP;
        int nMP = (WORD)Row(pSkill)->Consume_MP;
        if (Row(pSkill)->Consume_HPRatio)
        {
            nHP += (int)((double)pChar->GetMaxHP()
                         * ((double)(WORD)Row(pSkill)->Consume_HPRatio / 100.0));
        }
        if (Row(pSkill)->Consume_MPRatio)
        {
            nMP += (int)((double)pChar->GetMaxMP()
                         * ((double)(WORD)Row(pSkill)->Consume_MPRatio / 100.0));
        }
        if (Obj(pChar)->IsPC())
            nMP = (int)((double)pChar->GetParam(0x8D) / 100.0 * (double)nMP);
        if (nHP > 0 && pChar->GetCurHP() < nHP)
            return 0x3013;
        if (nMP > 0 && pChar->GetCurMP() < nMP)
            return 0x3004;
    }

    // The buff rules: a hidden caster in body mode 4, the links ('lnks' with 'efr3'), the
    // overlaps of a buff without a target.
    if (nKind & 2)
    {
        if (Obj(pChar)->GetBodyMode() == 4 && Ptr(pSkill, SKILLPTR_hide))
            return 0x300C;
        if (Ptr(pSkill, SKILLPTR_lnks))
        {
            if (Ptr(pSkill, SKILLPTR_efr3))
            {
                WORD wError = pBlock->CheckPartyLink(pSkill, NULL);
                if (wError)
                    return wError;
            }
        }
        else if (!Row(pSkill)->Target_Required && !pBlock->CanApplyBuff(pSkill, pChar))
        {
            return 0x300C;
        }
    }

    // 'cnsm': the ammunition of a player (TypeID 3 / 4 and the count).
    const DWORD* pCnsm = Ptr(pSkill, SKILLPTR_cnsm);
    if ((nKind & 0x20) && Obj(pChar)->IsPC() && pCnsm)
    {
        CGItem* pAmmo = GObjPC_GetAmmo((CGObjPC*)pChar);
        if (!pAmmo || !GObj_Cast(pAmmo)->IsBullet())
            return 0x300E;
        WORD wTypeID;
        if ((DWORD)((*GObj_Cast(pAmmo)->GetTID(&wTypeID) >> 7) & 0x0F) != pCnsm[0])
            return 0x300E;
        if (pCnsm[1] && (DWORD)(*GObj_Cast(pAmmo)->GetTID(&wTypeID) >> 11) != pCnsm[1])
            return 0x300E;
        if (GObjPC_GetAmmoCount((CGObjPC*)pChar) <= 0)
            return 0x300E;
    }

    // Every target must exist and be in sight of the caster.
    if ((nKind & 0x40) && Obj(pChar)->IsPC())
    {
        std::vector<SKILLOBJ_TARGET>& targets = Targets(pTarget)->vecTargets;
        if (targets.size())
        {
            GOBJ_PLACE placeOwn = GObj_Place(Obj(pChar));
            for (std::vector<SKILLOBJ_TARGET>::iterator it = targets.begin(); it != targets.end();
                 ++it)
            {
                CGObjChar* pObj = Game_FindObjectByID(it->dwGameID);
                if (!pObj)
                    return 0x3006;
                GOBJ_PLACE placeTarget = GObj_Place(Obj(pObj));
                if (!GameObjIDAllocator_CanSee(g_pCC387C, &placeOwn, &placeTarget, 0))
                    return 0x3010;
            }
        }
    }
    return 0;
}

// CheckSkillPreEngageCondition_2_wrap (0x58D8D0)
WORD CheckSkillPreEngageCondition_2_wrap(CSkillAction* pAction, CGObjChar* pChar, int nKind)
{
    return CheckSkillPreEngageCondition_2(pChar, SkillAction_Targets(pAction), (BYTE)nKind,
                                          SkillAction_GetSkill(pAction));
}

// EngageSkill (0x593540): the costs, the attack, the move of the parameter block's place and the
// objects of 'pw' / 'onff' / 'summ' (their blocks from the pools of sub_5AA330 / sub_5AA390 /
// sub_5AA3F0), the marks on the skill block, the relation of 'hntp' (+0x48C) and the
// three parts sub_594AC0 (on the COS owner for a COS with Target_Required) / sub_593F50 /
// SkillAction_AddParamStatus. eax: AddParamStatus's leftover; the callers ignore it.
void EngageSkill(CGObjChar* pChar, CSkillAction* pAction)
{
    if (g_bLogDeadSkill)
        LogPrintf(0x3000000, "EngageSkill() [target:%s]", CodeNameOf(pChar));
    BYTE* pParams = SkillAction_Params(pAction);
    const CSkillData* pSkill = *(const CSkillData**)(pParams + 8);
    pChar->ConsumeHpMp(*(DWORD*)(pParams + 0x10), *(DWORD*)(pParams + 0x14), 4);
    if (SkillAction_Params(pAction)[0x18] && Obj(pChar)->IsPC())
        GObjPC_4E4D00(pChar, -(int)SkillAction_Params(pAction)[0x18], 0);
    if (*(DWORD*)(pParams + 0x50))
    {
        SkillAttack_ApplyHitResult(SkillAction_Params(pAction), pChar,
                                   SkillAction_Targets(pAction));
    }
    if (*(DWORD*)(pParams + 0x54))
    {
        const BYTE* pPlace = *(const BYTE* const*)(pParams + 0x54);
        WORD wDestRegion = *(const WORD*)(pPlace + 6);
        float vDest[3];
        float vFrom[3];
        vDest[0] = (float)*(const int*)(pPlace + 8);
        vDest[1] = (float)*(const int*)(pPlace + 12);
        vDest[2] = (float)*(const int*)(pPlace + 16);
        const GOBJ_PLACE* pOwnPlace = (const GOBJ_PLACE*)((const BYTE*)Obj(pChar) + 0x7C);
        vFrom[0] = pOwnPlace->x;
        vFrom[1] = pOwnPlace->y;
        vFrom[2] = pOwnPlace->z;
        WORD wRegion;
        const WORD* pRegion = Obj(pChar)->GetRegionID(&wRegion);
        float vOffset[3];
        Region_GetOffset(vOffset, vDest, vFrom, pRegion, &wDestRegion);
        pChar->MoveBy(vOffset);
        pChar->m_SkillBlock.m_dw1D4 = 0;
    }
    if (Ptr(pSkill, SKILLPTR_pw))
    {
        *(BYTE**)(SkillAction_Params(pAction) + 0x5C) = SkillProtectionWallData_New();
        *(DWORD*)(*(BYTE**)(SkillAction_Params(pAction) + 0x5C) + 8) = Ptr(pSkill, SKILLPTR_pw)[1];
        pChar->m_SkillBlock.m_pShieldBuff = pAction;
        pChar->SetMotionState(17, 255, 0.0f);
    }
    if (Row(pSkill)->Param[0] == 3 && Row(pSkill)->Basic_Activity == 1 && Ptr(pSkill, SKILLPTR_att))
        pChar->m_SkillBlock.m_pLinkedAction = pAction;
    if (Ptr(pSkill, SKILLPTR_hitm) && SkillAction_Params(pAction)[0x20] == 2)
    {
        BYTE* pOld = (BYTE*)pChar->m_SkillBlock.m_pAction1E8;
        if (pOld)
            *(DWORD*)(pOld + 0x10) = 0;
        pChar->m_SkillBlock.m_pAction1E8 = pAction;
    }
    if (Ptr(pSkill, SKILLPTR_onff))
    {
        *(BYTE**)(SkillAction_Params(pAction) + 0x60) = SkillBuffOnOffData_New();
        *(DWORD*)(*(BYTE**)(SkillAction_Params(pAction) + 0x60) + 8) = GetTickCount();
    }
    if (Ptr(pSkill, SKILLPTR_summ))
    {
        *(BYTE**)(SkillAction_Params(pAction) + 0x64) = SkillHawkAttackData_New();
        *(DWORD*)(*(BYTE**)(SkillAction_Params(pAction) + 0x64) + 8) = GetTickCount();
        pChar->m_SkillBlock.m_pAction1E0 = pAction;
    }
    if (Ptr(pSkill, SKILLPTR_ssou) && Obj(pChar)->IsMonster())
        SkillEngage_SummonMonsters(pChar, pAction);
    if (Ptr(pSkill, SKILLPTR_hntp))
    {
        BYTE* pActionParams = SkillAction_Params(pAction);
        if (pActionParams[0x20] == 1)
        {
            BYTE* pLink = *(BYTE**)(pActionParams + 0x68);
            CGObjChar* pPartner = Game_FindObjectByID(*(DWORD*)(pLink + 0x10));
            if (pPartner)
            {
                CGObjRelation* pRelation = GObjRelationMgr_NewRelation(&pChar->m_RelationMgr);
                pRelation->Observe(pPartner, 1, -1);
                *(CGObjRelation**)(pLink + 0x38) = pRelation;
            }
        }
    }
    if (Obj(pChar)->IsPet() && Row(pSkill)->Target_Required)
    {
        CGObjChar* pOwner = COSOwnerOf(pChar);
        if (pOwner)
            SkillEngage_594AC0(pOwner, pAction, 0);
    }
    else
    {
        SkillEngage_594AC0(pChar, pAction, 0);
    }
    SkillEngage_ApplyEffects(pChar, pAction);
    SkillAction_AddParamStatus(pAction, pChar);
}

// ---------------------------------------------------------------------------------------------
// The effects of an engaged skill on its targets (sub_593F50).

namespace
{

typedef std::vector<SKILLOBJ_TARGET> SkillTargetVector;

// The experience a resurrection gives back: 'resu' +4 percent (half for a player in life state
// +0x0C 2) of the lost experience (+0x1CE0, its absolute value), rounded up past 0.000001
// (float arithmetic as the binary).
DWORD CalcResurrectionExp(CGObjChar* pTarget, const DWORD* pResu)
{
    float fRate = (float)((double)pResu[1] / 100.0);
    if (Obj(pTarget)->m_pLifeState[0x0C] == 2)
        fRate = (float)(fRate * 0.5);
    int nLost = (int)((CGObjPC*)pTarget)->m_dwLostExp;
    float fExp = (float)((double)abs(nLost) * fRate);
    DWORD dwExp = (DWORD)(__int64)fExp;
    float fFraction = (float)(fExp - (double)dwExp);
    if (fFraction > 0.000001f)
        ++dwExp;
    return dwExp;
}

} // namespace

// sub_593F50 (__cdecl): the target vector is walked with checked iterators in the binary
// (Xran / Xinvarg); plain iterators here. eax is a leftover; EngageSkill ignores it.
void SkillEngage_ApplyEffects(CGObjChar* pChar, CSkillAction* pAction)
{
    const CSkillData* pSkill = SkillAction_GetSkill(pAction);
    BYTE* pTarget = SkillAction_Targets(pAction);
    SkillTargetVector::iterator it;

    // 'mcap': a dead monster target gives the caster the item of the reference object.
    const DWORD* pMcap = Ptr(pSkill, SKILLPTR_mcap);
    if (pMcap)
    {
        const RefObjCommon* pItemRef = reinterpret_cast<CReferenceData*>(
            GetSingleton_CGameReferenceData())->FindRefObj((int)pMcap[1]);
        if (pItemRef)
        {
            SkillTargetVector& targets = Targets(SkillAction_Targets(pAction))->vecTargets;
            for (it = targets.begin(); it != targets.end(); ++it)
            {
                CGObjChar* pObj = Game_FindObjectByID(it->dwGameID);
                if (pObj && Obj(pObj)->IsMonster() && Obj(pObj)->GetLifeState() != 1)
                {
                    DWORD dwOwnerID = Obj(pChar)->m_dwGameID;
                    const char* pszCode = pItemRef->CodeName128.c_str();
                    pChar->ForceDropItem((DWORD)(DWORD_PTR)pszCode, 1, dwOwnerID, 0, 0, 0,
                                         Obj(pObj)->GetRefObjID(), 0);
                }
            }
        }
    }

    // 'msch': the transformation; the action becomes the block's transform buff.
    const DWORD* pMsch = Ptr(pSkill, SKILLPTR_msch);
    if (pMsch)
    {
        switch (pMsch[0])
        {
        case 1:
            {
                const RefObjCommon* pRef = reinterpret_cast<CReferenceData*>(
                    GetSingleton_CGameReferenceData())->FindRefObj(*(int*)(pTarget + 0x20));
                if (pRef)
                    GObjPC_TransformToRef(pRef, (CGObjPC*)pChar);
            }
            break;
        case 2:
            {
                CGObjChar* pObj = Game_FindObjectByID(*(DWORD*)(pTarget + 0x20));
                if (pObj && Obj(pObj)->IsPC())
                    GObjPC_TransformToObject(pObj, (CGObjPC*)pChar);
            }
            break;
        case 5:
        case 6:
            if (Obj(pChar)->IsMonster())
                ((CGObjMob*)pChar)->SetSummoned(*(const BYTE*)pMsch);
            break;
        }
        pChar->m_SkillBlock.m_pTransformBuff = pAction;
    }

    // 'tran': every living target recovers HP / MP.
    const DWORD* pTran = Ptr(pSkill, SKILLPTR_tran);
    if (pTran)
    {
        SkillTargetVector& targets = Targets(pTarget)->vecTargets;
        for (it = targets.begin(); it != targets.end(); ++it)
        {
            CGObjChar* pObj = Game_FindObjectByID(it->dwGameID);
            if (pObj && Obj(pObj)->GetLifeState() == 1)
            {
                pObj->Recover((int)Ptr(pSkill, SKILLPTR_tran)[0],
                              (int)Ptr(pSkill, SKILLPTR_tran)[1], 0x40);
            }
        }
    }

    BOOL bSendBuff = FALSE;
    if (!Row(pSkill)->Param[0])
    {
        BOOL bOther = Ptr(pSkill, SKILLPTR_resu) || Ptr(pSkill, SKILLPTR_curt)
            || Ptr(pSkill, SKILLPTR_cura) || Ptr(pSkill, SKILLPTR_dtnt)
            || Ptr(pSkill, SKILLPTR_tant) || Ptr(pSkill, SKILLPTR_tnt2);
        const DWORD* pHeal = Ptr(pSkill, SKILLPTR_heal);
        if (!pHeal)
        {
            bSendBuff = bOther;
        }
        else
        {
            // 'heal': HP, HP percent, MP, MP percent; GET_HLRU adds its parameter to both
            // percentages.
            DWORD dwHP = pHeal[0];
            DWORD dwHPPercent = pHeal[1];
            DWORD dwMP = pHeal[2];
            DWORD dwMPPercent = pHeal[3];
            const DWORD* pHlru = Ptr(pSkill, SKILLPTR_GET_HLRU);
            if (pHlru)
            {
                const DWORD* pParam = pChar->m_SkillBlock.FindParam(*pHlru);
                if (pParam)
                {
                    dwHPPercent += pParam[1];
                    dwMPPercent += pParam[1];
                }
            }
            SkillTargetVector& targets = Targets(pTarget)->vecTargets;
            const DWORD* pEfr1 = Ptr(pSkill, SKILLPTR_efr1);
            bSendBuff = TRUE;
            if (!targets.size())
            {
                if (!Row(pSkill)->Target_Required && Obj(pChar)->GetLifeState() == 1)
                {
                    pChar->m_SkillBlock.ApplyActionHeal(dwHPPercent, (int)dwHP, pChar, (int)dwMP,
                                                        dwMPPercent, pSkill);
                }
            }
            else if (pEfr1 && pEfr1[1] == 6)
            {
                // Each target's share (+5) of the amounts; the percentages stay whole.
                for (it = targets.begin(); it != targets.end(); ++it)
                {
                    CGObjChar* pObj = Game_FindObjectByID(it->dwGameID);
                    if (!pObj || !Obj(pObj)->IsChar())
                        continue;
                    double dShare = (double)it->by05 / 100.0;
                    const DWORD* pAmount = Ptr(pSkill, SKILLPTR_heal);
                    int nHP = (int)(__int64)((double)pAmount[0] * dShare);
                    int nMP = (int)(__int64)((double)pAmount[2] * dShare);
                    pObj->m_SkillBlock.ApplyActionHeal(dwHPPercent, nHP, pChar, nMP, dwMPPercent,
                                                       pSkill);
                }
                bSendBuff = FALSE;
            }
            else if (pEfr1 && pEfr1[1] == 7)
            {
                // efr1 +0x0C 1: only the target with the lowest HP percentage; else every
                // target. Both use 'heal' without GET_HLRU.
                float fLowest = 0.0f;
                CGObjChar* pLowest = NULL;
                for (it = targets.begin(); it != targets.end(); ++it)
                {
                    CGObjChar* pObj = Game_FindObjectByID(it->dwGameID);
                    if (!pObj)
                        continue;
                    if (Ptr(pSkill, SKILLPTR_efr1)[3] == 1)
                    {
                        double dCur = (double)pObj->GetCurHP();
                        float fPercent = (float)(dCur / (double)pObj->GetMaxHP() * 100.0);
                        if (fLowest == 0.0f || fPercent < fLowest)
                        {
                            fLowest = fPercent;
                            pLowest = pObj;
                        }
                    }
                    else
                    {
                        const DWORD* pAmount = Ptr(pSkill, SKILLPTR_heal);
                        pObj->m_SkillBlock.ApplyActionHeal(pAmount[1], (int)dwHP, pChar,
                                                           (int)dwMP, pAmount[3], pSkill);
                    }
                }
                if (pLowest)
                {
                    const DWORD* pAmount = Ptr(pSkill, SKILLPTR_heal);
                    pLowest->m_SkillBlock.ApplyActionHeal(pAmount[1], (int)dwHP, pChar, (int)dwMP,
                                                          pAmount[3], pSkill);
                }
            }
            else if (!Ptr(pSkill, SKILLPTR_resu))
            {
                for (it = targets.begin(); it != targets.end(); ++it)
                {
                    CGObjChar* pObj = Game_FindObjectByID(it->dwGameID);
                    if (pObj && Obj(pObj)->IsChar() && Obj(pObj)->GetLifeState() == 1)
                    {
                        pObj->m_SkillBlock.ApplyActionHeal(dwHPPercent, (int)dwHP, pChar,
                                                           (int)dwMP, dwMPPercent, pSkill);
                    }
                }
            }
        }
    }

    // The buff data: to the caster when nothing is targeted ('resu' and 'tant' + 'tnt2'
    // excepted), else to each target that is not alive ('resu') / dead (without 'resu') and is
    // not a player for 'dtnt'.
    if (bSendBuff)
    {
        SkillTargetVector& targets = Targets(SkillAction_Targets(pAction))->vecTargets;
        if (!Row(pSkill)->Target_Required && !targets.size())
        {
            if (!Ptr(pSkill, SKILLPTR_resu)
                && (!Ptr(pSkill, SKILLPTR_tant) || !Ptr(pSkill, SKILLPTR_tnt2)))
            {
                pChar->m_SkillBlock.SendBuffData(NULL, pSkill);
            }
        }
        else
        {
            for (it = targets.begin(); it != targets.end(); ++it)
            {
                CGObjChar* pObj = Game_FindObjectByID(it->dwGameID);
                if (!pObj)
                    continue;
                if (Ptr(pSkill, SKILLPTR_dtnt) && Obj(pObj)->IsPC())
                    continue;
                BYTE byLife = Obj(pObj)->GetLifeState();
                if (Ptr(pSkill, SKILLPTR_resu) ? byLife == 1 : byLife == 2)
                    continue;
                pObj->m_SkillBlock.SendBuffData(NULL, pSkill);
            }
        }
    }

    // 'resu': a dead player up to the level resu +0 is asked to accept the resurrection
    // (trs_wait_response 4, or 8 with 'rmut'): the experience back and the HP / MP of 'heal'.
    const DWORD* pResu = Ptr(pSkill, SKILLPTR_resu);
    if (pResu)
    {
        SkillTargetVector& targets = Targets(SkillAction_Targets(pAction))->vecTargets;
        for (it = targets.begin(); it != targets.end(); ++it)
        {
            CGObjChar* pObj = Game_FindObjectByID(it->dwGameID);
            if (!pObj || !Obj(pObj)->IsPC() || Obj(pObj)->GetLifeState() != 2)
                continue;
            if ((DWORD)Obj(pObj)->GetLevel() > *Ptr(pSkill, SKILLPTR_resu))
                continue;
            int nHP = 0;
            int nMP = 0;
            const DWORD* pHeal = Ptr(pSkill, SKILLPTR_heal);
            if (pHeal)
            {
                int nMaxHP = pObj->GetMaxHP();
                int nMaxMP = pObj->GetMaxMP();
                pHeal = Ptr(pSkill, SKILLPTR_heal);
                nHP = (int)pHeal[0] - (int)((double)(pHeal[1] * (DWORD)nMaxHP) / -100.0);
                nMP = (int)pHeal[2] - (int)((double)(pHeal[3] * (DWORD)nMaxMP) / -100.0);
            }
            DWORD dwExp = CalcResurrectionExp(pObj, Ptr(pSkill, SKILLPTR_resu));
            const DWORD* pRmut = Ptr(pSkill, SKILLPTR_rmut);
            DWORD dwCasterID = Obj(pChar)->m_dwGameID;
            if (pRmut)
            {
                Trs_PostWaitResponse(8, dwExp, pObj, dwCasterID, 0, (DWORD)nHP, (DWORD)nMP,
                                     *pRmut);
            }
            else
            {
                Trs_PostWaitResponse(4, dwExp, pObj, dwCasterID, 0, (DWORD)nHP, (DWORD)nMP, 0);
            }
        }
    }

    // 'curt' / 'curl' / 'rcur': the cure of the targets (target flag 1 or a target list), else
    // of the caster for a skill with TargetGroup_Self.
    const ABNORMAL_CURE_COST* pCurt = (const ABNORMAL_CURE_COST*)Ptr(pSkill, SKILLPTR_curt);
    if (pCurt || Ptr(pSkill, SKILLPTR_curl))
    {
        const ABNORMAL_CURE_CHANCE* pCurl = (const ABNORMAL_CURE_CHANCE*)Ptr(pSkill, SKILLPTR_curl);
        const DWORD* pRcur = Ptr(pSkill, SKILLPTR_rcur);
        BYTE* pTargets = SkillAction_Targets(pAction);
        SkillTargetVector& targets = Targets(pTargets)->vecTargets;
        if ((Targets(pTargets)->byFlag & 1) || targets.size())
        {
            for (it = targets.begin(); it != targets.end(); ++it)
            {
                CGObjChar* pObj = Game_FindObjectByID(it->dwGameID);
                if (pObj)
                {
                    pObj->m_AbnormalStatus.CureStatus(
                        NULL, (const ABNORMAL_CURE_COST*)Ptr(pSkill, SKILLPTR_curt),
                        (const ABNORMAL_CURE_CHANCE*)Ptr(pSkill, SKILLPTR_curl),
                        Ptr(pSkill, SKILLPTR_rcur));
                }
            }
        }
        else if (Row(pSkill)->TargetGroup_Self)
        {
            pChar->m_AbnormalStatus.CureStatus(NULL, pCurt, pCurl, pRcur);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// The summons of a unique monster's 'ssou' skill (sub_596E50).

namespace
{

// One entry of 'ssou' (+0x354 of the skill: nine of them, 16 bytes each).
struct SKILL_SUMMON_ENTRY
{
    DWORD   dwRefObjID;     // +00 0: the entry is skipped
    BYTE    byFlags;        // +04 the low four bits go to the spawn
    BYTE    ab05[3];        // +05
    DWORD   dwMin;          // +08 the count
    DWORD   dwMax;          // +0C
};
C_ASSERT(sizeof(SKILL_SUMMON_ENTRY) == 0x10);

// The event 11 of a summoned monster's command source: who summoned it.
struct SKILL_SUMMON_EVENT
{
    BYTE    byKind;         // +00 2
    BYTE    ab01[3];        // +01
    DWORD   dwSummonerID;   // +04
};

inline BOOL IsSameCode(const char* pszCode, const char* pszConst)
{
    int nConst = lstrlenA(pszConst);
    int nCode = lstrlenA(pszCode);
    return CompareStringA(0x400, 0x10001, pszCode, nCode, pszConst, nConst) == CSTR_EQUAL;
}

// The spawn point of the boss summons: the record of the INS_DEFAULT group of the map +0xAA4
// of the reference data.
const BYTE* FindSummonPoint(const char* pszName)
{
    std::string strName(pszName);
    std::string strGroup("INS_DEFAULT");
    return GameReferenceData_FindAA4Record(GetSingleton_CGameReferenceData(), strGroup, strName);
}

} // namespace

// sub_596E50 (character in ebx, action pushed): the returned al is always 0 and EngageSkill
// ignores it. The flags DWORD of the spawn has only its low byte set in the binary (the rest is
// a stack leftover); the place's WORD +0x0A is not copied there either.
void SkillEngage_SummonMonsters(CGObjChar* pChar, CSkillAction* pAction)
{
    if (!Obj(pChar)->IsMonster())
        return;
    const SKILL_SUMMON_ENTRY* pTable =
        (const SKILL_SUMMON_ENTRY*)Ptr(SkillAction_GetSkill(pAction), SKILLPTR_ssou);
    if (!pTable)
        BSAssertFail();
    for (int i = 0; i < 9; ++i)
    {
        const SKILL_SUMMON_ENTRY* pEntry = &pTable[i];
        if (!pEntry->dwRefObjID)
            continue;
        // BUG(GS-1353): an ID the reference data does not know reads NULL here.
        const RefObjCommon* pRef = reinterpret_cast<CReferenceData*>(
            GetSingleton_CGameReferenceData())->FindRefObj((int)pEntry->dwRefObjID);
        WORD wTypeID = pRef->TypeID;
        if (!(wTypeID & 2) || (wTypeID & 0x1C) != 4 || (wTypeID & 0x60) != 0x40
            || (wTypeID & 0x780) != 0x80)
        {
            BSAssertFail();
            continue;
        }
        if (IsSameCode(pRef->CodeName128.c_str(), "MOB_RM_WINGTRIBEKNIGHT")
            || IsSameCode(pRef->CodeName128.c_str(), "MOB_RM_TAHOMET_ROC"))
        {
            LogPrintf(0x3000000, "DoSummonSkillOfUnique is Execute [ %s ]",
                      pRef->CodeName128.c_str());
        }
        const GOBJ_PLACE& placeOwn = GObj_Place(Obj(pChar));
        GOBJ_PLACE place;
        place.dw00 = placeOwn.dw00;
        place.dw04 = placeOwn.dw04;
        place.wRegionID = placeOwn.wRegionID;
        place.w0A = 0;
        place.x = placeOwn.x;
        place.y = placeOwn.y;
        place.z = placeOwn.z;
        float fRand = (float)((double)rand() / 32767.0);
        BYTE byFlags = pEntry->byFlags & 0x0F;
        float fAngle = (float)((double)fRand * 6.283185482025146 + 0.0);
        if (pEntry->dwMax < pEntry->dwMin)
            BSAssertFail();
        DWORD dwMin = pEntry->dwMin;
        int nCount = (int)((DWORD)abs(rand()) % (pEntry->dwMax - dwMin + 1) + dwMin);
        float fRadius = (float)(int)(pChar->GetBCRadius()
                                     + *(const WORD*)((const BYTE*)pRef + 0xEE) + 30);
        pChar->GetBCRadius();

        // The bosses of the dungeons spawn at their points (the drop monsters are linked).
        BOOL bDrop = FALSE;
        const BYTE* pPoint = NULL;
        BOOL bPoint = FALSE;
        const char* pszSkill = Row(SkillAction_GetSkill(pAction))->Basic_Code.c_str();
        if (IsSameCode(CodeNameOf(pChar), "MOB_SD_HAROERIS"))
        {
            bPoint = TRUE;
            if (IsSameCode(pRef->CodeName128.c_str(), "MOB_SD_HAROERIS_DROP"))
            {
                bDrop = TRUE;
                pPoint = FindSummonPoint("MOB_SD_HAROERIS_DROP");
            }
            else if (IsSameCode(pszSkill, "MSKILL_SD_HAROERIS_ATTACK08"))
            {
                pPoint = FindSummonPoint("MOB_SD_HAROERIS_SUMMON2");
            }
            else
            {
                pPoint = FindSummonPoint("MOB_SD_HAROERIS_SUMMON1");
            }
        }
        else if (IsSameCode(CodeNameOf(pChar), "MOB_SD_SETH"))
        {
            bPoint = TRUE;
            if (IsSameCode(pRef->CodeName128.c_str(), "MOB_SD_SETH_DROP"))
            {
                bDrop = TRUE;
                pPoint = FindSummonPoint("MOB_SD_SETH_DROP");
            }
            else if (Util_StrCmpNoCase(pszSkill, "MSKILL_SD_SETH_ATTACK16"))
            {
                pPoint = FindSummonPoint("MOB_SD_SETH_SUMMON1");
            }
            else if (i == 0)
            {
                pPoint = FindSummonPoint("MOB_SD_SETH_SUMMON1");
            }
            else if (i == 1)
            {
                pPoint = FindSummonPoint("MOB_SD_SETH_SUMMON2");
            }
            else
            {
                pPoint = FindSummonPoint("MOB_SD_SETH_SUMMON3");
            }
        }
        if (bPoint)
        {
            if (pPoint)
            {
                // The offsets (shorts +0x1E .. +0x22) and the radius (+0x24) of the point.
                place.x = (float)((double)*(const short*)(pPoint + 0x1E) + place.x);
                place.y = (float)((double)*(const short*)(pPoint + 0x20) + place.y);
                place.z = (float)((double)*(const short*)(pPoint + 0x22) + place.z);
                fRadius = (float)*(const DWORD*)(pPoint + 0x24);
            }
            else
            {
                BSAssertFail();
            }
        }

        if (nCount > 50)
        {
            LogPrintf(0x2000000, "Oooops!!!! Spawn Monster Count is over 50!!!! SkillID[%d]",
                      pEntry->dwRefObjID);
            nCount = (nCount >= 1) ? 50 : 1;
        }
        else if (nCount <= 0)
        {
            continue;
        }
        for (int n = nCount; n; --n)
        {
            CGameWorldMgr* pMgr = GetSingleton_CGameWorldMgr();
            GOBJ_POSITION pos;
            DWORD dwWorld = *(const DWORD*)Obj(pChar)->GetWorldID(&pos);
            CGObjChar* pNew = (CGObjChar*)GameWorldMgr_SpawnMonster(
                &place, pMgr, dwWorld, 0, (const BYTE*)pRef, 0, 0, fAngle, fRadius, byFlags, 0,
                0, 0.0f, 1);
            if (!pNew)
                continue;
            SKILL_SUMMON_EVENT ev;
            ev.dwSummonerID = Obj(pChar)->m_dwGameID;
            ev.byKind = 2;
            pNew->m_pCmdSource->OnEvent(11, (DWORD)(DWORD_PTR)&ev, 0);
            if (bDrop)
            {
                pNew->SetBodyMode(2, 0xFF, 0.0f, 0);
                ((CGObjMob*)pChar)->LinkMob(0, (CGObjMob*)pNew);
                ((CGObjMob*)pNew)->LinkMob(1, (CGObjMob*)pChar);
            }
        }
    }
}
