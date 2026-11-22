#include "NavMesh_new/RegionManagerBody.h"
#include "SR_GameServer/skill/SkillAction.h"

#include <math.h>
#include <stdlib.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerCommon/RefRecords.h"
#include "SR_GameServer/FleaMarket.h"
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameNet.h"
#include "SR_GameServer/GameServerExtern.h"
#include "SR_GameServer/GameWorldExtern.h"
#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPCState.h"
#include "SR_GameServer/GSkillObject.h"
#include "SR_GameServer/SkillArea.h"
#include "SR_GameServer/SkillAttack.h"
#include "SR_GameServer/skill/SkillGlobal.h"

// SkillAction_Kind0.cpp: the handler of the action kind 0 (CheckSkillPreEngageCondition, the
// attacks) and the destination of a moving attack (sub_5862E0).

// 0xC82624 (AISkill.cpp): the skill traces are logged.
extern DWORD g_bLogDeadSkill;

namespace
{

typedef std::vector<SKILLOBJ_TARGET> SkillTargetVector;

inline const RefSkill* SkillRow(const CSkillData* pSkill)
{
    return reinterpret_cast<const RefSkill*>(pSkill);
}
inline DWORD& ParamDword(BYTE* pParams, int nOffset)
{
    return *(DWORD*)(pParams + nOffset);
}
inline SkillTargetVector& TargetsOf(BYTE* pTargetBlock)
{
    return *(SkillTargetVector*)(pTargetBlock + 0x3C);
}
inline GOBJ_PLACE* PlaceOf(CGObj* pObj)
{
    return (GOBJ_PLACE*)((BYTE*)pObj + 0x7C);
}

// The entry of the 14-byte list +0x4C of a target block: a region and an integer position.
#pragma pack(push, 1)
struct SKILL_TARGET_POS
{
    WORD    wRegionID;      // +00
    int     nX;             // +02
    int     nY;             // +06
    int     nZ;             // +0A
};
#pragma pack(pop)
C_ASSERT(sizeof(SKILL_TARGET_POS) == 14);

} // namespace

// sub_5862E0 (first in eax, action in ebx, character in edi; second, third pushed): the place a
// moving attack ends at: with pTel3 short of the first target by both BC radii, else at the
// first position of the target block; a destination farther than the range (pTel3 / pTel /
// pTel2 +4) is cut to the range. 1 and the place (+0x54 of the parameter block, flag 8 or 2 in
// +0x4C) when the move is allowed, else 0.
int SkillAction_CalcMoveDest(const DWORD* pTel, CSkillAction* pAction, CGObjChar* pChar,
                             const DWORD* pTel2, const DWORD* pTel3)
{
    CGObj* pObj = GObj_Cast(pChar);
    GOBJ_PLACE place = *PlaceOf(pObj);
    float fRange = 0.0f;
    float fOffset = 0.0f;
    GOBJ_PLACE dest;
    dest.x = 0.0f;
    dest.y = 0.0f;
    dest.z = 0.0f;
    dest.dw00 = 0;
    dest.dw04 = 0;
    dest.wRegionID = 0;
    BYTE* pTargets = SkillAction_Targets(pAction);
    if (pTel3)
    {
        SkillTargetVector& vec = TargetsOf(pTargets);
        if (vec.empty())
            return 0;
        fRange = (float)(double)pTel3[1];
        SkillAction_Params(pAction)[0x4C] |= 8;
        CGObj* pTarget = (CGObj*)Game_FindObjectByID(TargetsOf(SkillAction_Targets(pAction))[0].dwGameID);
        if (!pTarget || !pTarget->IsChar())
            return 0;
        GOBJ_PLACE target = *PlaceOf(pTarget);
        dest.wRegionID = target.wRegionID;
        dest.x = target.x;
        dest.y = target.y;
        dest.z = target.z;
        int nRadius = pChar->GetBCRadius();
        nRadius += ((CGObjChar*)pTarget)->GetBCRadius();
        fOffset = (float)nRadius;
    }
    else
    {
        std::vector<SKILL_TARGET_POS>& vecPos =
            *(std::vector<SKILL_TARGET_POS>*)(pTargets + 0x4C);
        if (vecPos.empty())
            return 0;
        if (pTel)
        {
            fRange = (float)(double)pTel[1];
            SkillAction_Params(pAction)[0x4C] |= 8;
        }
        else if (pTel2)
        {
            fRange = (float)(double)pTel2[1];
            SkillAction_Params(pAction)[0x4C] |= 2;
        }
        const SKILL_TARGET_POS& pos =
            (*(std::vector<SKILL_TARGET_POS>*)(SkillAction_Targets(pAction) + 0x4C))[0];
        dest.wRegionID = pos.wRegionID;
        dest.x = (float)pos.nX;
        dest.y = (float)pos.nY;
        dest.z = (float)pos.nZ;
    }

    WORD wDestRegion = dest.wRegionID;
    float vFrom[3] = { place.x, place.y, place.z };
    WORD wCharRegion;
    const WORD* pCharRegion = pObj->GetRegionID(&wCharRegion);
    float vOffset[3];
    Region_GetOffset(vOffset, &dest.x, vFrom, pCharRegion, &wDestRegion);
    float fSquare = vOffset[0] * vOffset[0] + vOffset[1] * vOffset[1] + vOffset[2] * vOffset[2];
    if (fRange < sqrt(fSquare))
    {
        Vec3_Normalize(vOffset);
        dest.wRegionID = place.wRegionID;
        vOffset[0] *= fRange;
        vOffset[1] *= fRange;
        vOffset[2] *= fRange;
        dest.x = place.x + vOffset[0];
        dest.y = place.y + vOffset[1];
        dest.z = vOffset[2] + place.z;
        Region_Normalize(&dest.x, &dest.wRegionID);
    }
    else if (pTel3)
    {
        Vec3_Normalize(vOffset);
        vOffset[0] *= fOffset;
        vOffset[1] = (float)(0.0 * fOffset);
        vOffset[2] *= fOffset;
        dest.x -= vOffset[0];
        dest.y -= vOffset[1];
        dest.z -= vOffset[2];
    }

    // The move is checked from the region of the character's place on (its +8; the original
    // passes the address of the region field of both places).
    pChar->m_SkillBlock.m_dw1D4 = 1;
    int nPCorCOS = (pObj->IsPC() || pObj->IsCOS()) ? 1 : 0;
    DWORD dwResult = g_pRegionManager->ResolveMove(nPCorCOS, 1,
                                                   (GOBJ_PLACE*)&place.wRegionID,
                                                   (GOBJ_PLACE*)&dest.wRegionID, 0, pObj);
    if (dwResult & 0x10000000)
    {
        pChar->m_SkillBlock.m_dw1D4 = 0;
        return 0;
    }
    BYTE* pPlace = SkillPlace_New();
    *(BYTE**)(SkillAction_Params(pAction) + 0x54) = pPlace;
    *(WORD*)(pPlace + 6) = dest.wRegionID;
    *(int*)(pPlace + 8) = (int)dest.x;
    *(int*)(pPlace + 0xC) = (int)dest.y;
    *(int*)(pPlace + 0x10) = (int)dest.z;
    return 1;
}

