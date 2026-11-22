#include "GameServer/SkillAction.h"

#include <set>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefRecords.h"
#include "GameServer/Formulae.h"
#include "GameServer/FleaMarket.h"
#include "GameServer/GameExtern.h"
#include "GameServer/GameNet.h"
#include "GameServer/GameServerExtern.h"
#include "GameServer/GObjChar.h"
#include "GameServer/GObjPC_Calls.h"
#include "GameServer/GCharAutoCommandActor.h"
#include "GameServer/GSkillObject.h"
#include "GameServer/Manager_D6A9B4.h"
#include "GameServer/ObjRelation.h"
#include "GameServer/SkillGlobal.h"

// SkillAction_Kind3.cpp: the handler of the action kind 3 (sub_5830B0, the buffs and the
// lasting effects) with the tick of a summon (sub_582750) and the end of an action
// (sub_5829D0).

namespace
{

inline const RefSkill* SkillRow(const CSkillData* pSkill)
{
    return reinterpret_cast<const RefSkill*>(pSkill);
}
inline DWORD& ParamDword(BYTE* pParams, int nOffset)
{
    return *(DWORD*)(pParams + nOffset);
}
inline DWORD& BlockDword(BYTE* pBlock, int nOffset)
{
    return *(DWORD*)(pBlock + nOffset);
}
// The parameter block of a buff (an action of the skill block).
inline BYTE* BuffParams(void* pBuff)
{
    return SkillAction_Params((CSkillAction*)pBuff);
}
// A DWORD of a parameter as the original converts it (fild, +2^32 below 0).
inline double UnsignedToDouble(DWORD dwValue)
{
    return (double)dwValue;
}

} // namespace

// sub_582750 (character in eax, action pushed): the summoned object (+0x64 of the parameter
// block, +08 its start, +0C its last tick, +10 its target) hits its target with the fixed damage
// of 'summ' every interval while the target lives; a target that is gone is dropped. The eax of
// the original (the result of the last call) is not used by sub_5830B0.
void SkillAction_SummonTick(CGObjChar* pChar, CSkillAction* pAction)
{
    BYTE* pSummon = *(BYTE**)(SkillAction_Params(pAction) + 0x64);
    if (!pSummon)
        BSAssertFail();
    DWORD* pdwTargetID = (DWORD*)(pSummon + 0x10);
    if (!*pdwTargetID)
        return;
    CGObjChar* pTarget = (CGObjChar*)Game_FindObjectByID(*pdwTargetID);
    CGObj* pTargetObj = GObj_Cast(pTarget);
    if (!pTarget || !pTargetObj->IsChar() || pTargetObj->IsSiegeStruct()
        || pTargetObj->GetLifeState() != 1)
    {
        *pdwTargetID = 0;
        return;
    }
    const DWORD* pSumm = SkillData_Ptr(SkillAction_GetSkill(pAction), SKILLPTR_summ);
    if (GetTickCount() - *(DWORD*)(pSummon + 0xC) < pSumm[2])
        return;
    pSumm = SkillData_Ptr(SkillAction_GetSkill(pAction), SKILLPTR_summ);
    if (GetTickCount() - *(DWORD*)(pSummon + 8) > pSumm[2])
        return;
    *(DWORD*)(pSummon + 0xC) = GetTickCount();

    CGObj* pObj = GObj_Cast(pChar);
    BYTE* pBlock = GObjChar_GetSkillBlock(pChar);
    CGCharSkillBlock* pSkillBlock = &pChar->m_SkillBlock;
    const CSkillData* pSkill = pSkillBlock->FindUsableSkill(pObj->vf347());
    if (!pSkill)
        BSAssertFail();
    const FORMULA_FIXED_DAMAGE* pDamage = (const FORMULA_FIXED_DAMAGE*)SkillData_Ptr(
        SkillAction_GetSkill(pAction), SKILLPTR_summ);
    DWORD dwPhy = (WORD)GetSingleton_CFormulae()->CalcPhyFixedDamage(
        pTarget, pChar, pDamage, pChar->m_SkillBlock.GetSkillMasteryLevel(pSkill));
    pDamage = (const FORMULA_FIXED_DAMAGE*)SkillData_Ptr(SkillAction_GetSkill(pAction),
                                                         SKILLPTR_summ);
    DWORD dwDamage = (WORD)(GetSingleton_CFormulae()->CalcMagFixedDamage(
        pTarget, pChar, pDamage, pChar->m_SkillBlock.GetSkillMasteryLevel(pSkill)) + dwPhy);
    if (!(WORD)dwDamage)
        dwDamage = 1;
    if (pTargetObj->IsMonster())
    {
        DWORD dwRefObjID = pTargetObj->GetRefObjID();
        if (GetSingleton_D6A9B4()->HasRefObj(dwRefObjID) == 1)
        {
            dwRefObjID = pTargetObj->GetRefObjID();
            dwDamage = GetSingleton_D6A9B4()->GetFixedDamage(dwRefObjID);
        }
    }
    pTargetObj->GetCurHP();
    pTarget->TakeDamage((int)pChar, (WORD)dwDamage, (WORD)dwDamage, 1, 0);
    pTargetObj->GetCurHP();
    if (pTargetObj->GetLifeState() == 2 || pTargetObj->GetLifeState() == 3)
        dwDamage |= 0x8000;
    CMsg* pMsg = GameMsg_Alloc(0x30D1);
    pMsg->WriteBytes(SkillAction_Params(pAction) + 0xC, 4);
    pMsg->WriteBytes(pdwTargetID, 4);
    pMsg->WriteBytes(&dwDamage, 2);
    GObj_SendToRegion(pChar, pMsg);
}

