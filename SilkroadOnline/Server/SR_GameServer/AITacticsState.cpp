#include "SR_GameServer/AITactics.h"

#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjCOS_Summoned.h"        // CmdSource_GetKind
#include "SR_GameServer/GameWorldExtern.h"         // GObj_Place
#include "SR_GameServer/Region.h"

// AITacticsState.cpp: the state, timer and skill helpers of AI::CTactics and the small AI
// helpers of the states.

// ---------------------------------------------------------------------------------------------
// The helpers

WORD CmdSource_GetKind(CCmdSource* pSource)
{
    return ((AI::CTactics*)pSource)->m_pCurState->GetStateID();
}

// sub_541FD0 (__stdcall): the grade of a ratio: 0 below 0.2, 1 below 0.4, 2 below 0.6, 3
// below 0.8, else 4 (also for a NaN).
int AI_GetRatioGrade(float fRatio)
{
    if (fRatio < 0.2)
        return 0;
    if (fRatio < 0.4)
        return 1;
    if (fRatio < 0.6)
        return 2;
    return fRatio < 0.8 ? 3 : 4;
}

// sub_545B70 (kind in eax): a random time in ms for the kind (the IDLE / WANDER / FLEE /
// HOMING / EMOTION states): 1 2000 .. 6000, 2 5000 .. 5999, 4 3000 .. 5000, 7 3000 .. 5000,
// else 50000.
int AI_GetRandomDelay(int nKind)
{
    switch (nKind)
    {
    case 1:
    {
        int nSign = (rand() % 2 != 0) ? 1 : -1;
        return nSign * (rand() % 2000) + 4000;
    }
    case 2:
        return rand() % 1000 + 5000;
    case 4:
        return abs(rand()) % 2001 + 3000;
    case 7:
    {
        int nSign = (rand() % 2 != 0) ? 1 : -1;
        return nSign * (rand() % 1000) + 4000;
    }
    default:
        return 50000;
    }
}

// ---------------------------------------------------------------------------------------------
// AI::CTactics

float AI::CTactics::Slot25()
{
    float fRange = m_fBattleRange;
    if (m_pCurState->GetStateID() != AI_STATE_BATTLE)
        return (float)(m_fBCRadius * 3.0);
    return fRange;
}

int AI::CTactics::SkillSlot06()
{
    return m_pSkill->Slot06(this);
}

int AI::CTactics::SkillSlot11()
{
    return m_pSkill->Slot11();
}

int AI::CTactics::SetTimer(int nID, UINT nInterval, UINT dwRandom, DWORD dwNow, BYTE bCurrent)
{
    return m_TimeManager.SetTimer(nInterval, nID, dwRandom, dwNow, bCurrent);
}

BYTE AI::CTactics::GetSkillRanges(DWORD* pdwRange, DWORD* pdwDefault)
{
    CAISkill* pSkill = m_pSkill;
    DWORD dwTarget = pSkill->m_dwTarget;
    DWORD dwDefault = pSkill->m_dw48;
    *pdwDefault = dwDefault;
    *pdwRange = dwDefault;
    if (dwTarget)
        *pdwRange = *(const DWORD*)(dwTarget + 0x78);
    return 1;
}

BYTE AI::CTactics::CheckSkillWait()
{
    BYTE byFlags = m_pSkill->m_b4C;
    if (byFlags & 1)
    {
        if (m_TimeManager.CheckTimer(5, g_dwAITick) <= 0)
            return 0;
        m_TimeManager.SetTimer(0, 5, 0, g_dwAITick, 0);
        m_pSkill->m_b4C = (BYTE)(byFlags ^ 1);
    }
    return 1;
}

BYTE AI::CTactics::CheckPending()
{
    if ((*(const BYTE*)&m_pRef->dw90 & 0x84) || m_dw14C
        || m_pCurState->GetStateID() != AI_STATE_WANDER || CheckPositionTimer())
    {
        return 0;
    }
    ChangeState(AI_STATE_PENDING, 0, 0);
    m_pCurState->m_dwNextState = AI_STATE_WANDER;
    return 1;
}

bool AI::CTactics::CheckPosition()
{
    if (!m_pOwner)
        return false;
    if (!m_pOwner->m_pRegion)
        BSAssertFail();
    CGObjChar* pOwner = m_pOwner;
    if (!pOwner->m_pRegion)
        return true;
    return ((CRegion*)pOwner->m_pRegion)->GetObjLayerPCCountAt(pOwner, GObj_Place(pOwner)) != 0;
}

BYTE AI::CTactics::SetSkillBattleRange(CGObjChar* pTarget, const CSkillData* pSkill)
{
    if (!pSkill || !pTarget)
        return 0;
    int nTargetRadius = pTarget->GetBCRadius();
    WORD wSkillRange = *(const WORD*)((const BYTE*)pSkill + 0x92);
    m_fBattleRange = (float)((double)nTargetRadius
                             + ((double)m_fBCRadius + (double)(int)wSkillRange));
    return 1;
}

int AI::CTactics::GetHPGrade()
{
    float fRatio = 1.0f;
    int nMaxHP = m_pOwner->GetMaxHP();
    if (nMaxHP > 0)
        fRatio = (float)((double)m_pOwner->GetCurHP() / (double)nMaxHP);
    return AI_GetRatioGrade(fRatio);
}
