#include "GameServer/SkillAttack.h"

#include <stdlib.h>
#include <list>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/RefDataObj.h"
#include "ServerCommon/RefRecords.h"
#include "GameServer/Formulae.h"
#include "GameServer/GameExtern.h"              // GetSingleton_D6A9B4
#include "GameServer/GameMath.h"
#include "GameServer/GameServerExtern.h"        // Game_FindObjectByID
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GCharAutoCommandActor.h"   // GObjChar_GetWeaponTypeID
#include "GameServer/GItemExpendableUse.h"      // GObjPC_4E4D00
#include "GameServer/GObjChar.h"
#include "GameServer/GObjCOS.h"
#include "GameServer/GObjMover.h"               // Vec3_ToInt
#include "GameServer/GObjPC.h"                  // GObjPC_GetParty, Party_GiveHwanPoints
#include "GameServer/GSkillObject.h"            // GObjChar_Slot405
#include "GameServer/Manager_D6A9B4.h"
#include "GameServer/SkillAction.h"             // SkillAction_Params
#include "GameServer/SkillData.h"
#include "GameServer/SkillGlobal.h"

// SkillAttack.cpp: the attack of a skill and the abnormal states of its hits.

const DWORD g_adwBurnValueByLevel[141] =
{
       0,    8,    9,   11,   12,   14,   15,   17,   19,   20,
      22,   24,   26,   29,   31,   33,   36,   39,   41,   44,
      47,   50,   54,   57,   61,   64,   68,   72,   76,   81,
      85,   90,   95,  100,  106,  111,  117,  123,  129,  136,
     142,  149,  157,  164,  172,  180,  189,  197,  206,  216,
     226,  236,  246,  257,  268,  280,  292,  305,  318,  331,
     345,  359,  374,  389,  405,  422,  439,  457,  475,  494,
     513,  533,  554,  576,  598,  621,  645,  670,  695,  721,
     749,  777,  806,  835,  866,  898,  931,  965, 1000, 1036,
    1074, 1112, 1152, 1193, 1236, 1280, 1325, 1371, 1419, 1469,
    1520, 1573, 1627, 1683, 1741, 1800, 1862, 1925, 1991, 2058,
    2127, 2199, 2272, 2348, 2427, 2507, 2590, 2676, 2764, 2855,
    2949, 3045, 3145, 3247, 3352, 3461, 3573, 3688, 3806, 3928,
    4054, 4183, 4316, 4454, 4595, 4740, 4890, 5044, 5202, 5365,
    5533,
};