// CheckSkillPreEngageCondition (0x586700): event 0 checks the request and takes the costs (an
// attack without casting time hits at once), event 2 the end of the casting (the hit and the
// 0xB071 result to the region), event 6 a cancel; 4 for other events.
int __cdecl CheckSkillPreEngageCondition(int nEvent, CGObjChar* pChar, CSkillAction* pAction,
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
        return 4;

    if (nEvent == 0)
    {
        WORD wError = CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 0xFFFF);
        if (wError)
        {
            if (g_bLogDeadSkill)
                LogPrintf(0x3000000, "CheckSkillPreEngageCondition() FALSE [Result:%d]", wError);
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
            dwMP = (DWORD)(__int64)(pObj->GetParam(0x8D) / 100.0 * (double)dwMP);
        }
        static const int s_anMPReduce[] = { SKILLPTR_GET_WIMD, SKILLPTR_GET_BDMD,
                                            SKILLPTR_GET_HLMD };
        for (int i = 0; i < 3; ++i)
        {
            const DWORD* pID = SkillData_Ptr(pSkill, s_anMPReduce[i]);
            if (!pID)
                continue;
            const DWORD* pParam = pSkillBlock->FindParam(*pID);
            if (!pParam)
                continue;
            DWORD& dwMP = ParamDword(SkillAction_Params(pAction), 0x14);
            dwMP = (DWORD)(__int64)((1.0 - (double)pParam[1] / 100.0) * (double)dwMP);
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
        if (!pRow->Action_CastingTime)
        {
            const DWORD* pEfr1 = SkillData_Ptr(pSkill, SKILLPTR_efr1);
            if (pEfr1
                && SkillArea_CollectTargets(pChar, SkillAction_Targets(pAction), pSkill,
                                            (const SKILL_AREA*)pEfr1, 0))
            {
                return 2;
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
            const DWORD* p2EC = SkillData_Ptr(pSkill, SKILLPTR_tele);
            if ((p2EC || SkillData_Ptr(pSkill, SKILLPTR_tel2)
                 || SkillData_Ptr(pSkill, SKILLPTR_tel3))
                && !SkillAction_CalcMoveDest(p2EC, pAction, pChar,
                                             SkillData_Ptr(pSkill, SKILLPTR_tel2),
                                             SkillData_Ptr(pSkill, SKILLPTR_tel3)))
            {
                return 2;
            }
        }
        *(WORD*)((BYTE*)pAction + 6) = 0x3002;
        *(DWORD*)((BYTE*)pAction + 8) = GetTickCount();
        pSkillBlock->AddAction(pAction);
        if (pRow->Action_ReuseDelay && pObj->IsPC())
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

    // Event 2 (and an event 0 with casting time): the end of the casting.
    pSkill = SkillAction_GetSkill(pAction);
    if ((DWORD)SkillRow(pSkill)->Action_CastingTime > 0)
    {
        if (!*(DWORD*)((BYTE*)pAction + 0x10)
            || CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 0x1C))
        {
            pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
            pSkillBlock->m_pCasting = NULL;
            return 2;
        }
    }
    std::vector<DWORD> vecLocal;    // constructed and destroyed only
    pSkill = SkillAction_GetSkill(pAction);
    const RefSkill* pRow = SkillRow(pSkill);
    if (pRow->Action_CastingTime
        && GetTickCount() - *(DWORD*)((BYTE*)pAction + 8) <= (DWORD)pRow->Action_CastingTime)
    {
        return 0;
    }
    if ((DWORD)pRow->Action_CastingTime > 0)
    {
        if (CheckSkillPreEngageCondition_2_wrap(pAction, pChar, 8))
        {
            pSkillBlock->SendResult(2, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
            pSkillBlock->m_pCasting = NULL;
            return 2;
        }
        CMsg* pMsg = GameMsg_Alloc(0xB071);
        BYTE byOne = 1;
        pMsg->WriteBytes(&byOne, 1);
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0xC, 4);
        SkillAction_Params(pAction)[0x4C] = 0;
        const DWORD* pEfr1 = SkillData_Ptr(pSkill, SKILLPTR_efr1);
        if (pEfr1
            && SkillArea_CollectTargets(pChar, SkillAction_Targets(pAction), pSkill,
                                        (const SKILL_AREA*)pEfr1, 0))
        {
            pSkillBlock->m_pCasting = NULL;
            g_pBSNet->ReleaseMsg(pMsg);
            return 2;
        }
        CSkillAction* pLinked = pSkillBlock->m_pLinkedAction;
        if (pLinked)
        {
            *(const CSkillData**)(SkillAction_Params(pAction) + 0x78) =
                SkillAction_GetSkill(pLinked);
        }
        const CSkillData* pSecond = *(const CSkillData**)(SkillAction_Params(pAction) + 0x78);
        if (pSecond)
        {
            const DWORD* pAreaEfr = SkillData_Ptr(pSkill, SKILLPTR_efr1);
            const DWORD* pAtt = SkillData_Ptr(pSkill, SKILLPTR_att);
            if (pAtt && pAtt[4])
                pAreaEfr = SkillData_Ptr(pSecond, SKILLPTR_efr1);
            if (pAreaEfr && SkillData_589D20(pSkill))
            {
                WORD wAttackError = SkillArea_CollectTargets(
                    pChar, SkillAction_Targets(pAction), pSkill, (const SKILL_AREA*)pAreaEfr, 1);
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
        if (pObj->IsPC())
        {
            SkillTargetVector& vec = TargetsOf(SkillAction_Targets(pAction));
            for (SkillTargetVector::iterator it = vec.begin(); it != vec.end(); ++it)
            {
                // BUG(GS-1194): a target that left the game is not checked.
                CGObj* pTarget = (CGObj*)Game_FindObjectByID(it->dwGameID);
                if (pTarget->IsPC() && pObj->IsPC() && !SkillData_589D20(pSkill))
                    GObjPC_OnAttackPC((CGObjPC*)pChar, (CGObjChar*)pTarget, 0);
            }
        }
        const DWORD* p2EC = SkillData_Ptr(pSkill, SKILLPTR_tele);
        if ((p2EC || SkillData_Ptr(pSkill, SKILLPTR_tel2)
             || SkillData_Ptr(pSkill, SKILLPTR_tel3))
            && !SkillAction_CalcMoveDest(p2EC, pAction, pChar,
                                         SkillData_Ptr(pSkill, SKILLPTR_tel2),
                                         SkillData_Ptr(pSkill, SKILLPTR_tel3)))
        {
            g_pBSNet->ReleaseMsg(pMsg);
            return 2;
        }
        pMsg->WriteBytes(SkillAction_Targets(pAction) + 0x14, 4);
        pMsg->WriteBytes(SkillAction_Params(pAction) + 0x4C, 1);
        if (SkillAction_Params(pAction)[0x4C] & 1)
            SkillResult_Write(*(BYTE**)(SkillAction_Params(pAction) + 0x50), pMsg);
        if (SkillAction_Params(pAction)[0x4C] & 0xA)
            SkillPlace_Write(*(BYTE**)(SkillAction_Params(pAction) + 0x54), pMsg);
        GObj_SendToRegion(pChar, pMsg);
    }
    else
    {
        pSkillBlock->SendResult(1, 0, ParamDword(SkillAction_Params(pAction), 0xC), 0);
    }
    if (!ParamDword(SkillAction_Params(pAction), 0x40) || (DWORD)pRow->Action_CastingTime > 0)
        EngageSkill(pChar, pAction);
    pSkillBlock->m_pCasting = NULL;
    return 2;
}
