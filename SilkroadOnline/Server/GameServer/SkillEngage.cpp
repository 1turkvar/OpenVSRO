#include "GameServer/SkillEngage.h"

#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefRecords.h"
#include "GameServer/AINest.h"                  // RefTypeID_IsMobTID4_4
#include "GameServer/GameMath.h"                // Region_IsNear, Region_GetOffset
#include "GameServer/GameServerExtern.h"        // Game_FindObjectByID
#include "GameServer/GCharAutoCommandActor.h"   // GObjChar_GetWeaponTypeID
#include "GameServer/GCharSkillBlock.h"
#include "GameServer/GItemEquip.h"              // GObjPC_IsInFreeBattleTeam
#include "GameServer/GItemExpendableUse.h"      // GObjPC_4E4D00
#include "GameServer/GObjChar.h"
#include "GameServer/GObjCOS.h"
#include "GameServer/GObjPC.h"
#include "GameServer/GObjPC_Basic.h"            // GObjChar_GetSlot7TypeID, GObjChar_GetArmorTypeID
#include "GameServer/GObjPC_Calls.h"            // GObjPC_CheckSiegeWeaponAuthority
#include "GameServer/GObjPCState.h"             // GObjPC_GetRelationMask ...
#include "GameServer/GSkillObject.h"            // SkillAttack_593800
#include "GameServer/ObjRelation.h"
#include "GameServer/SkillAction.h"             // GObjRelationMgr_NewRelation
#include "GameServer/SkillData.h"
#include "GameServer/SkillGlobal.h"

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
        SkillAttack_593800(SkillAction_Params(pAction), pChar, SkillAction_Targets(pAction));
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
        SkillEngage_596E50(pAction);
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
    SkillEngage_593F50(pChar, pAction);
    SkillAction_AddParamStatus(pAction, pChar);
}
