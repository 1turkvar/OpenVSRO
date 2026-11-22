#include "SR_GameServer/skill/SkillAction.h"

#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerCommon/RefRecords.h"
#include "SR_GameServer/FleaMarket.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Calls.h"
#include "SR_GameServer/GSkillObject.h"
#include "SR_GameServer/SkillArea.h"
#include "SR_GameServer/SkillAttack.h"
#include "SR_GameServer/skill/SkillGlobal.h"

// SkillAction_Kind1.cpp: the handler of the action kind 1 (sub_5857B0, the ranged attacks with
// a projectile: the hit is sent at the end of the casting, the action ends when the projectile
// arrives; a player's 'cnsm' attack uses up ammunition).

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
inline GOBJ_PLACE* PlaceOf(CGObj* pObj)
{
    return (GOBJ_PLACE*)((BYTE*)pObj + 0x7C);
}

// The ammunition of a 'cnsm' attack of a player: 'cnsm' +8 times 'mc' +4 (one when one is
// left); the new count to the client (0x3201) and the magazine reloaded. FALSE (no change)
// without usable ammunition.
BOOL UseAmmunition(CGObjChar* pChar, const CSkillData* pSkill)
{
    CGObjPC* pPC = (CGObjPC*)pChar;
    CGObj* pAmmo = GObj_Cast(GObjPC_GetAmmo(pPC));
    if (!pAmmo || !pAmmo->IsBullet())
        return FALSE;
    int nCount = GObjPC_GetAmmoCount(pPC);
    int nUsed = (int)SkillData_Ptr(pSkill, SKILLPTR_cnsm)[2];
    const DWORD* pMc = SkillData_Ptr(pSkill, SKILLPTR_mc);
    if (pMc)
        nUsed = pMc[1] * nUsed;
    if (nCount == 1 && nUsed > 1)
        nUsed = 1;
    nCount -= nUsed;
    if (nCount < 0)
        nCount = 0;
    CGObj* pObj = GObj_Cast(pChar);
    CMsg* pMsg = pObj->AllocMsgForPeer(0x3201);
    DWORD dwCount = (WORD)nCount;
    pMsg->WriteBytes(&dwCount, 2);
    pObj->SendMsgToPeer(pMsg);
    GObjPC_AutoReloadMagazine(pPC, nUsed);
    return TRUE;
}

} // namespace