namespace
{

// (double)0.1f: the floor of a level state's chance is a tenth of its float base chance.
const double SKILL_STATE_MIN_CHANCE_RATE = 0.1000000014901161;
// The tick interval of a state without 'puls'.
const DWORD SKILL_STATE_DEFAULT_INTERVAL = 2000;

// The roll flags of an abnormal state (the kind in the top byte; CGCharSkillBlock::Roll).
inline DWORD StateRollFlags(DWORD dwKind)
{
    return dwKind << 24;
}

// The interval of a ticking state: 'puls' +0, else 2000 ms.
inline DWORD StateInterval(const CSkillData* pSkill)
{
    const DWORD* pPuls = SkillData_Ptr(pSkill, SKILLPTR_puls);
    if (pPuls)
        return *pPuls;
    return SKILL_STATE_DEFAULT_INTERVAL;
}

// The end of every granted state: who caused it and on whom.
void SetStateSource(Skill::sAbnormalStatus* pStatus, CGObjChar* pAttacker, CGObjChar* pTarget)
{
    CGObj* pObj = GObj_Cast(pAttacker);
    WORD wTypeID;
    pStatus->dwCasterID = pObj->m_dwGameID;
    pStatus->w54 = *pObj->GetTID(&wTypeID);
    pStatus->dw50 = GObj_Cast(pTarget)->m_dwGameID;
    pStatus->dw58 = 0;
    pStatus->dwPvPValue = 0;
    if (pObj->IsPC())
        pStatus->dw58 = pObj->GetJID();
}

// A new state of the index at the end of the hit's states.
Skill::sAbnormalStatus* NewState(Skill::sTargetHitResult* pHit, BYTE byIndex)
{
    Skill::sAbnormalStatus* pStatus = pHit->NewStatus();
    AbnormalStatus_SetIndex(pStatus, byIndex);
    return pStatus;
}

// ---------------------------------------------------------------------------------------------
// The resist states: +0 the amount, +4 the chance (also +0x14 of fz / fb / es / bu), +8 a value.

enum RESIST_STATE
{
    RESIST_FZ, RESIST_FB, RESIST_ES, RESIST_BU, RESIST_PS, RESIST_ZB,
};

struct RESIST_STATE_INFO
{
    int     nPtr;           // SKILLPTR_*
    WORD    wResistParam;   // the target's resistance in percent
    WORD    wReduceParam;   // the target's flat reduction of the amount
    DWORD   dwRollKind;
    BYTE    byIndex;        // the status index
    DWORD   dwBit;          // the bit of the result
};

const RESIST_STATE_INFO g_aResistState[] =
{
    { SKILLPTR_fz, 27, 145, 1, 0, 0x01 },
    { SKILLPTR_fb, 28, 146, 2, 1, 0x02 },
    { SKILLPTR_es, 29, 147, 3, 3, 0x04 },
    { SKILLPTR_bu, 30, 148, 4, 2, 0x08 },
    { SKILLPTR_ps, 31, 149, 5, 4, 0x10 },
    { SKILLPTR_zb, 32, 150, 6, 5, 0x20 },
};

// One resist state: the attacker's roll on the chance (+ the target's parameter 169), the
// target's resistance, the amount less the target's reduction. TRUE when the state was added.
BOOL ApplyResistState(int nState, Skill::sTargetHitResult* pHit, CGObjChar* pTarget,
                      CGObjChar* pAttacker, const CSkillData* pSkill, int nBonus)
{
    const RESIST_STATE_INFO& info = g_aResistState[nState];
    const DWORD* pValue = SkillData_Ptr(pSkill, info.nPtr);
    CGObj* pTargetObj = GObj_Cast(pTarget);
    if (!pAttacker->m_SkillBlock.Roll(nBonus + pValue[1], StateRollFlags(info.dwRollKind)))
        return FALSE;
    int nResist = (int)pTargetObj->GetParam(info.wResistParam);
    if (nResist >= 100)
        return FALSE;
    int nAmount = (int)((double)(100 - nResist) / 100.0 * (double)pValue[0]);
    if (nState == RESIST_PS)
    {
        const DWORD* pRptu = SkillData_Ptr(pSkill, SKILLPTR_GET_RPTU);
        if (pRptu)
        {
            const DWORD* pParam = pAttacker->m_SkillBlock.FindParam(*pRptu);
            if (pParam)
                nAmount += pParam[1];
        }
    }
    nAmount -= (int)pTargetObj->GetParam(info.wReduceParam);
    if (nAmount <= 0)
        return FALSE;

    Skill::sAbnormalStatus* pStatus = NewState(pHit, info.byIndex);
    if (nState == RESIST_BU || nState == RESIST_PS)
        pStatus->dwInterval = StateInterval(pSkill);
    pStatus->byLevel = 0;
    pStatus->wLevel2 = (WORD)nAmount;
    switch (nState)
    {
    case RESIST_FZ:
    case RESIST_FB:
    case RESIST_ES:
        pStatus->dw14 = pValue[1];
        break;
    case RESIST_BU:
        pStatus->f20 = 1.0f;
        pStatus->dw14 = pValue[1];
        pStatus->w24 = (WORD)g_adwBurnValueByLevel[pValue[2]];
        break;
    }
    pStatus->dwDuration = GetSingleton_CFormulae()->GetCountCost(info.byIndex, pStatus->wLevel2);
    if (nState == RESIST_ES)
    {
        pStatus->dw28 = pValue[2];
    }
    else if (nState == RESIST_PS)
    {
        pStatus->dw38 = pValue[2];
        const DWORD* pRpdu = SkillData_Ptr(pSkill, SKILLPTR_GET_RPDU);
        if (pRpdu)
        {
            const DWORD* pParam = pAttacker->m_SkillBlock.FindParam(*pRpdu);
            if (pParam)
                pStatus->dw38 += pParam[1];
        }
    }
    SetStateSource(pStatus, pAttacker, pTarget);
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// The level states: +0 the duration, +4 the chance, +8 the level, +0xC .. the values the
// status keeps (STATE_VALUE).

struct STATE_VALUE
{
    BYTE    byOffset;       // the DWORD of sAbnormalStatus, 0: none
    BYTE    byValue;        // the DWORD of the skill value
};

struct LEVEL_STATE_INFO
{
    int         nPtr;           // SKILLPTR_*
    int         nResist;        // CGCharSkillBlock::GetStatusResist index
    DWORD       dwRollKind;
    BYTE        byIndex;        // the status index
    DWORD       dwBit;
    BOOL        bInterval;      // a ticking state ('puls')
    BOOL        bOwnLevel;      // level 0 takes the attacker's (sl, st)
    STATE_VALUE aValue[3];
};

#define STATE_OFS(field) ((BYTE)FIELD_OFFSET(Skill::sAbnormalStatus, field))

enum { LEVEL_STATE_ST = 7 };

const LEVEL_STATE_INFO g_aLevelState[] =
{
    { SKILLPTR_se,    0,  7,  6, 0x00000040, FALSE, FALSE, { { 0, 0 } } },
    { SKILLPTR_rt,    1,  8,  7, 0x00000080, FALSE, FALSE, { { 0, 0 } } },
    { SKILLPTR_sl,    2,  9,  8, 0x00000100, FALSE, TRUE,  { { 0, 0 } } },
    { SKILLPTR_fe,    3, 10,  9, 0x00000200, FALSE, FALSE, { { 0, 0 } } },
    { SKILLPTR_my,    4, 11, 10, 0x00000400, TRUE,  FALSE, { { STATE_OFS(dw3C), 3 } } },
    { SKILLPTR_bl,    5, 12, 11, 0x00000800, TRUE,  FALSE,
      { { STATE_OFS(dw38), 3 }, { STATE_OFS(dw40), 4 } } },
    { SKILLPTR_dn,    6, 14, 13, 0x00002000, FALSE, FALSE, { { STATE_OFS(dw48), 3 } } },
    { SKILLPTR_st,    7, 15, 14, 0x00004000, FALSE, TRUE,  { { 0, 0 } } },
    { SKILLPTR_ds,    8, 17, 15, 0x00008000, TRUE,  FALSE, { { STATE_OFS(dw44), 3 } } },
    { SKILLPTR_ca,    9, 18, 16, 0x00010000, TRUE,  FALSE, { { 0, 0 } } },
    { SKILLPTR_cssr, 12, 19, 19, 0x00080000, FALSE, FALSE, { { STATE_OFS(dw38), 3 } } },
    { SKILLPTR_csit, 13, 20, 20, 0x00100000, FALSE, FALSE, { { STATE_OFS(dw38), 3 } } },
    { SKILLPTR_cspd, 10, 21, 17, 0x00020000, FALSE, FALSE, { { STATE_OFS(dw34), 3 } } },
    { SKILLPTR_csmd, 11, 22, 18, 0x00040000, FALSE, FALSE, { { STATE_OFS(dw34), 3 } } },
    { SKILLPTR_cshp, 14, 23, 21, 0x00200000, FALSE, FALSE,
      { { STATE_OFS(dw2C), 3 }, { STATE_OFS(dw34), 4 }, { STATE_OFS(dw38), 5 } } },
    { SKILLPTR_csmp, 15, 24, 22, 0x00400000, FALSE, FALSE,
      { { STATE_OFS(dw2C), 3 }, { STATE_OFS(dw34), 4 }, { STATE_OFS(dw38), 5 } } },
};

// The level of a state with an own level of 0: a siege object attacker's slot 405, else a
// tenth of the attacker's level.
int AttackerStateLevel(CGObjChar* pAttacker)
{
    CGObj* pObj = GObj_Cast(pAttacker);
    if (pObj->IsSiegeObjectType2())
        return (BYTE)GObjChar_Slot405(pAttacker);
    return pObj->GetLevel() / 10;
}

// The target's resistance lowers the chance: its value is halved once per level the skill is
// above the resistance's level.
int ResistedChance(CGObjChar* pTarget, int nResist, DWORD dwSkillLevel, int nChance, int nBonus)
{
    int nResistLevel;
    int nResistValue;
    int nItemResist;
    pTarget->m_SkillBlock.GetStatusResist(nResist, &nResistLevel, &nResistValue, &nItemResist);
    if (nResistLevel)
    {
        int nDiff = (int)dwSkillLevel - nResistLevel;
        while (nDiff > 0)
        {
            nResistValue /= 2;
            --nDiff;
        }
    }
    int nTotal = nBonus + nChance - nResistValue;
    if (nItemResist && nTotal > 0)
        nTotal = (int)((1.0 - (double)nItemResist / 100.0) * (double)nTotal);
    return nTotal;
}

// One level state: duration and chance fall with the level of the target above 10 * level
// (2.5 % / 5 % per level, at least half / a tenth of the base).
BOOL ApplyLevelState(int nState, Skill::sTargetHitResult* pHit, CGObjChar* pTarget,
                     CGObjChar* pAttacker, const CSkillData* pSkill, int nBonus, int nHas169)
{
    const LEVEL_STATE_INFO& info = g_aLevelState[nState];
    const DWORD* pValue = SkillData_Ptr(pSkill, info.nPtr);
    int nLevel = (int)pValue[2];
    if (info.bOwnLevel && !nLevel)
        nLevel = AttackerStateLevel(pAttacker);
    int nLevelDiff = GObj_Cast(pTarget)->GetLevel() - 10 * (nLevel + nHas169);
    if (nLevelDiff < 0)
        nLevelDiff = 0;
    int nDuration = (int)((1.0 - (double)nLevelDiff * 2.5 / 100.0) * (double)pValue[0]);
    float fChance = (float)pValue[1];
    int nChance = (int)((1.0 - (double)(5 * nLevelDiff) / 100.0) * fChance);
    int nMinDuration = (int)((double)pValue[0] * 0.5);
    int nMinChance = (int)(fChance * SKILL_STATE_MIN_CHANCE_RATE);
    if (nDuration < nMinDuration)
        nDuration = nMinDuration;
    if (nChance < nMinChance)
        nChance = nMinChance;
    int nTotal = ResistedChance(pTarget, info.nResist, pValue[2], nChance, nBonus);
    if (!pAttacker->m_SkillBlock.Roll(nTotal, StateRollFlags(info.dwRollKind)))
        return FALSE;

    Skill::sAbnormalStatus* pStatus = NewState(pHit, info.byIndex);
    if (info.bInterval)
        pStatus->dwInterval = StateInterval(pSkill);
    pStatus->wLevel2 = 0;
    pStatus->byLevel = (BYTE)nLevel;
    pStatus->dwDuration = (DWORD)nDuration;
    for (int i = 0; i < 3 && info.aValue[i].byOffset; ++i)
    {
        *(DWORD*)((BYTE*)pStatus + info.aValue[i].byOffset) = pValue[info.aValue[i].byValue];
    }
    SetStateSource(pStatus, pAttacker, pTarget);
    return TRUE;
}

// 'tb': the duration is one of the non-zero bytes of +0 (in seconds) at random, the chance as
// for the level states without the duration; +0xC (+ the attacker's 'TRAA' parameter) to
// +0x1C of the status.
BOOL ApplyStateTB(Skill::sTargetHitResult* pHit, CGObjChar* pTarget, CGObjChar* pAttacker,
                  const CSkillData* pSkill, int nBonus, int nHas169)
{
    const DWORD* pValue = SkillData_Ptr(pSkill, SKILLPTR_tb);
    int nLevelDiff = GObj_Cast(pTarget)->GetLevel() - 10 * (nHas169 + (int)pValue[2]);
    if (nLevelDiff < 0)
        nLevelDiff = 0;
    float fChance = (float)pValue[1];
    int nMinChance = (int)(fChance * SKILL_STATE_MIN_CHANCE_RATE);
    int nChance = (int)((1.0 - (double)(5 * nLevelDiff) / 100.0) * fChance);
    if (nChance < nMinChance)
        nChance = nMinChance;
    int nTotal = ResistedChance(pTarget, 16, pValue[2], nChance, nBonus);

    // ab[0 .. 3] the bytes of +0, ab[4 ..] the non-zero ones in order.
    BYTE ab[8];
    *(DWORD*)ab = pValue[0];
    *(DWORD*)(ab + 4) = 0;
    int nCount = 0;
    for (int i = 0; i < 4; ++i)
    {
        if (ab[i])
            ab[4 + nCount++] = ab[i];
    }
    // BUG(GS-1332): a 'tb' whose +0 is 0 divides by a count of 0.
    BYTE byPick = (BYTE)(rand() % nCount + 4);
    if (!pAttacker->m_SkillBlock.Roll(nTotal, StateRollFlags(25)))
        return FALSE;

    Skill::sAbnormalStatus* pStatus = NewState(pHit, 0x18);
    pStatus->wLevel2 = 0;
    pStatus->dwDuration = 1000 * ab[byPick];
    pStatus->byLevel = (BYTE)pValue[2];
    pStatus->dw1C = pValue[3];
    const DWORD* pTraa = SkillData_Ptr(pSkill, SKILLPTR_GET_TRAA);
    if (pTraa)
    {
        const DWORD* pParam = pAttacker->m_SkillBlock.FindParam(*pTraa);
        if (pParam)
            pStatus->dw1C += pParam[1];
    }
    SetStateSource(pStatus, pAttacker, pTarget);
    return TRUE;
}

} // namespace

// sub_590680
DWORD SkillAttack_ApplyAbnormalStates(Skill::sTargetHitResult* pHit, CGObjChar* pTarget,
                                      CGObjChar* pAttacker, const CSkillData* pSkill,
                                      const DWORD* pdwShield)
{
    CGObj* pTargetObj = GObj_Cast(pTarget);
    if (pTargetObj->IsVehicle() || pHit->by05 == 2 || pTargetObj->IsSiegeStruct())
        return 0;

    DWORD dwResult = 0;
    int nBonus = (int)pTargetObj->GetParam(169);
    int nHas169 = nBonus != 0;
    BOOL bBlocked = FALSE;
    BOOL bStunBlocked = FALSE;
    if (pdwShield)
    {
        DWORD dwShield = *pdwShield;
        if ((dwShield & 8) && !SkillData_Ptr(pSkill, SKILLPTR_st))
            bBlocked = TRUE;
        if (SkillData_Ptr(pSkill, SKILLPTR_st))
        {
            const DWORD* pAtt = SkillData_Ptr(pSkill, SKILLPTR_att);
            // BUG(GS-1333): only set with a shield, and a shield keeps 'st' away anyway.
            if (pAtt && (*pAtt & 4) && (dwShield & 4))
                bStunBlocked = TRUE;
        }
    }

    for (int i = 0; i < (int)(sizeof(g_aResistState) / sizeof(g_aResistState[0])); ++i)
    {
        if (SkillData_Ptr(pSkill, g_aResistState[i].nPtr) && !bBlocked
            && ApplyResistState(i, pHit, pTarget, pAttacker, pSkill, nBonus))
        {
            dwResult |= g_aResistState[i].dwBit;
        }
    }
    for (int i = 0; i < (int)(sizeof(g_aLevelState) / sizeof(g_aLevelState[0])); ++i)
    {
        if (!SkillData_Ptr(pSkill, g_aLevelState[i].nPtr))
            continue;
        if (i == LEVEL_STATE_ST ? (bStunBlocked || pdwShield) : bBlocked)
            continue;
        if (ApplyLevelState(i, pHit, pTarget, pAttacker, pSkill, nBonus, nHas169))
            dwResult |= g_aLevelState[i].dwBit;
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_tb) && !bBlocked
        && ApplyStateTB(pHit, pTarget, pAttacker, pSkill, nBonus, nHas169))
    {
        return dwResult | 0x1000000;
    }
    return dwResult;
}