// sub_5829D0 (__cdecl): the end of an action (its +0x20 state 1 done, 2 cancelled): the
// summoned object or the area buff it spread is taken back, the marks of the parameters on the
// skill block are cleared, HP / MP above the 'chcr' / 'cmcr' share are cut. Always 3.
int SkillAction_End(CGObjChar* pChar, CSkillAction* pAction)
{
    BYTE* pParams = SkillAction_Params(pAction);
    BYTE* pSummon = *(BYTE**)(pParams + 0x68);
    BYTE* pArea = *(BYTE**)(pParams + 0x6C);
    const CSkillData* pSkill = *(const CSkillData**)(pParams + 8);
    BYTE* pBlock = GObjChar_GetSkillBlock(pChar);
    CGCharSkillBlock* pSkillBlock = &pChar->m_SkillBlock;
    CGObj* pObj = GObj_Cast(pChar);
    DWORD dwReset = SkillRow(pSkill)->Action_Overlap;

    if (pSummon)
    {
        if (SkillAction_Params(pAction)[0x20] == 2)
        {
            *(DWORD*)(pSummon + 0x10) = 0;
            ParamDword(SkillAction_Params(pAction), 0x68) = 0;
        }
        else
        {
            dwReset = 0;
            if (SkillData_Ptr(pSkill, SKILLPTR_hntp))
            {
                GObjRelationMgr_ReleaseRelation(&pChar->m_RelationMgr,
                                                *(CGObjRelation**)(pSummon + 0x38));
            }
            if (*(DWORD*)(pSummon + 0x10))
            {
                CGObj* pTarget = (CGObj*)Game_FindObjectByID(*(DWORD*)(pSummon + 0x10));
                if (pTarget)
                {
                    if (pTarget->IsSkillObject())
                    {
                        pTarget->SetLifeState(3, 0xFF, 0.0f);
                    }
                    else
                    {
                        void* pBuff = SkillBlock_FindBuff(
                            GObjChar_GetSkillBlock((CGObjChar*)pTarget), SkillRow(pSkill)->ID,
                            *(DWORD*)(pSummon + 0x18));
                        if (pBuff)
                        {
                            Buff_End(pBuff, 1);
                            ParamDword(BuffParams(pBuff), 0x68) = 0;
                        }
                    }
                }
            }
        }
    }
    else if (pArea)
    {
        std::set<DWORD>& setTarget = *(std::set<DWORD>*)(pArea + 0x14);
        if (SkillAction_Params(pAction)[0x20] == 2)
        {
            setTarget.erase(pObj->m_dwGameID);
            ParamDword(SkillAction_Params(pAction), 0x6C) = 0;
        }
        else
        {
            for (std::set<DWORD>::iterator it = setTarget.begin(); it != setTarget.end(); ++it)
            {
                CGObj* pTarget = (CGObj*)Game_FindObjectByID(*it);
                if (pTarget && pTarget != pObj)
                {
                    void* pBuff = SkillBlock_FindBuff(GObjChar_GetSkillBlock((CGObjChar*)pTarget),
                                                      SkillRow(pSkill)->ID, 0);
                    if (pBuff)
                    {
                        Buff_End(pBuff, 0);
                        ParamDword(BuffParams(pBuff), 0x6C) = 0;
                    }
                }
            }
        }
    }

    BYTE byState = SkillAction_Params(pAction)[0x20];
    if (byState == 1)
    {
        const DWORD* pSkc = SkillData_Ptr(pSkill, SKILLPTR_skc);
        if (pSkc && *pSkc)
            pSkillBlock->RemoveBreakable(pAction);
        if (SkillData_Ptr(pSkill, SKILLPTR_rpkt))
            BlockDword(pBlock, 0x1F8) = 0;
        if (SkillData_Ptr(pSkill, SKILLPTR_dgmp))
            BlockDword(pBlock, 0x1FC) = 0;
    }
    else if (byState == 2)
    {
        const DWORD* pOvl2 = SkillData_Ptr(pSkill, SKILLPTR_ovl2);
        if (pOvl2)
            dwReset = *pOvl2;
        if (SkillData_Ptr(pSkill, SKILLPTR_lnks))
        {
            if (SkillData_Ptr(pSkill, SKILLPTR_lkdr))
                pSkillBlock->RemoveLink(pAction);
            else if (SkillData_Ptr(pSkill, SKILLPTR_lkdh))
                pSkillBlock->RemovePartyLink(pAction);
            else if (SkillData_Ptr(pSkill, SKILLPTR_lkdd))
                BlockDword(pBlock, 0x20C) = 0;
            else if (SkillData_Ptr(pSkill, SKILLPTR_lkag))
                BlockDword(pBlock, 0x210) = 0;
            else if (SkillData_Ptr(pSkill, SKILLPTR_abnb))
                BlockDword(pBlock, 0x200) = 0;
        }
        if (SkillData_Ptr(pSkill, SKILLPTR_stns))
        {
            BlockDword(pBlock, 0x214) = 0;
            if (pObj->IsPC())
                *(DWORD*)((BYTE*)pChar + 0x22A0) = 0;
        }
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_dmgr))
        BlockDword(pBlock, 0x208) = 0;
    DWORD dwValue3C = ParamDword(SkillAction_Params(pAction), 0x3C);
    if (dwValue3C)
        SkillBlock_59DE00(pBlock, dwValue3C, 0);
    if (dwReset)
        pSkillBlock->SetOverlapBits(dwReset, 1);
    const DWORD* pReal = SkillData_Ptr(pSkill, SKILLPTR_real);
    if (pReal)
    {
        pSkillBlock->UpdateStatusResist(
            pReal[0], ParamDword(SkillAction_Params(pAction), 0xC), pReal[2], pReal[1], 1);
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_hide) && !SkillData_Ptr(pSkill, SKILLPTR_trap))
    {
        pChar->SetBodyMode(0, 0xFF, 0.0f, 0);
        if (SkillData_Ptr(pSkill, SKILLPTR_GET_STSP))
        {
            pChar->m_Param.Remove(0x17, 6);
            pChar->m_Param.Remove(0x18, 6);
        }
        BlockDword(pBlock, 0x1EC) = 0;
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_dtt))
        BlockDword(pBlock, 0x21C) = 0;
    if (SkillData_Ptr(pSkill, SKILLPTR_dttp) && SkillAction_Params(pAction)[0x20] == 2)
        BlockDword(pBlock, 0x220) = 0;
    const DWORD* pMsch = SkillData_Ptr(pSkill, SKILLPTR_msch);
    if (pMsch)
    {
        if (*pMsch == 1 || *pMsch == 2)
            GObjPC_EndTransform((CGObjPC*)pChar);
        BlockDword(pBlock, 0x1F0) = 0;
    }
    if ((SkillData_Ptr(pSkill, SKILLPTR_ao) || SkillData_Ptr(pSkill, SKILLPTR_pw))
        && pChar->GetMotionState() == 0x0F)
    {
        pChar->SetMotionState(0, 0xFF, 0.0f);
        BlockDword(pBlock, 0x1D8) = 0;
    }
    if (BlockDword(pBlock, 0x1D8) == (DWORD)pAction)
        BlockDword(pBlock, 0x1D8) = 0;
    if (SkillData_Ptr(pSkill, SKILLPTR_pw))
    {
        BlockDword(pBlock, 0x1DC) = 0;
        pChar->SetMotionState(0, 0xFF, 0.0f);
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_hitm) && SkillAction_Params(pAction)[0x20] == 2)
        BlockDword(pBlock, 0x1E8) = 0;
    if (ParamDword(SkillAction_Params(pAction), 0x64))
        BlockDword(pBlock, 0x1E0) = 0;
    if (SkillRow(pSkill)->Basic_Activity == 1 && SkillRow(pSkill)->Param[0] == 3
        && SkillData_Ptr(pSkill, SKILLPTR_att))
    {
        BlockDword(pBlock, 0x1E4) = 0;
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_hste))
    {
        BlockDword(pBlock, 0x1F4) = 0;
    }
    else if (SkillData_Ptr(pSkill, SKILLPTR_hst2))
    {
        // The other speed buff gets its speed back (parameters 0x17 / 0x18).
        CSkillAction* pOther = (CSkillAction*)BlockDword(pBlock, 0x1F4);
        if (pOther)
        {
            if (pOther == pAction)
            {
                BlockDword(pBlock, 0x1F4) = 0;
            }
            else
            {
                const CSkillData* pOtherSkill = SkillAction_GetSkill(pOther);
                if (pOtherSkill)
                {
                    const DWORD* pHste = SkillData_Ptr(pOtherSkill, SKILLPTR_hste);
                    if (pHste)
                    {
                        pChar->m_Param.Set(0x17, 2, (DWORD)pOther,
                                           (float)UnsignedToDouble(*pHste));
                        pChar->m_Param.Set(
                            0x18, 2, (DWORD)pOther,
                            (float)UnsignedToDouble(
                                *SkillData_Ptr(SkillAction_GetSkill(pOther), SKILLPTR_hste)));
                    }
                    else
                    {
                        LogPrintf(0x2000001, "HST2 Changed param skill error [%d]",
                                  SkillRow(pOtherSkill)->ID);
                    }
                }
                else
                {
                    LogPrintf(0x2000001, "HST2 skill null");
                }
            }
        }
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_pola))
        GObjChar_SetModifier(FALSE, pChar, (void*)pSkill);
    CSkillAction* pCasting = (CSkillAction*)BlockDword(pBlock, 0x218);
    if (pCasting && SkillRow(SkillAction_GetSkill(pCasting))->ID == SkillRow(pSkill)->ID)
        BlockDword(pBlock, 0x218) = 0;
    if (pObj->IsPet() && SkillRow(pSkill)->Target_Required)
    {
        CGObjChar* pOwner = *(CGObjChar**)((BYTE*)pChar + 0x1CD8);
        if (pOwner)
            pOwner->m_Param.RemoveFromAllAndNotify((DWORD)pAction);
    }
    BYTE* pTargets = SkillAction_Targets(pAction);
    if (*(void**)(pTargets + 0x1C))
    {
        // The listener of the target block (slot 1: the end, the action).
        void** pListener = *(void***)(pTargets + 0x1C);
        typedef void (__thiscall* LISTENER_END)(void*, int, CSkillAction*);
        ((LISTENER_END)(*(void***)pListener)[1])(pListener, 1, pAction);
    }
    bool bVital = false;
    const DWORD* pChcr = SkillData_Ptr(pSkill, SKILLPTR_chcr);
    if (pChcr)
    {
        int nHP = pObj->GetCurHP();
        int nMaxHP = pObj->GetMaxHP();
        int nLimit = (int)(UnsignedToDouble(*pChcr) / 100.0 * nMaxHP);
        if (nHP > nLimit)
            pChar->SetCurHP(nLimit);
        bVital = true;
    }
    const DWORD* pCmcr = SkillData_Ptr(pSkill, SKILLPTR_cmcr);
    if (pCmcr)
    {
        int nMP = pObj->GetCurMP();
        int nMaxMP = pObj->GetMaxMP();
        int nLimit = (int)(UnsignedToDouble(*pCmcr) / 100.0 * nMaxMP);
        if (nMP > nLimit)
            pChar->SetCurMP(nLimit);
        pChar->SendVitalChange();
    }
    else if (bVital)
    {
        pChar->SendVitalChange();
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_hste) || SkillData_Ptr(pSkill, SKILLPTR_hst2))
        pChar->UpdateSpeed();
    const DWORD* pOvl2 = SkillData_Ptr(pSkill, SKILLPTR_ovl2);
    if (pOvl2 && *pOvl2)
        pSkillBlock->SetOverlapBits(*pOvl2, 1);
    return 3;
}
