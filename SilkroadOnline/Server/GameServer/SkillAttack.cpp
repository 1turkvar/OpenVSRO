#include "GameServer/SkillAttack.h"

#include <stdlib.h>

#include "GameServer/Formulae.h"
#include "GameServer/GCharAbnormalStatusMgr.h"
#include "GameServer/GCharAutoCommandActor.h"   // SkillBlock_FindParam
#include "GameServer/GObjChar.h"
#include "GameServer/GSkillObject.h"            // GObjChar_Slot405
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
            const DWORD* pParam = SkillBlock_FindParam(&pAttacker->m_SkillBlock, *pRptu);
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
            const DWORD* pParam = SkillBlock_FindParam(&pAttacker->m_SkillBlock, *pRpdu);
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
        const DWORD* pParam = SkillBlock_FindParam(&pAttacker->m_SkillBlock, *pTraa);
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