// sub_5857B0: event 0 checks the request and takes the costs (without casting time the hit is
// at once), event 2 the end of the casting (the projectile and its flight time, the 0xB071 hit
// to the region; afterwards 2 once the projectile arrived, else 0), event 6 a cancel; other
// events are asserted (1).
int __cdecl SkillActionHandler_Kind1(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
                                     int /*nZero*/)
{
    CGObj* pObj = GObj_Cast(pChar);
    CGCharSkillBlock* pSkillBlock = &pChar->m_SkillBlock;
    const CSkillData* pSkill;

    if (nEvent == 6)
    {
        pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
        pSkillBlock->m_pCasting = NULL;
        return 2;
    }
    if (nEvent != 0 && nEvent != 2)
    {
        BSAssertFail();
        return 1;
    }

    if (nEvent == 0)
    {
        WORD wError = CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 0xFFFF);
        if (wError)
        {
            pSkillBlock->SendError(wError);
            return 2;
        }
        pSkill = SkillAction_GetSkill(pAction);
        const RefSkill* pRow = SkillRow(pSkill);
        ParamDword(SkillAction_Params(pAction), 0x10) = (WORD)pRow->Consume_HP;
        ParamDword(SkillAction_Params(pAction), 0x14) = (WORD)pRow->Consume_MP;
        SkillAction_Params(pAction)[0x18] = pRow->Consume_WHAN;
        if ((WORD)pRow->Consume_HPRatio > 0)
        {
            DWORD& dwHP = ParamDword(SkillAction_Params(pAction), 0x10);
            dwHP += pObj->GetCurHP() * (WORD)pRow->Consume_HPRatio / 100;
        }
        if ((WORD)pRow->Consume_MPRatio > 0)
        {
            DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
            dwMP += pObj->GetCurMP() * (WORD)pRow->Consume_MPRatio / 100;
        }
        if (pObj->IsPC())
        {
            DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
            dwMP = (DWORD)(__int64)(pObj->GetParam(0x8D) * (double)dwMP / 100.0);
        }
        if (pSkillBlock->m_pAction2F8 && pObj->IsPC())
        {
            double dChance = pChar->m_Param.GetValue(0xC4);
            int nRoll = rand() % 100;
            if ((double)nRoll < dChance)
            {
                DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
                double dMP = (double)dwMP;
                dwMP = (DWORD)(__int64)(dMP - pChar->m_Param.GetValue(0xC5) / 100.0
                                               * (double)dwMP);
            }
        }
        if (SkillData_Ptr(pSkill, SKILLPTR_att) && !pRow->Action_CastingTime)
        {
            const DWORD* pEfr1 = SkillData_Ptr(pSkill, SKILLPTR_efr1);
            if (pEfr1)
            {
                WORD wAttackError = SkillArea_CollectTargets(
                    pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pEfr1, 0);
                if (wAttackError)
                {
                    pSkillBlock->SendError(wAttackError);
                    return 2;
                }
            }
            const CSkillData* pSecond =
                *(const CSkillData**)(SkillAction_Params(pAction) + 0x78);
            if (pSecond
                && (!SkillData_Ptr(pSkill, SKILLPTR_tele)
                    || !SkillData_Ptr(pSkill, SKILLPTR_tel2)
                    || !SkillData_Ptr(pSkill, SKILLPTR_tel3)))
            {
                const DWORD* pSecondEfr1 = SkillData_Ptr(pSecond, SKILLPTR_efr1);
                if (pSecondEfr1)
                {
                    WORD wAttackError = SkillArea_CollectTargets(
                        pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pSecondEfr1,
                        1);
                    if (wAttackError)
                    {
                        pSkillBlock->SendError(wAttackError);
                        return 2;
                    }
                }
            }
            SkillAttack_HitTargets(pChar, SkillAction_Targets(pAction), SkillAction_Params(pAction));
            if (SkillData_Ptr(pSkill, SKILLPTR_cnsm) && pObj->IsPC()
                && !UseAmmunition(pChar, pSkill))
            {
                pSkillBlock->SendError(0x300E);
                return 2;
            }
        }
        *(WORD*)((BYTE*)pAction + 6) = 0x3002;
        *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
        pSkillBlock->AddAction(pAction);
        if (pObj->IsPC())
            ((CGObjPC*)pChar)->m_Block1F40.StartSkillCoolTime(pSkill);
        pSkillBlock->SendCastStart(SkillAction_Params(pAction),
                                                   *(WORD*)((BYTE*)pAction + 6),
                                                   SkillAction_Targets(pAction));
        if (!pRow->Action_CastingTime)
        {
            EngageSkill(pChar, pAction);
            pSkillBlock->m_pCasting = NULL;
            return 2;
        }
        *(DWORD*)((BYTE*)pAction + 0xC) = 0;
        pSkillBlock->m_pCasting = pAction;
    }

    // Event 2 (and an event 0 with casting time).
    pSkill = SkillAction_GetSkill(pAction);
    const RefSkill* pRow = SkillRow(pSkill);
    DWORD dwStage = *(DWORD*)((BYTE*)pAction + 0xC);
    if (dwStage)
    {
        if (dwStage == 1)
        {
            BYTE* pFlight = *(BYTE**)(SkillAction_Params(pAction) + 0x58);
            if (GetTickCount() - *(DWORD*)(pFlight + 8) > *(DWORD*)(pFlight + 0xC))
                return 2;
        }
        return 0;
    }
    if (CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 0x1C))
    {
        pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
        pSkillBlock->m_pCasting = NULL;
        return 2;
    }
    DWORD dwCasting = pRow->Action_CastingTime;
    if (GetTickCount() - *(DWORD*)((BYTE*)pAction + 8) <= dwCasting)
        return 0;
    if ((!ParamDword(SkillAction_Params(pAction), 0x40) || dwCasting > 0)
        && CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 8))
    {
        pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
        pSkillBlock->m_pCasting = NULL;
        return 2;
    }
    CGObj* pTarget =
        (CGObj*)Game_FindObjectByID(*(DWORD*)(SkillAction_Targets(pAction) + 0x10));
    if (!pTarget)
    {
        pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
        pSkillBlock->m_pCasting = NULL;
        return 2;
    }
    BYTE* pFlight = SkillFlight_New();
    if (pFlight == (BYTE*)0xCDCDCDCD)
        BSAssertFail();
    float vTo[3] = { PlaceOf(pTarget)->x, PlaceOf(pTarget)->y, PlaceOf(pTarget)->z };
    float vFrom[3] = { PlaceOf(pObj)->x, PlaceOf(pObj)->y, PlaceOf(pObj)->z };
    WORD wTargetRegion;
    WORD wCharRegion;
    const WORD* pTargetRegion = pTarget->GetRegionID(&wTargetRegion);
    const WORD* pCharRegion = pObj->GetRegionID(&wCharRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, vTo, vFrom, pCharRegion, pTargetRegion);
    *(DWORD*)(pFlight + 8) = GetTickCount();
    DWORD dwSpeed = pRow->Action_FlyingSpeed;
    if (dwSpeed > 0)
    {
        *(DWORD*)(pFlight + 0xC) =
            (DWORD)(__int64)(Vec3_Length(vOffset) * 1000.0 / (double)dwSpeed);
    }
    else
    {
        *(DWORD*)(pFlight + 0xC) = 0;
    }
    *(BYTE**)(SkillAction_Params(pAction) + 0x58) = pFlight;
    *(DWORD*)((BYTE*)pAction + 0xC) = 1;

    if ((DWORD)pRow->Action_CastingTime > 0)
    {
        CMsg* pMsg = GameMsg_Alloc(0xB071);
        BYTE byOne = 1;
        pMsg->WriteBytes(&byOne, 1);
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0xC, 4);
        pMsg->WriteBytes(SkillAction_Targets(pAction) + 0x14, 4);
        SkillAction_Params(pAction)[0x4C] = 0;
        if (SkillData_Ptr(pSkill, SKILLPTR_att))
        {
            const DWORD* pEfr1 = SkillData_Ptr(pSkill, SKILLPTR_efr1);
            if (pEfr1)
            {
                WORD wAttackError = SkillArea_CollectTargets(
                    pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pEfr1, 0);
                if (wAttackError)
                {
                    pSkillBlock->SendResult(2, wAttackError,
                                          ParamDword(SkillAction_Params(pAction), 0xC), 0);
                    g_pBSNet->ReleaseMsg(pMsg);
                    pSkillBlock->m_pCasting = NULL;
                    return 2;
                }
            }
            CSkillAction* pLinked = pSkillBlock->m_pLinkedAction;
            if (pLinked)
            {
                *(const CSkillData**)(SkillAction_Params(pAction) + 0x78) =
                    SkillAction_GetSkill(pLinked);
            }
            const CSkillData* pSecond =
                *(const CSkillData**)(SkillAction_Params(pAction) + 0x78);
            if (pSecond)
            {
                const DWORD* pSecondEfr1 = SkillData_Ptr(pSecond, SKILLPTR_efr1);
                if (pSecondEfr1)
                {
                    WORD wAttackError = SkillArea_CollectTargets(
                        pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pSecondEfr1,
                        1);
                    if (wAttackError)
                    {
                        pSkillBlock->SendResult(2, wAttackError,
                                              ParamDword(SkillAction_Params(pAction), 0xC), 0);
                        pSkillBlock->m_pCasting = NULL;
                        g_pBSNet->ReleaseMsg(pMsg);
                        return 2;
                    }
                }
            }
            SkillAttack_HitTargets(pChar, SkillAction_Targets(pAction), SkillAction_Params(pAction));
            if (SkillData_Ptr(pSkill, SKILLPTR_cnsm) && pObj->IsPC()
                && !UseAmmunition(pChar, pSkill))
            {
                pSkillBlock->SendResult(2, 0x300E,
                                      ParamDword(SkillAction_Params(pAction), 0xC), 0);
                pSkillBlock->m_pCasting = NULL;
                g_pBSNet->ReleaseMsg(pMsg);
                return 2;
            }
        }
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0x4C, 1);
        if (SkillAction_Params(pAction)[0x4C] & 1)
            SkillResult_Write(*(BYTE**)(SkillAction_Params(pAction) + 0x50), pMsg);
        GObj_SendToRegion(pChar, pMsg);
    }
    if (!ParamDword(SkillAction_Params(pAction), 0x40) || (DWORD)pRow->Action_CastingTime > 0)
        EngageSkill(pChar, pAction);
    pSkillBlock->m_pCasting = NULL;
    return 0;
}