// ---------------------------------------------------------------------------------------------
// The attack (sub_58E5F0) and its knock-down test (sub_58E540).

// sub_58E540
BYTE SkillAttack_CanKnockDown(CGObjChar* pTarget)
{
    CGObj* pObj = GObj_Cast(pTarget);
    const RefObjChar* pRef = (const RefObjChar*)pObj->m_pRecord->m_pRefObj;
    if (!(pRef->Knockdown & 1) || pObj->GetMotionState() == 8)
        return 0;
    CGObjChar* pRider;
    if (pObj->IsPC())
    {
        pRider = pTarget;
        if (pObj->m_pLifeState[0x0E] == 1)
        {
            if (!GObjPC_GetRide(pRider))
                BSAssertFail();
            return 0;
        }
        if (pObj->GetMotionState() == 18 || pObj->GetMotionState() == 4)
            return 0;
        if (*(BYTE**)((BYTE*)&pTarget->m_SkillBlock + 0x1DC))   // a shield
            return 0;
    }
    else if (pObj->IsVehicle() || pObj->IsCart())
    {
        pRider = static_cast<CGObjCOS*>(pTarget)->m_pOwner;
        if (pRider && GObj_Cast(pRider)->m_pLifeState[0x0E] == 1)
        {
            if (!GObjPC_GetRide(pRider))
                BSAssertFail();
            return 0;
        }
    }
    return 1;
}

namespace
{

typedef std::vector<SKILLOBJ_TARGET> AttackTargetVector;

// The parameter block of the action (+0x08 the skill, +0x40 1: a target died, +0x4C flags,
// +0x50 the hit result, +0x78 the second skill of 'att' +0x10).
inline const CSkillData* Params_Skill(BYTE* pParams)
{
    return *(const CSkillData**)(pParams + 0x08);
}
inline Skill::sHitResult*& Params_HitResult(BYTE* pParams)
{
    return *(Skill::sHitResult**)(pParams + 0x50);
}
inline const CSkillData* Params_SecondSkill(BYTE* pParams)
{
    return *(const CSkillData**)(pParams + 0x78);
}

// The shield of a character (its block +0x1DC: +0x18 the actor, +8 the skill with 'pw'; +0x5C
// -> +8 the capacity).
inline BYTE* Char_Shield(CGObjChar* pChar)
{
    return *(BYTE**)((BYTE*)&pChar->m_SkillBlock + 0x1DC);
}
inline const DWORD* Shield_Pw(BYTE* pShield)
{
    return SkillData_Ptr(*(const CSkillData**)(*(BYTE**)(pShield + 0x18) + 8), SKILLPTR_pw);
}
inline DWORD Shield_Capacity(BYTE* pShield)
{
    return *(DWORD*)(*(BYTE**)(*(BYTE**)(pShield + 0x18) + 0x5C) + 8);
}

// The roll flags of a hit: the kind in the top byte, the skill ID below.
inline DWORD HitRollFlags(DWORD dwKind, const CSkillData* pSkill)
{
    return (SkillData_GetID(pSkill) & 0xFFFFFF) | (dwKind << 24);
}

// The parameters that make a skill without 'att' / 'ck' still hit (the states, the absorbs,
// the threats), in the order the binary tests them; 'efr1' [1] 6 does too.
const int s_anNoAttackHitParam[] =
{
    SKILLPTR_fz, SKILLPTR_fb, SKILLPTR_es, SKILLPTR_bu, SKILLPTR_ps, SKILLPTR_zb,
    SKILLPTR_se, SKILLPTR_rt, SKILLPTR_sl, SKILLPTR_fe, SKILLPTR_my, SKILLPTR_bl,
    SKILLPTR_dn, SKILLPTR_st, SKILLPTR_ds, SKILLPTR_ca, SKILLPTR_cssr, SKILLPTR_csit,
    SKILLPTR_cspd, SKILLPTR_pdmg, SKILLPTR_pdm2, SKILLPTR_cshp, SKILLPTR_csmp, SKILLPTR_lfst,
    SKILLPTR_tb, SKILLPTR_csmd, SKILLPTR_dtnt, SKILLPTR_tant, SKILLPTR_dttp, SKILLPTR_tnt2,
};

BOOL HasNoAttackHit(const CSkillData* pSkill)
{
    for (size_t i = 0; i < sizeof(s_anNoAttackHitParam) / sizeof(s_anNoAttackHitParam[0]); ++i)
    {
        if (SkillData_Ptr(pSkill, s_anNoAttackHitParam[i]))
            return TRUE;
    }
    const DWORD* pEfr1 = SkillData_Ptr(pSkill, SKILLPTR_efr1);
    return pEfr1 && pEfr1[1] == 6;
}

// The fields of a new target hit result both the target's and its shield's get.
void InitTargetHit(Skill::sTargetHitResult* pHit, DWORD dwTargetID)
{
    pHit->dwTargetID = dwTargetID;
    pHit->byBlockRate = 0;
    pHit->byBlocked = 0;
    pHit->byHits = 0;
    pHit->dwDamage = 0;
    pHit->dw24 = 0;
    pHit->dw38 = 0;
    pHit->dw3C = 0;
    pHit->dw54 = 0;
    pHit->dw10 = 0;
}

// The damage kind of the target for a player caster (pHit->by05): 1 a 'msch' buff of the
// caster (block +0x1F0; 'msch' is read without a check), 3 a siege object / structure, 4 a
// weapon of type 0x8000, 2 a monster with a fixed damage, else 0.
BYTE GetDamageKind(CGObjChar* pCaster, CGObjChar* pTarget)
{
    CGObj* pTargetObj = GObj_Cast(pTarget);
    BYTE* pMschBuff = *(BYTE**)((BYTE*)&pCaster->m_SkillBlock + 0x1F0);
    if (pMschBuff)
    {
        BYTE* pActor = *(BYTE**)(pMschBuff + 0x18);
        if (pActor && *SkillData_Ptr(*(const CSkillData**)(pActor + 8), SKILLPTR_msch) == 1)
            return 1;
    }
    if (pTargetObj->IsSiegeStruct() == 1 || pTargetObj->IsSiegeObjectType2() == 1)
        return 3;
    WORD wType;
    if ((*GObjChar_GetWeaponTypeID(&wType, pCaster) & 0xF800) == 0x8000)
        return 4;
    if (pTargetObj->IsMonster()
        && GetSingleton_D6A9B4()->HasRefObj(pTargetObj->GetRefObjID()) == 1)
    {
        return 2;
    }
    return 0;
}

// The fixed damage of a monster target (a WORD).
inline DWORD FixedDamageOf(CGObjChar* pTarget)
{
    return GetSingleton_D6A9B4()->GetFixedDamage(GObj_Cast(pTarget)->GetRefObjID());
}

// (DWORD)(dwValue x dwPercent / 100) with the binary's 64-bit truncation.
inline DWORD PercentOf(DWORD dwValue, DWORD dwPercent)
{
    return (DWORD)(__int64)((double)(dwValue * dwPercent) / 100.0);
}

// The shield of the target takes the hit first (pShieldSingle, kind 7): its damage against the
// shield's 'pw' (also of the second skill, 'att' +0x10 percent), the capacity left. TRUE when
// the shield covers both the physical and the magical part ('pw' [0] bits 4 / 8): the hit
// itself is then void (kind 8). Else the shield's hit is void.
BOOL ShieldTakesHit(Skill::sTargetHitResult* pShieldHit, Skill::sSingleHitResult* pShieldSingle,
                    Skill::sSingleHitResult* pSingle, BYTE* pShield, CGObjChar* pCaster,
                    CGObjChar* pTarget, const CSkillData* pSkill, BYTE* pParams,
                    const DWORD*& pdwShield)
{
    pdwShield = Shield_Pw(pShield);
    pShieldSingle->byFlags = pSingle->byFlags;
    pShieldSingle->byKind = 7;
    if (Shield_Capacity(pShield))
    {
        const FORMULA_DEFENCE* pDefence = (const FORMULA_DEFENCE*)pdwShield;
        CGCharSkillBlock& block = pCaster->m_SkillBlock;
        pShieldSingle->dwPhyDamage = GetSingleton_CFormulae()->CalcPhyDamageToObject(
            pSkill, pCaster, pTarget, pShieldSingle->byFlags,
            block.GetSkillMasteryLevel(pSkill), pDefence);
        int nMag = GetSingleton_CFormulae()->CalcMagDamageToObject(
            pSkill, pCaster, pTarget, pShieldSingle->byFlags,
            block.GetSkillMasteryLevel(pSkill), pDefence);
        pShieldSingle->dwMagDamage = nMag;
        pShieldSingle->dwDamage = pShieldSingle->dwPhyDamage + nMag;
        const DWORD* pAtt = SkillData_Ptr(pSkill, SKILLPTR_att);
        const CSkillData* pSecond = NULL;
        if (pAtt && pAtt[4] && Params_SecondSkill(pParams))
        {
            pSecond = Params_SecondSkill(pParams);
            int nPhy2 = GetSingleton_CFormulae()->CalcPhyDamageToObject(
                pSecond, pCaster, pTarget, pShieldSingle->byFlags,
                block.GetSkillMasteryLevel(pSkill), pDefence);
            int nMag2 = GetSingleton_CFormulae()->CalcMagDamageToObject(
                pSecond, pCaster, pTarget, pShieldSingle->byFlags,
                block.GetSkillMasteryLevel(pSkill), pDefence);
            pShieldSingle->dwMagDamage += nMag2;
            pShieldSingle->dwPhyDamage += nPhy2;
            pShieldSingle->dwDamage += PercentOf(nMag2 + nPhy2,
                                                 SkillData_Ptr(pSkill, SKILLPTR_att)[4]);
        }
        pShieldHit->dw10 = 1;
        pShieldHit->dwDamage += pShieldSingle->dwDamage;
        int nLeft = (int)(Shield_Capacity(pShield) - pShieldHit->dwDamage);
        pShieldSingle->wShieldLeft = (WORD)(nLeft < 0 ? 0 : nLeft);
        pShieldSingle->wShield1C = (WORD)Shield_Pw(pShield)[1];
        if (Shield_Capacity(pShield) <= pShieldHit->dwDamage)
            pShieldSingle->byKind |= 0x80;
        BOOL bPhyCovered = TRUE;
        BOOL bMagCovered = TRUE;
        pAtt = SkillData_Ptr(pSkill, SKILLPTR_att);
        if (pAtt)
        {
            if ((pAtt[0] & 4) && !(pdwShield[0] & 4))
                bPhyCovered = FALSE;
        }
        if ((pAtt && (pAtt[0] & 8)) || pSecond)
        {
            if (!(pdwShield[0] & 8))
                bMagCovered = FALSE;
        }
        if (bPhyCovered && bMagCovered)
        {
            pSingle->byKind = 8;
            return TRUE;
        }
    }
    pShieldSingle->byKind = 8;
    return FALSE;
}

// The physical / magical damage of the skill on the target (pSingle +0x28 / +0x24, the sum
// +0x20) for the damage kind 0: 'da' on a knocked down target, no physical part for a target
// of by04 1, the shield's 'pw' bits; the second skill ('att' +0x10 percent, its states); the
// status 7 ends on a magical part; 'lfst' replaces the sum, else 'pdmg' / 'pdm2' add to it,
// 'atca' raises it and the target's by05 percent scales it. bNoAttack: the skill has neither
// 'att' nor 'ck' (no damage formulae; only the normal path passes it).
void CalcSkillDamage(Skill::sTargetHitResult* pHit, Skill::sSingleHitResult* pSingle,
                     CGObjChar* pCaster, CGObjChar* pTarget, const CSkillData* pSkill,
                     BYTE* pParams, const SKILLOBJ_TARGET& target, BYTE* pShield,
                     const DWORD* pdwShield, BOOL bNoAttack)
{
    CGObj* pTargetObj = GObj_Cast(pTarget);
    CGCharSkillBlock& block = pCaster->m_SkillBlock;
    if (bNoAttack)
    {
        pSingle->dwPhyDamage = 0;
        pSingle->dwMagDamage = 0;
    }
    else
    {
        pSingle->dwPhyDamage = GetSingleton_CFormulae()->CalcPhyDamage(
            pSkill, pTarget, pSingle->byFlags, pCaster, block.GetSkillMasteryLevel(pSkill),
            pSkill);
        pSingle->dwMagDamage = GetSingleton_CFormulae()->CalcMagDamage(
            pSkill, pTarget, pSingle->byFlags, pCaster, block.GetSkillMasteryLevel(pSkill),
            pSkill);
        const DWORD* pDa = SkillData_Ptr(pSkill, SKILLPTR_da);
        if (pDa && pTargetObj->GetMotionState() == 8)
        {
            pSingle->dwPhyDamage = PercentOf(pDa[0], pSingle->dwPhyDamage);
            pSingle->dwMagDamage = PercentOf(SkillData_Ptr(pSkill, SKILLPTR_da)[0],
                                             pSingle->dwMagDamage);
        }
    }
    if (target.by04 == 1)
        pSingle->dwPhyDamage = 0;
    if (pShield)
    {
        if (Shield_Pw(pShield)[0] & 4)
            pSingle->dwPhyDamage = 0;
        if (Shield_Pw(pShield)[0] & 8)
            pSingle->dwMagDamage = 0;
    }
    pSingle->dwDamage = pSingle->dwPhyDamage + pSingle->dwMagDamage;

    const DWORD* pAtt = SkillData_Ptr(pSkill, SKILLPTR_att);
    const CSkillData* pSecond = Params_SecondSkill(pParams);
    if (pAtt && pAtt[4] && pSecond)
    {
        int nPhy2 = 0;
        int nMag2 = 0;
        int nSum2 = 0;
        if (!bNoAttack)
        {
            // The mastery level: at most 90, unless the second skill's is above 90 too.
            BYTE byLevel = block.GetSkillMasteryLevel(pSkill);
            if (byLevel > 90)
            {
                byLevel = 90;
                BYTE byLevel2 = block.GetSkillMasteryLevel(pSecond);
                if (byLevel2 > 90)
                    byLevel = byLevel2;
            }
            nPhy2 = GetSingleton_CFormulae()->CalcPhyDamage(pSecond, pTarget, pSingle->byFlags,
                                                            pCaster, byLevel, pSkill);
            nMag2 = GetSingleton_CFormulae()->CalcMagDamage(pSecond, pTarget, pSingle->byFlags,
                                                            pCaster, byLevel, pSkill);
            const DWORD* pDa = SkillData_Ptr(pSkill, SKILLPTR_da);
            if (pDa && pTargetObj->GetMotionState() == 8)
            {
                DWORD dwDa = SkillData_Ptr(pSkill, SKILLPTR_da)[0];
                nPhy2 = (int)PercentOf(dwDa, nPhy2);
                nMag2 = (int)PercentOf(dwDa, nMag2);
            }
            if (target.by04 == 1)
                nPhy2 = 0;
            if (pShield)
            {
                DWORD dwPw = Shield_Pw(pShield)[0];
                if (dwPw & 4)
                    nPhy2 = 0;
                if (dwPw & 8)
                    nMag2 = 0;
            }
            nSum2 = nPhy2 + nMag2;
        }
        pHit->dwStates |= SkillAttack_ApplyAbnormalStates(pHit, pTarget, pCaster, pSecond,
                                                          pdwShield);
        pSingle->dwPhyDamage += nPhy2;
        pSingle->dwMagDamage += nMag2;
        pSingle->dwDamage += PercentOf(nSum2, SkillData_Ptr(pSkill, SKILLPTR_att)[4]);
    }

    // A magical part ends the status 7 (mask bit 0x80).
    if (pSingle->dwMagDamage && (pTarget->m_AbnormalStatus.m_dwMask & 0x80))
        pTarget->m_AbnormalStatus.RemoveStatus(7);

    if (SkillData_Ptr(pSkill, SKILLPTR_lfst))
    {
        pSingle->dwDamage = GetSingleton_CFormulae()->CalcAbsorb(pSkill, pTarget, pCaster,
                                                                 target.by05);
        return;
    }
    if (SkillData_Ptr(pSkill, SKILLPTR_pdmg))
    {
        pSingle->dwDamage += GetSingleton_CFormulae()->CalcLevelReducedValue(
            SkillData_Ptr(pSkill, SKILLPTR_GET_SAAA), pTarget,
            (const int*)SkillData_Ptr(pSkill, SKILLPTR_pdmg), pCaster);
    }
    else if (SkillData_Ptr(pSkill, SKILLPTR_pdm2))
    {
        pSingle->dwDamage += GetSingleton_CFormulae()->GetMaxHPPercent(
            pTarget, SkillData_Ptr(pSkill, SKILLPTR_pdm2));
    }
    const DWORD* pAtca = SkillData_Ptr(pSkill, SKILLPTR_atca);
    if (pAtca && (pTarget->m_AbnormalStatus.m_dwMask & pAtca[0]))
    {
        pSingle->dwDamage = (DWORD)(__int64)(((double)pAtca[1] / 100.0 + 1.0)
                                             * (double)pSingle->dwDamage);
    }
    pSingle->dwDamage = PercentOf(pSingle->dwDamage, target.by05);
}

// A monster caster scales the damage by its class.
void ApplyMonsterClassFactor(Skill::sSingleHitResult* pSingle, CGObjChar* pCaster)
{
    if (GObj_Cast(pCaster)->IsMonster())
    {
        pSingle->dwDamage = (DWORD)(__int64)(GObjChar_GetMonsterClassFactor(pCaster)
                                             * (double)pSingle->dwDamage);
    }
}

// The new place of a knocked target: nDistance along the X / Z direction from the caster,
// from the target's place saved at the start of the target (vPlace / wRegion, updated).
void KnockTarget(float* vPlace, WORD* pwRegion, CGObjChar* pCaster, CGObjChar* pTarget,
                 float fDistance)
{
    CGObj* pTargetObj = GObj_Cast(pTarget);
    CGObj* pCasterObj = GObj_Cast(pCaster);
    GOBJ_PLACE* pTargetPlace = (GOBJ_PLACE*)((BYTE*)pTargetObj + 0x7C);
    GOBJ_PLACE* pCasterPlace = (GOBJ_PLACE*)((BYTE*)pCasterObj + 0x7C);
    float vTo[3] = { pTargetPlace->x, pTargetPlace->y, pTargetPlace->z };
    float vFrom[3] = { pCasterPlace->x, pCasterPlace->y, pCasterPlace->z };
    WORD wTargetRegion;
    WORD wCasterRegion;
    const WORD* pTargetRegion = pTargetObj->GetRegionID(&wTargetRegion);
    const WORD* pCasterRegion = pCasterObj->GetRegionID(&wCasterRegion);
    float vDir[3];
    Region_GetOffset(vDir, vTo, vFrom, pCasterRegion, pTargetRegion);
    vDir[1] = 0.0f;
    Vec3_Normalize(vDir);
    float vMove[3];
    vMove[0] = (float)(vDir[0] * fDistance);
    vMove[1] = (float)(vDir[1] * fDistance);
    vMove[2] = (float)(fDistance * vDir[2]);
    vPlace[0] = vMove[0] + vPlace[0];
    vPlace[1] = vPlace[1] + vMove[1];
    vPlace[2] = vPlace[2] + vMove[2];
    Region_Normalize(vPlace, pwRegion);
}

// The target moves (pHit +0x24 .. +0x3C, the move kind and time).
void SetTargetMove(Skill::sTargetHitResult* pHit, const float* vPlace, WORD wRegion,
                   BYTE byMoveKind)
{
    pHit->fX = vPlace[0];
    pHit->dw24 = 1;
    pHit->wRegionID = wRegion;
    pHit->fY = vPlace[1];
    pHit->dw38 = 1;
    pHit->dw3C = 1;
    pHit->fZ = vPlace[2];
    pHit->byMoveKind = byMoveKind;
    pHit->by45 = 0;
}

} // namespace

// sub_58E5F0
void SkillAttack_HitTargets(CGObjChar* pCaster, BYTE* pTargetBlock, BYTE* pParams)
{
    const CSkillData* pSkill = Params_Skill(pParams);
    CGObj* pCasterObj = GObj_Cast(pCaster);
    BOOL bNoAttack = FALSE;
    if (!SkillData_Ptr(pSkill, SKILLPTR_att) && !SkillData_Ptr(pSkill, SKILLPTR_ck))
    {
        if (!HasNoAttackHit(pSkill))
            return;
        bNoAttack = TRUE;
    }

    Skill::sHitResult*& pResult = Params_HitResult(pParams);
    if (pResult)
        pResult->ClearTargets();
    else
        pResult = SkillHitResult_New();
    pResult->byHitCount = 1;
    const DWORD* pMc = SkillData_Ptr(pSkill, SKILLPTR_mc);
    if (pMc && pMc[0] == 2)
        pResult->byHitCount = (BYTE)pMc[1];
    pResult->byHit = 0;
    if (!pResult->byHitCount)
        BSAssertFail();
    *(BYTE*)(pParams + 0x4C) |= 1;

    // The attack rate: parameter 12 of a physical attacker, raised by 'cr'.
    BYTE byAttackRate = 0;
    const DWORD* pAtt = SkillData_Ptr(pSkill, SKILLPTR_att);
    if (pAtt && (pAtt[0] & 4))
    {
        byAttackRate = (BYTE)(int)pCasterObj->GetParam(12);
        const DWORD* pCr = SkillData_Ptr(pSkill, SKILLPTR_cr);
        if (pCr)
        {
            BYTE byBonus = (BYTE)(int)((double)pCr[1] / 100.0 * (double)byAttackRate);
            byAttackRate = (BYTE)(byAttackRate + (BYTE)(byBonus + (BYTE)pCr[0]));
        }
    }

    AttackTargetVector& targets = *(AttackTargetVector*)(pTargetBlock + 0x3C);
    for (AttackTargetVector::iterator it = targets.begin(); it != targets.end(); ++it)
    {
        CGObjChar* pTarget = Game_FindObjectByID(it->dwGameID);
        if (!pTarget)
            continue;
        CGObj* pTargetObj = GObj_Cast(pTarget);
        if (!pTargetObj->IsChar())
            continue;
        if (SkillData_Ptr(pSkill, SKILLPTR_dtnt) && !pTargetObj->IsMonster())
            continue;

        Skill::sTargetHitResult* pHit = pResult->NewTarget();
        if (pCasterObj->IsPC())
            pHit->by05 = GetDamageKind(pCaster, pTarget);
        InitTargetHit(pHit, it->dwGameID);
        pHit->dwStates = 0;
        const DWORD* pKo = SkillData_Ptr(pSkill, SKILLPTR_ko);
        pHit->byKnockdown = (BYTE)(pKo ? pKo[1] : 0);
        pHit->byAttackRate = byAttackRate;

        // The block rate: parameter 10 of the target (+ its rate for the attack type), lowered
        // by the caster's parameter 56.
        if (!SkillData_Ptr(pSkill, SKILLPTR_ck))
        {
            pHit->byBlockRate = (BYTE)(int)pTargetObj->GetParam(10);
            if (SkillData_Ptr(pSkill, SKILLPTR_att))
            {
                pHit->byBlockRate += (BYTE)(int)GetSingleton_CFormulae()->GetAttackTypeRate(
                    *(const BYTE*)SkillData_Ptr(pSkill, SKILLPTR_att), pTarget);
            }
            double dBlockRate = (double)pHit->byBlockRate;
            pHit->byBlockRate =
                (BYTE)(int)(dBlockRate / (pCasterObj->GetParam(56) / 100.0 + 1.0));
        }
        // BUG(GS-1334): the attack rate is lowered by every target's parameter 57 in turn; the
        // later targets of an area attack get the rate the earlier ones left.
        double dAttackRate = (double)byAttackRate;
        byAttackRate = (BYTE)(int)(dAttackRate / (pTargetObj->GetParam(57) / 100.0 + 1.0));

        // 'tcmd': the target loses MP ([0], plus [1] percent less of its maximum MP).
        const DWORD* pTcmd = SkillData_Ptr(pSkill, SKILLPTR_tcmd);
        if (pTcmd)
        {
            int nMP = 0;
            if (pTcmd[0])
                nMP = (int)pTcmd[0];
            if (pTcmd[1])
            {
                int nMaxMP = pTarget->GetMaxMP();
                nMP += (int)((double)nMaxMP
                             * (1.0 - (double)SkillData_Ptr(pSkill, SKILLPTR_tcmd)[1] / 100.0));
            }
            if (nMP)
                pTarget->ConsumeHpMp(0, nMP, 4);
        }

        // The place of the target before the hits (a knocked target moves from it).
        WORD wRegionBuf;
        WORD wRegion = *pTargetObj->GetRegionID(&wRegionBuf);
        GOBJ_PLACE* pTargetPlace = (GOBJ_PLACE*)((BYTE*)pTargetObj + 0x7C);
        float vPlace[3] = { pTargetPlace->x, pTargetPlace->y, pTargetPlace->z };
        const DWORD* pCk = SkillData_Ptr(pSkill, SKILLPTR_ck);
        pHit->byCritical = (BYTE)(pCk ? pCk[0] : 0);

        // A shield of the target gets its own target hit result.
        BYTE* pShield = Char_Shield(pTarget);
        BOOL bDone = FALSE;
        Skill::sTargetHitResult* pShieldHit = NULL;
        if (pShield && !SkillData_589EE0(pSkill))
        {
            pShieldHit = pResult->NewTarget();
            InitTargetHit(pShieldHit, it->dwGameID);
            pShieldHit->byKnockdown = 0;
            pShieldHit->byAttackRate = 0;
        }

        for (int nHit = 0; nHit < pResult->byHitCount; ++nHit)
        {
            Skill::sSingleHitResult* pSingle = SkillSingleHitResult_New();
            pHit->listHit.push_back(pSingle);
            Skill::sSingleHitResult* pShieldSingle = NULL;
            if (pShieldHit)
            {
                pShieldSingle = SkillSingleHitResult_New();
                pShieldHit->listHit.push_back(pShieldSingle);
            }
            if (bDone)
            {
                pSingle->byKind = 8;
                if (pShieldSingle)
                    pShieldSingle->byKind = 8;
                continue;
            }

            // The flags: 1 normal / 2 critical (the caster's roll on the attack rate), 4 the
            // caster's body mode 1, 8 the target block's flag 0x10, 0x20 a player's roll on its
            // parameter 188 against a non-player.
            if (bNoAttack || !pCaster->m_SkillBlock.Roll(byAttackRate,
                                                         HitRollFlags(0x43, pSkill)))
                pSingle->byFlags = 1;
            else
                pSingle->byFlags = 2;
            if (pCasterObj->GetBodyMode() == 1)
                pSingle->byFlags |= 4;
            if (pTargetBlock[0x0C] & 0x10)
                pSingle->byFlags |= 8;
            if (!pTargetObj->IsPC() && pCasterObj->IsPC())
            {
                int nChance = (int)pCasterObj->GetParam(188);
                if (pCaster->m_SkillBlock.Roll(nChance, HitRollFlags(0x4D, pSkill)))
                    pSingle->byFlags |= 0x20;
            }

            const DWORD* pdwShield = NULL;
            if (pShieldSingle
                && ShieldTakesHit(pShieldHit, pShieldSingle, pSingle, pShield, pCaster, pTarget,
                                  pSkill, pParams, pdwShield))
            {
                continue;
            }

            // Blocked: the hit goes on only when the target has 'bldr' (block +0x2FC).
            if (!bNoAttack && pCaster->m_SkillBlock.Roll(pHit->byBlockRate,
                                                         HitRollFlags(0x42, pSkill)))
            {
                pSingle->byKind = 2;
                ++pHit->byBlocked;
                if (!*(BYTE**)((BYTE*)&pTarget->m_SkillBlock + 0x2FC))
                    continue;
                pSingle->dwPhyDamage = 0;
                pSingle->dwMagDamage = 0;
                pSingle->dwDamage = 0;
                pSingle->dwStates = 0;
                ++pHit->byHits;
                switch (pHit->by05)
                {
                case 0:
                    CalcSkillDamage(pHit, pSingle, pCaster, pTarget, pSkill, pParams, *it,
                                    pShield, pdwShield, FALSE);
                    ApplyMonsterClassFactor(pSingle, pCaster);
                    if (!pSingle->dwDamage)
                        pSingle->dwDamage = 1;
                    break;
                case 1:
                    pSingle->byFlags = 1;
                    pSingle->dwDamage = GetSingleton_CFormulae()->RandomByLevel(pCaster);
                    if (pTargetObj->IsMonster()
                        && GetSingleton_D6A9B4()->HasRefObj(pTargetObj->GetRefObjID()) == 1)
                    {
                        pSingle->dwDamage = FixedDamageOf(pTarget);
                    }
                    break;
                case 2:
                    pSingle->dwDamage = FixedDamageOf(pTarget);
                    break;
                case 3:
                {
                    WORD wType;
                    pSingle->dwDamage = GetSingleton_CFormulae()->CalcValueByType(
                        pCaster, (WORD)(*GObjChar_GetWeaponTypeID(&wType, pCaster) >> 11));
                    break;
                }
                default:
                    break;
                }
                pSingle->dwStates |= SkillAttack_ApplyAbnormalStates(
                    pHit, pTarget, pCaster, Params_Skill(pParams), pdwShield);
                pTarget->m_SkillBlock.ApplyDefenderBuffs(pCaster, pSkill, pHit, pSingle, TRUE);
                continue;
            }

            // 'ck': the caster's roll kills the target at once.
            ++pResult->byHit;
            if (!bNoAttack && pCaster->m_SkillBlock.Roll(pHit->byCritical,
                                                         HitRollFlags(0x48, pSkill)))
            {
                pSingle->byKind = 0x86;
                pHit->dw40 = 1;
                bDone = TRUE;
                continue;
            }

            pSingle->dwPhyDamage = 0;
            pSingle->dwMagDamage = 0;
            pSingle->dwDamage = 0;
            pSingle->dwStates = 0;
            pSingle->byKind = 0;
            ++pHit->byHits;
            switch (pHit->by05)
            {
            case 0:
                CalcSkillDamage(pHit, pSingle, pCaster, pTarget, pSkill, pParams, *it, pShield,
                                pdwShield, bNoAttack);
                // A monster target with a fixed damage hit by a COS or a monster.
                if (pTargetObj->IsMonster()
                    && (pCasterObj->IsCOS() == 1 || pCasterObj->IsMonster() == 1)
                    && GetSingleton_D6A9B4()->HasRefObj(pTargetObj->GetRefObjID()) == 1)
                {
                    pSingle->dwDamage = FixedDamageOf(pTarget);
                }
                ApplyMonsterClassFactor(pSingle, pCaster);
                if (!pSingle->dwDamage)
                {
                    if (!bNoAttack)
                    {
                        pSingle->dwDamage = 1;
                    }
                    else if (SkillData_589F10(pSkill))
                    {
                        if (!pHit->dw1C && !SkillData_Ptr(pSkill, SKILLPTR_fe)
                            && !SkillData_Ptr(pSkill, SKILLPTR_ca)
                            && !SkillData_Ptr(pSkill, SKILLPTR_tb))
                        {
                            pHit->dw1C = 1;
                        }
                        pSingle->byFlags |= 0x10;
                    }
                }
                break;
            case 1:
                pSingle->byFlags = 1;
                pSingle->dwDamage = GetSingleton_CFormulae()->RandomByLevel(pCaster);
                if (pTargetObj->IsMonster()
                    && GetSingleton_D6A9B4()->HasRefObj(pTargetObj->GetRefObjID()) == 1)
                {
                    pSingle->dwDamage = FixedDamageOf(pTarget);
                }
                break;
            case 2:
                pSingle->dwDamage = FixedDamageOf(pTarget);
                break;
            case 3:
            {
                WORD wType;
                pSingle->dwDamage = GetSingleton_CFormulae()->CalcValueByType(
                    pCaster, (WORD)(*GObjChar_GetWeaponTypeID(&wType, pCaster) >> 11));
                break;
            }
            case 4:
                pSingle->dwDamage = 1;
                if (pTargetObj->IsSiegeObjectType2() || pTargetObj->IsSiegeStruct())
                    pSingle->dwDamage = GetSingleton_CFormulae()->RandomParamRangeA(pCaster);
                break;
            default:
                break;
            }
            pSingle->dwStates |= SkillAttack_ApplyAbnormalStates(
                pHit, pTarget, pCaster, Params_Skill(pParams), pdwShield);

            // Without a shield: 'ko' knocks the target down (20 away), 'kb' back ([1] away).
            if (!pdwShield)
            {
                const DWORD* pKoValue = SkillData_Ptr(pSkill, SKILLPTR_ko);
                if (pKoValue && SkillAttack_CanKnockDown(pTarget) && !it->by04)
                {
                    BYTE byRate = GetSingleton_CFormulae()->CalcLevelShareRate(
                        pTarget, pKoValue[0], pKoValue[1]);
                    if (pCaster->m_SkillBlock.Roll(byRate, HitRollFlags(0x44, pSkill)))
                    {
                        pSingle->byKind = 4;
                        bDone = TRUE;
                        KnockTarget(vPlace, &wRegion, pCaster, pTarget, 20.0f);
                        pSingle->wRegionID = wRegion;
                        pSingle->nX = (int)vPlace[0];
                        pSingle->nY = (int)vPlace[1];
                        pSingle->nZ = (int)vPlace[2];
                        SetTargetMove(pHit, vPlace, wRegion, 8);
                        const RefObjChar* pRef =
                            (const RefObjChar*)pTargetObj->m_pRecord->m_pRefObj;
                        DWORD dwTime = (DWORD)pRef->KO_RecoverTime
                            + (DWORD)reinterpret_cast<const RefSkill*>(pSkill)
                                  ->Action_ActionDuration;
                        pHit->fMoveTime = (float)((double)dwTime / 1000.0 + 0.5);
                        pTarget->StopActions(0);
                    }
                }
                const DWORD* pKb = SkillData_Ptr(pSkill, SKILLPTR_kb);
                const RefObjChar* pRef = (const RefObjChar*)pTargetObj->m_pRecord->m_pRefObj;
                if (pKb && (pRef->Knockdown & 2) && pSingle->byKind != 4 && !it->by04
                    && pCaster->m_SkillBlock.Roll(pKb[0], HitRollFlags(0x45, pSkill)))
                {
                    pSingle->byKind = 5;
                    bDone = TRUE;
                    KnockTarget(vPlace, &wRegion, pCaster, pTarget,
                                (float)SkillData_Ptr(pSkill, SKILLPTR_kb)[1]);
                    pSingle->wRegionID = wRegion;
                    Vec3_ToInt(&pSingle->nX, vPlace);
                    pHit->fMoveTime = 2.0f;
                    SetTargetMove(pHit, vPlace, wRegion, 16);
                    pTarget->StopActions(0);
                }
            }

            pTarget->m_SkillBlock.ApplyDefenderBuffs(pCaster, pSkill, pHit, pSingle, FALSE);

            // The threat: the damage, raised by 'tant' / 'tnt2', 'pwtt' / 'mwtt' and the
            // caster's parameter 187.
            if (GObjChar_589CC0(pTarget))
            {
                pHit->dw1C += pSingle->dwDamage;
                DWORD dwThreat = pHit->dw1C;
                const DWORD* pTant = SkillData_Ptr(pSkill, SKILLPTR_tant);
                if (!pTant)
                    pTant = SkillData_Ptr(pSkill, SKILLPTR_tnt2);
                if (pTant)
                {
                    DWORD dwRaised = (DWORD)(__int64)(((double)pTant[1] / 100.0 + 1.0)
                                                      * (double)dwThreat);
                    pHit->dw1C = dwRaised;
                    pHit->dw1C = dwRaised + pTant[0];
                }
                const DWORD* pPwtt = SkillData_Ptr(pSkill, SKILLPTR_pwtt);
                if (pPwtt)
                    pHit->dw1C += GetSingleton_CFormulae()->CalcWeaponPhyValue(pCaster, *pPwtt);
                const DWORD* pMwtt = SkillData_Ptr(pSkill, SKILLPTR_mwtt);
                if (pMwtt)
                    pHit->dw1C += GetSingleton_CFormulae()->CalcWeaponMagValue(pCaster, *pMwtt);
                pHit->dw1C = (DWORD)(__int64)((pCasterObj->GetParam(187) / 100.0 + 1.0)
                                              * (double)pHit->dw1C);
            }

            pHit->dwDamage += pSingle->dwDamage;
            if (pTargetObj->GetCurHP() <= (int)pHit->dwDamage)
            {
                pSingle->byKind |= 0x80;
                pHit->dw40 = 1;
                bDone = TRUE;
                if (pCasterObj->GetBodyMode() != 1 && pTargetObj->GetLifeState() == 1)
                    pHit->dw54 = 1;
                *(DWORD*)(pParams + 0x40) = 1;
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// The result of the attack (sub_593800).

namespace
{

// The damage return block of a target hit goes to the skill block (+0x280) of the character it
// names, or back to its pool when that character is gone; the hit's pointer is cleared.
void DeliverDamageReturn(Skill::sDamageReturnData** ppData)
{
    if (!*ppData)
        return;
    CGObjChar* pChar = Game_FindObjectByID((*ppData)->dwTargetID);
    if (pChar)
        pChar->m_SkillBlock.Add280((DWORD)(DWORD_PTR)*ppData);
    else
        SkillDamageReturnData_Delete(ppData);
    *ppData = NULL;
}

// The 'dmgt' share of the damage (+0 HP, +4 MP percent); both are capped by the target's HP.
int DrainShare(DWORD dwPercent, DWORD dwDamage, CGObjChar* pTarget)
{
    int nShare = (int)((double)dwPercent / 100.0 * (double)dwDamage);
    if (nShare > pTarget->GetCurHP())
        nShare = pTarget->GetCurHP();
    return nShare;
}

} // namespace

// sub_593800: the checked list iterators of the binary (Xran / Xinvarg) are walked as plain
// iterators. The binary leaves the list's head node in eax.
void SkillAttack_ApplyHitResult(BYTE* pParamBlock, CGObjChar* pCaster, BYTE* pTargetBlock)
{
    Skill::sHitResult* pResult = *(Skill::sHitResult**)(pParamBlock + 0x50);
    const CSkillData* pSkill = *(const CSkillData**)(pParamBlock + 8);
    if (pResult->byHit)
        pCaster->RollBeserkState(0, pResult->byHit);

    std::list<Skill::sTargetHitResult*>& targets = pResult->listTarget;
    for (std::list<Skill::sTargetHitResult*>::iterator it = targets.begin(); it != targets.end();
         ++it)
    {
        Skill::sTargetHitResult* pHit = *it;
        CGObjChar* pTarget = Game_FindObjectByID(pHit->dwTargetID);
        if (!pTarget || !GObj_Cast(pTarget)->IsChar())
            continue;

        DeliverDamageReturn(&pHit->pDamageReturn);
        DeliverDamageReturn(&pHit->pLinkShare);
        if (pHit->pPartySplit && GObj_Cast(pTarget)->IsPC())
        {
            BYTE* pParty = GObjPC_GetParty(pTarget);
            if (pParty && (pParty[0x10] & 1))
            {
                // Every living member of the split gets its own copy of the block.
                std::list<DWORD>& jids = pHit->pPartySplit->listJID;
                for (std::list<DWORD>::iterator itJID = jids.begin(); itJID != jids.end();
                     ++itJID)
                {
                    CGObjPC* pMember = Game_FindPCByJID(*itJID);
                    if (pMember && GObj_Cast(pMember)->GetLifeState() == 1)
                    {
                        Skill::sDamageReturnData* pCopy = SkillDamageReturnData_New();
                        *pCopy = *pHit->pPartySplit;
                        pMember->m_SkillBlock.Add280((DWORD)(DWORD_PTR)pCopy);
                    }
                }
                SkillDamageReturnData_Delete(&pHit->pPartySplit);
            }
            SkillDamageReturnData_Delete(&pHit->pPartySplit);
            pHit->pPartySplit = NULL;
        }

        if (SkillData_589D20(pSkill))
        {
            const DWORD* pDmgt = SkillData_Ptr(pSkill, SKILLPTR_dmgt);
            if (pDmgt)
            {
                int nHP = 0;
                int nMP = 0;
                if (pDmgt[0])
                    nHP = DrainShare(pDmgt[0], pHit->dwDamage, pTarget);
                // BUG(GS-1352): the MP share is capped by the target's HP (slot 66), not its MP.
                if (pDmgt[1])
                    nMP = DrainShare(pDmgt[1], pHit->dwDamage, pTarget);
                if (nHP || nMP)
                    pCaster->Recover(nHP, nMP, 0x40);
            }
            if (pHit->dw10)
            {
                // The hit of the target's shield: its 'pw' block (+0x5C of the parameter block)
                // loses the damage.
                CSkillAction* pShield = pTarget->m_SkillBlock.m_pShieldBuff;
                if (pShield)
                {
                    BYTE* pWall = *(BYTE**)(SkillAction_Params(pShield) + 0x5C);
                    DWORD& dwLeft = *(DWORD*)(pWall + 8);
                    if (dwLeft < pHit->dwDamage)
                        dwLeft = 0;
                    else
                        dwLeft -= pHit->dwDamage;
                }
            }
            else
            {
                if (!(pTarget->m_AbnormalStatus.m_dwMask & 0x40)
                    && GObj_Cast(pTarget)->GetMotionState() == 4)
                {
                    pTarget->ChangeMotion(0);
                }
                if (GObj_Cast(pCaster)->IsPC() == 1 && pHit->dw54)
                {
                    DWORD dwCount = 1;
                    WORD wChance =
                        GetSingleton_CFormulae()->CalcLevelWeight(pTarget, pCaster, &dwCount);
                    if (rand() % 10000 < wChance)
                    {
                        BYTE* pParty;
                        if (GObj_Cast(pTarget)->IsMonster()
                            && GObj_Cast(pTarget)->IsPartySupportMonster()
                            && (pParty = GObjPC_GetParty(pCaster)) != NULL
                            && (pParty[0x10] & 1))
                        {
                            Party_GiveHwanPoints(pParty, pTarget, dwCount);
                        }
                        else
                        {
                            GObjPC_4E4D00(pCaster, (int)dwCount, (int)pHit->dwTargetID);
                        }
                    }
                }
                DWORD dwAmount = pHit->dwDamage;
                if (pHit->dw40)
                    dwAmount = (DWORD)pTarget->GetCurHP();
                GObjChar_TakeDamage(pTarget, pCaster, (int)dwAmount, (int)pHit->dw1C, 1, NULL);
                if (GObj_Cast(pCaster)->IsPC() && dwAmount > 1)
                    SkillBlock_RecoverLinks(dwAmount, (BYTE*)&pCaster->m_SkillBlock);
                DWORD dwMask = pTarget->m_AbnormalStatus.m_dwMask;
                if (!(dwMask & 0x1000000))
                {
                    if (dwMask & 0x40)
                    {
                        pTarget->m_AbnormalStatus.RemoveStatus(6);
                        pTarget->SetMotionState(0, 0xFF, 0.0f);
                    }
                    if ((pTarget->m_AbnormalStatus.m_dwMask & 0x4000)
                        && pTarget->m_SkillBlock.Roll(25, 0x10000000))
                    {
                        pTarget->m_AbnormalStatus.RemoveStatus(14);
                    }
                }
            }
        }

        pHit->ApplyStatus(pTarget);
        if (pHit->byHits)
            pTarget->RollBeserkState(1, pHit->byHits);
        if (pHit->byBlocked)
            pTarget->RollBeserkState(2, pHit->byBlocked);
        if (pHit->dw38)
            pTarget->m_SkillBlock.UpdateCast();
        if (pHit->dw24)
        {
            // The target moves to the hit's new place.
            const GOBJ_PLACE* pPlace = (const GOBJ_PLACE*)((const BYTE*)GObj_Cast(pTarget) + 0x7C);
            float vFrom[3];
            vFrom[0] = pPlace->x;
            vFrom[1] = pPlace->y;
            vFrom[2] = pPlace->z;
            WORD wRegion;
            const WORD* pRegion = GObj_Cast(pTarget)->GetRegionID(&wRegion);
            float vOffset[3];
            Region_GetOffset(vOffset, &pHit->fX, vFrom, pRegion, &pHit->wRegionID);
            pTarget->MoveBy(vOffset);
        }
        if (pHit->dw3C)
            pTarget->SetMotionState(pHit->byMoveKind, pHit->by45, pHit->fMoveTime);

        if (GObjChar_589C60(pTarget))
        {
            SKILL_DAMAGE_EVENT ev;
            ev.dwDamage2 = 0;
            ev.dw0C = 0;
            ev.by14 = 0;
            ev.dw10 = 0;
            const DWORD* pDtnt = SkillData_Ptr(pSkill, SKILLPTR_dtnt);
            DWORD dwSource = *(DWORD*)(pTargetBlock + 0x14);
            if (pDtnt && dwSource)
                ev.dwSourceID = dwSource;
            else
                ev.dwSourceID = GObj_Cast(pCaster)->m_dwGameID;
            ev.dwDamage = pHit->dwDamage;
            if (GObjChar_589CC0(pTarget))
            {
                // The threat, less the skill's 'dtnt' and the weapon parts of 'pwdt' / 'mwdt'.
                ev.dwDamage2 = pHit->dw1C;
                if (GObj_Cast(pCaster)->IsPC())
                {
                    SkillBlock_ShareDamageWithLink((BYTE*)&pCaster->m_SkillBlock, pTarget,
                                                   (int*)&ev.dwDamage2);
                }
                if (pDtnt)
                {
                    ev.dwDamage2 -= pDtnt[0];
                    ev.dw0C -= pDtnt[1];
                }
                const DWORD* pPwdt = SkillData_Ptr(pSkill, SKILLPTR_pwdt);
                if (pPwdt)
                    ev.dwDamage2 -= GetSingleton_CFormulae()->CalcWeaponPhyValue(pCaster, *pPwdt);
                const DWORD* pMwdt = SkillData_Ptr(pSkill, SKILLPTR_mwdt);
                if (pMwdt)
                    ev.dwDamage2 -= GetSingleton_CFormulae()->CalcWeaponMagValue(pCaster, *pMwdt);
            }
            if (pHit->dwDamage || ev.dwDamage2 || ev.dw0C)
                pTarget->m_pCmdSource->OnEvent(2, (DWORD)(DWORD_PTR)&ev, 0);
        }
        else if (GObj_Cast(pTarget)->IsPC() == 1)
        {
            GObjChar_4E0C60(pTarget, 0);
        }
    }
}
