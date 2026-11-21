#include "GameServer/AITactics.h"

#include <math.h>
#include <stdlib.h>
#include <list>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataObj.h"            // RefObjChar
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow
#include "GameServer/GameAI.h"
#include "GameServer/GameExtern.h"              // GetSingleton_CGameAI
#include "GameServer/GameMath.h"
#include "GameServer/GameServerExtern.h"        // Game_FindObjectByID, Game_FindPCByJID
#include "GameServer/GameWorldExtern.h"         // GObj_Place
#include "GameServer/GObjChar.h"
#include "GameServer/GObjCOS.h"
#include "GameServer/GObjPC.h"

// AITacticsExtRoutine.cpp (the original AITactics_ExtRoutine.cpp): the actions of AI::CTactics
// (the member pointers +E8 that SetupActions and slots 18 .. 21 choose) and the slots that
// choose them.

void NetEngineLog(DWORD dwFlags, const char* pszFormat, ...);

namespace
{

const char s_szExtRoutineFile[] =
    "D:\\WORK2005\\Source\\SilkroadOnline\\Server\\SR_GameServer\\AITactics_ExtRoutine.cpp";

// The run speed (Speed2) of the reference object of a character.
inline WORD GObjChar_GetRefRunSpeed(CGObjChar* pChar)
{
    const RefObjChar* pRef =
        *(const RefObjChar* const*)((const BYTE*)pChar->m_pRecord + 0x18);
    return pRef->Speed2;
}

// The target a scan found: the owner of a COS when the owner rides.
inline CGObjChar* AI_RiderOf(CGObjChar* pChar)
{
    if (pChar->IsCOS() == 1)
    {
        CGObjChar* pOwner = static_cast<CGObjCOS*>(pChar)->m_pOwner;
        if (pOwner && pOwner->IsRiding() == 1)
            return pOwner;
    }
    return pChar;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// The action slots

int AI::CTactics::Slot18()
{
    int nResult = m_pOwner->IsPet();
    if (nResult == 1)
    {
        m_apfnAction[10] = &CTactics::Act_548A30;
        m_apfnAction[13] = &CTactics::Act_549F80;
        m_apfnAction[8] = &CTactics::Act_5488B0;
        m_apfnAction[11] = &CTactics::Act_549040;
    }
    else
    {
        m_apfnAction[8] = &CTactics::Act_5485B0;
    }
    return nResult;
}

int AI::CTactics::Slot19()
{
    m_apfnAction[4] = &CTactics::Act_547C70;
    m_apfnAction[8] = &CTactics::Act_5487B0;
    int nResult = m_pOwner->IsMercenary();
    if (nResult == 1)
    {
        m_apfnAction[13] = &CTactics::Act_549F80;
        m_apfnAction[10] = &CTactics::Act_548A30;
    }
    return nResult;
}

AI::CTactics::PFN_ACTION AI::CTactics::Slot20()
{
    m_apfnAction[4] = &CTactics::Act_None;
    m_apfnAction[1] = &CTactics::Act_None;
    m_apfnAction[2] = &CTactics::Act_None;
    m_apfnAction[9] = &CTactics::Act_None;
    m_apfnAction[6] = &CTactics::Act_None;
    m_apfnAction[7] = &CTactics::Act_None;
    m_apfnAction[11] = &CTactics::Act_None;
    m_apfnAction[8] = &CTactics::Act_5485B0;
    return &CTactics::Act_None;
}

BOOL AI::CTactics::Slot21(DWORD dwParam1, DWORD dwParam2)
{
    if (dwParam1 != 16)
        return (BOOL)BSAssertFail();
    m_apfnAction[4] = &CTactics::Act_547F40;
    // The original leaves the caller's eax.
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 0: the skill attack

int AI::CTactics::Act_5472A0(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    if (m_TimeManager.CheckTimer(5, g_dwAITick) <= 0)
        return 2;
    DWORD dwSkill = m_pSkill->GetCurrentSkill();
    if (!dwSkill)
    {
        m_pSkill->ChooseSkill(this, pTarget, &dwSkill);
        if (!dwSkill)
            return 1;
    }
    const CSkillData* pSkill = (const CSkillData*)(DWORD_PTR)dwSkill;
    m_pSkill->SetCurrentSkill(pSkill);
    SetSkillBattleRange(pTarget, pSkill);
    m_TimeManager.SetTimer(m_pSkill->m_dw48, 5, 0, g_dwAITick, 0);
    if (!m_pSkill->CanUseSkill(this, pTarget, dwSkill))
    {
        // Timer 5 is due again (its time 0).
        m_TimeManager.m_vecTimer.at(5).dwTime = 0;
        return 1;
    }
    m_aTarget[0].dwTime = g_dwAITick;
    SendSkillCmd(*(const DWORD*)((const BYTE*)pSkill + 0x04), pTarget->m_dwGameID);
    if ((int)m_dwSquadSlot <= 0)
        m_dwSquadSlot = 0;
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 1: the aggro of an attack. dwParam1 points to the attack (attacker ID, damage, aggro
// bonus, aggro percent); dwParam2 receives the target slot (0 current, 1 reserve, 2 none).

int AI::CTactics::Act_5473C0(DWORD dwParam1, DWORD dwParam2)
{
    const int* pnAttack = (const int*)(DWORD_PTR)dwParam1;
    DWORD* pdwSlot = (DWORD*)(DWORD_PTR)dwParam2;

    DWORD dwCurID = m_aTarget[0].dwID;
    DWORD dwID = (DWORD)pnAttack[0];
    CGObjChar* pAttacker = Game_FindObjectByID(dwID);
    if (!pAttacker)
        return 1;
    if (m_pOwner->IsMonster() && m_pOwner->GetMonsterClass() == 3
        && !(0.0f < m_pOwner->m_fWalkSpeed) && !(0.0f < m_pOwner->m_fRunSpeed))
    {
        float fRange = (float)(int)m_pRef->dw14;
        if (fRange < AI_GetDistance(m_pOwner, pAttacker))
        {
            if (dwID == dwCurID)
            {
                m_aTarget[0].dwAggro = 0;
                return 1;
            }
            if (m_aTarget[1].dwID == dwID)
                m_aTarget[1].dwAggro = 0;
            return 1;
        }
    }

    m_dwB0 += (DWORD)pnAttack[1];
    AI_TARGET* pTarget = NULL;
    BYTE bySlot;
    if (!dwCurID || dwID == dwCurID)
    {
        pTarget = &m_aTarget[0];
        bySlot = 0;
    }
    else if (!m_aTarget[1].dwID || m_aTarget[1].dwID == dwID)
    {
        pTarget = &m_aTarget[1];
        bySlot = 1;
    }
    else
    {
        bySlot = 2;
    }
    if (pdwSlot)
        *pdwSlot = bySlot;
    if (bySlot != 2)
    {
        if (!pTarget)
            BSAssertFail();
        ++pTarget->bSet;
        int nAggro = (int)pTarget->dwAggro;
        pTarget->dwID = dwID;
        pTarget->dw04 += (DWORD)pnAttack[1];
        nAggro = nAggro + nAggro * pnAttack[3] / 100;
        pTarget->dwAggro = (DWORD)nAggro;
        nAggro += pnAttack[2];
        pTarget->dwAggro = (DWORD)nAggro;
        if (nAggro < 0)
            nAggro = 0;
        pTarget->dwAggro = (DWORD)nAggro;
        pTarget->dwTime = g_dwAITick;
        if (!bySlot && nAggro <= 0)
            return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 2: the aggro of the party of an attacking player goes to the nearest monsters.
// dwParam1 points to the attack (attacker ID, a value set to 0, the aggro).

int AI::CTactics::Act_547570(DWORD dwParam1, DWORD dwParam2)
{
    int* pnAttack = (int*)(DWORD_PTR)dwParam1;
    if (!pnAttack || !pnAttack[2])
        return 1;
    CGObjChar* pAttacker = Game_FindObjectByID((DWORD)pnAttack[0]);
    if (!pAttacker || !pAttacker->IsPC())
        return 1;
    BYTE* pParty = GObjPC_GetParty(pAttacker);
    if (!pParty || !(pParty[0x10] & 1))
        return 0;

    CollectNearMonsters(pAttacker);

    // The members of the party (the list +14; a member's JID at +4).
    std::list<const BYTE*>* pMembers = (std::list<const BYTE*>*)(pParty + 0x14);
    int nCount = 0;
    for (std::list<const BYTE*>::iterator it = pMembers->begin(); it != pMembers->end(); ++it)
    {
        CGObjChar* pMember = Game_FindPCByJID(*(const DWORD*)(*it + 4));
        if (!pMember)
            continue;
        if (pMember == pAttacker)
        {
            ++nCount;
            continue;
        }
        CGObjChar* pOwner = m_pOwner;
        WORD wMemberRegion;
        WORD wOwnerRegion;
        const WORD* pMemberRegion = pMember->GetRegionID(&wMemberRegion);
        if (!Region_IsNear(pOwner->GetRegionID(&wOwnerRegion), pMemberRegion))
            continue;
        float afTo[3];
        afTo[0] = GObj_Place(pMember).x;
        afTo[1] = GObj_Place(pMember).y;
        afTo[2] = GObj_Place(pMember).z;
        float afFrom[3];
        afFrom[0] = GObj_Place(pOwner).x;
        afFrom[1] = GObj_Place(pOwner).y;
        afFrom[2] = GObj_Place(pOwner).z;
        WORD wToRegion;
        WORD wFromRegion;
        const WORD* pToRegion = pMember->GetRegionID(&wToRegion);
        const WORD* pFromRegion = pOwner->GetRegionID(&wFromRegion);
        float afOffset[3];
        Region_GetOffset(afOffset, afTo, afFrom, pFromRegion, pToRegion);
        if (Vec3_Length(afOffset) <= 1000.0)
            ++nCount;
    }

    // CLAMP(nCount, 0, the monster count) of the original file, line 1634.
    if (m_vec80.size() && (int)m_vec80.size() < 0)
    {
        NetEngineLog(0x2000001,
                     "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d",
                     0.0, (double)(int)m_vec80.size(), s_szExtRoutineFile, 1634);
        nCount = 0;
        if (nCount >= (int)m_vec80.size())
            nCount = (int)m_vec80.size();
    }
    else if (nCount < 0)
    {
        nCount = 0;
    }
    else if (nCount >= (int)m_vec80.size())
    {
        nCount = (int)m_vec80.size();
    }

    pnAttack[1] = 0;
    if (!m_vec80.empty() && nCount > 0)
    {
        DWORD i = 0;
        do
        {
            if (pnAttack[2] <= 0)
                pnAttack[2] = 1;
            CGObjChar* pMonster = Game_FindObjectByID(m_vec80.at(i));
            if (CheckValidTarget(pMonster))
            {
                CCmdSource* pSource = pMonster->m_pCmdSource;
                if (pSource)
                {
                    pSource->OnEvent(14, (DWORD)(DWORD_PTR)pnAttack, 0);
                    pnAttack[2] = (int)((double)pnAttack[2] * g_fMonsterAggroLinkDecreaseRatio);
                }
            }
            ++i;
        }
        while ((int)i < nCount);
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 3: a running owner whose run speed differs from the reference gets 100 % speed.

int AI::CTactics::Act_547860(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pOwner = m_pOwner;
    if (pOwner->m_Move.bySpeedMode == 1)
    {
        float fDiff = (float)(pOwner->m_fRunSpeed - (int)GObjChar_GetRefRunSpeed(pOwner));
        fDiff = (float)fabs(fDiff);
        if (fDiff > 0.000001f)
        {
            pOwner->m_Param.Set(24, 3, 0, 100.0f);
            m_pOwner->UpdateSpeed();
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 4: the target scans (dwParam1 nonzero: scan whatever m_b168 says)

int AI::CTactics::Act_5478F0(DWORD dwParam1, DWORD dwParam2)
{
    if (m_pOwner->IsCOS() != 1 && m_TimeManager.CheckTimer(1, g_dwAITick) > 0
        && (dwParam1 || !m_b168 || m_b168 == 3))
    {
        std::vector<DWORD> vecFound;
        DWORD dwRange = (DWORD)(__int64)m_fHomeRange;
        BYTE byFlags = 1;
        BYTE byHandler = 2;
        DWORD dwKind = m_pRef->dw90;
        bool bFound;
        if (dwKind & 4)
        {
            bFound = ScanCells(5, 3, &vecFound, &dwRange);
        }
        else if (!(dwKind & 0x80))
        {
            if (dwKind & 0x100)
            {
                byHandler = 5;
                byFlags = 17;
            }
            bFound = ScanCells(byFlags, byHandler, &vecFound, &dwRange);
        }
        else
        {
            bFound = ScanCells(5, 4, &vecFound, &dwRange);
        }
        if (bFound == 1)
        {
            CGObjChar* pFound = (CGObjChar*)(DWORD_PTR)vecFound.at(0);
            if (pFound && SetTarget(AI_RiderOf(pFound)->m_dwGameID, 0))
                return 2;
        }
    }
    return 0;
}

int AI::CTactics::Act_547AD0(DWORD dwParam1, DWORD dwParam2)
{
    if (m_TimeManager.CheckTimer(1, g_dwAITick) > 0 && (dwParam1 || !m_b168 || m_b168 == 3))
    {
        std::vector<DWORD> vecFound;
        DWORD dwRange = (DWORD)(__int64)m_fHomeRange;
        if (ScanCells(1, 2, &vecFound, &dwRange))
        {
            CGObjChar* pFound = (CGObjChar*)(DWORD_PTR)vecFound.at(0);
            if (pFound && SetTarget(AI_RiderOf(pFound)->m_dwGameID, 1))
                return 2;
        }
    }
    return 0;
}

// The scan of a COS or mercenary owner (slot 19): its enemies, else the nearer target of the
// leader +14C.
int AI::CTactics::Act_547C70(DWORD dwParam1, DWORD dwParam2)
{
    if (m_TimeManager.CheckTimer(1, g_dwAITick) <= 0)
        return 0;
    std::vector<DWORD> vecFound;
    DWORD dwRange = (DWORD)(__int64)m_fHomeRange;
    BYTE byFlags = 1;
    BYTE byHandler = 2;
    if (m_pRef->dw90 & 0x84)
        BSAssertFail();
    if (m_pOwner->IsMercenary() == 1)
    {
        byFlags = 5;
        byHandler = 6;
    }
    WORD wTypeID;
    if (TypeID_Is1_2_3_8(m_pOwner->GetTID(&wTypeID)))
    {
        byFlags = 2;
        byHandler = 7;
    }

    CGObjChar* pFound;
    if (ScanCells(byFlags, byHandler, &vecFound, &dwRange))
    {
        pFound = (CGObjChar*)(DWORD_PTR)vecFound.at(0);
    }
    else
    {
        CGObjChar* pLeader = Game_FindObjectByID(m_dw14C);
        if (!pLeader || pLeader->GetLifeState() != 1 || !pLeader->IsMonster())
            return 2;
        CTactics* pLeaderTactics = (CTactics*)pLeader->m_pCmdSource;
        if (!pLeaderTactics)
        {
            BSAssertFail();
            return 2;
        }
        CGObjChar* pCur = Game_FindObjectByID(pLeaderTactics->m_aTarget[0].dwID);
        CGObjChar* pReserve = Game_FindObjectByID(pLeaderTactics->m_aTarget[1].dwID);
        pCur = IsValidTarget(pCur);
        pReserve = IsValidTarget(pReserve);
        float fCur = 1000000.0f;
        float fReserve = 1000000.0f;
        if (pCur)
            fCur = AI_GetDistance(m_pOwner, pCur);
        if (pReserve)
            fReserve = AI_GetDistance(m_pOwner, pReserve);
        pFound = fReserve < fCur ? pReserve : pCur;
    }
    if (!pFound)
        return 0;
    if (SetTarget(AI_RiderOf(pFound)->m_dwGameID, 0))
        return 2;
    return 0;
}

// The scan of slot 21: the monsters around.
int AI::CTactics::Act_547F40(DWORD dwParam1, DWORD dwParam2)
{
    if (m_TimeManager.CheckTimer(1, g_dwAITick) > 0)
    {
        std::vector<DWORD> vecFound;
        DWORD dwRange = (DWORD)(__int64)m_fHomeRange;
        if (ScanCells(2, 0, &vecFound, &dwRange) == 1)
        {
            CGObjChar* pFound = (CGObjChar*)(DWORD_PTR)vecFound.at(0);
            if (pFound && SetTarget(pFound->m_dwGameID, 0))
                return 2;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 5: an attack (dwParam1 as for action 1) goes to action 1, then the target may change
// (reference b20: 1 the attacker, 2 SelectTarget with the slot action 1 gave).

int AI::CTactics::Act_548090(DWORD dwParam1, DWORD dwParam2)
{
    const int* pnAttack = (const int*)(DWORD_PTR)dwParam1;
    DWORD dwID = (DWORD)pnAttack[0];
    UpdateRunMode(0);
    // The slot is written over the parameter (an action 1 that does not write it leaves the
    // pointer).
    DWORD dwSlot = dwParam1;
    if ((this->*m_apfnAction[1])(dwParam1, (DWORD)(DWORD_PTR)&dwSlot))
        return 1;
    DWORD dwCurID = m_aTarget[0].dwID;
    BYTE byMode = m_pRef->ab20[0];
    if (byMode == 1)
    {
        if (dwCurID != dwID)
            SetTarget(dwID, 1);
    }
    else if (byMode == 2)
    {
        CGObjChar* pTarget = SelectTarget((BYTE)dwSlot, dwID);
        if (pTarget && pTarget->m_dwGameID != dwCurID)
        {
            SetTarget(pTarget->m_dwGameID, 1);
            return 0;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 6: give up the target (dwParam1 the target)

// 1 for the reference modes b89 1 and 2 (and 3 below HP grade 2), else 1 when the target is
// out of the pursuit range.
int AI::CTactics::Act_548120(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    if (m_pRef->dw90 & 4)
        BSAssertFail();
    if (m_pRef->dw90 & 0x80)
        BSAssertFail();
    float fDist = AI_GetDistance(m_pOwner, pTarget);
    BYTE byMode = m_pRef->b89;
    if (byMode && (byMode <= 2 || (byMode == 3 && GetHPGrade() < 2)))
        return 1;
    return IsInPursuitRange(fDist) ? 0 : 1;
}

// Tactics flag 4: a player with a trader's cart (a COS's owner) 15 nearer than the target
// becomes the target.
int AI::CTactics::Act_5481A0(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    if (!(m_pRef->dw90 & 4))
        BSAssertFail();
    float fDist = AI_GetDistance(m_pOwner, pTarget);
    CGObjChar* pOther = NULL;
    if (pTarget->IsPC() == 1)
    {
        pOther = static_cast<CGObjPC*>(pTarget)->m_COSManager.GetCart();
        if (!pOther || !pOther->IsTraderSideJob())
            pOther = NULL;
    }
    else if (pTarget->IsCOS() == 1)
    {
        pOther = static_cast<CGObjCOS*>(pTarget)->m_pOwner;
    }
    CGObjChar* pValid = CheckValidTarget(pOther);
    if (!pValid)
        return 0;
    if ((int)(fDist - AI_GetDistance(m_pOwner, pValid)) < 15)
        return 0;
    SetTarget(pValid->m_dwGameID, 0);
    return 2;
}

// Tactics flag 0x80: the same with a thief.
int AI::CTactics::Act_548270(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    if (!(m_pRef->dw90 & 0x80))
        BSAssertFail();
    float fDist = AI_GetDistance(m_pOwner, pTarget);
    CGObjChar* pOther = NULL;
    if (pTarget->IsPC() == 1)
    {
        pOther = static_cast<CGObjPC*>(pTarget)->m_COSManager.GetCart();
        if (pOther && !pOther->IsThiefSideJob())
            pOther = NULL;
    }
    else if (pTarget->IsCOS() == 1)
    {
        pOther = static_cast<CGObjCOS*>(pTarget)->m_pOwner;
    }
    CGObjChar* pValid = CheckValidTarget(pOther);
    if (!pValid)
        return 0;
    if ((int)(fDist - AI_GetDistance(m_pOwner, pValid)) < 15)
        return 0;
    SetTarget(pValid->m_dwGameID, 0);
    return 2;
}

// Both flags: a target beyond the battle range is swapped for a reserve within it; 1 when the
// squad refused it.
int AI::CTactics::Act_548340(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    if (m_fBattleRange < AI_GetDistance(m_pOwner, pTarget) && m_aTarget[1].dwID)
    {
        CGObjChar* pReserve = IsValidTarget(Game_FindObjectByID(m_aTarget[1].dwID));
        if (pReserve && m_fBattleRange > AI_GetDistance(m_pOwner, pReserve))
        {
            if (!SetTarget(pReserve->m_dwGameID, 1))
                return 1;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 7: the run mode against the target (dwParam1 the target, dwParam2 the BYTE mode: 0xFF
// none, 1 beyond the reference range, 2 / 3 near / far after 5 s on the target)

int AI::CTactics::Act_5483C0(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    BYTE* pbyMode = (BYTE*)(DWORD_PTR)dwParam2;
    DWORD dwKind = m_pRef->dw90;
    if ((dwKind & 4) || (dwKind & 0x80) || !m_pRef->b79 || m_pRef->b79 == 2)
        return 0;
    if (m_TimeManager.CheckTimer(6, g_dwAITick) <= 0)
        return 0;
    if (!pTarget)
        return 2;
    *pbyMode = 0xFF;
    float fDist = AI_GetDistance(m_pOwner, pTarget);
    if (!((float)(int)m_pRef->dw7C > fDist))
    {
        *pbyMode = 1;
        return 2;
    }
    if (g_dwAITick - m_aTarget[0].dwTime < 5000)
        return 0;
    float fLimit = pTarget->IsMoving() == 1 ? 100.0f : 150.0f;
    *pbyMode = fLimit > fDist ? 2 : 3;
    return 2;
}

int AI::CTactics::Act_5484B0(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    BYTE* pbyMode = (BYTE*)(DWORD_PTR)dwParam2;
    DWORD dwKind = m_pRef->dw90;
    if ((dwKind & 4) || (dwKind & 0x80) || !m_pRef->b79 || m_pRef->b79 == 2)
        return 0;
    if (m_TimeManager.CheckTimer(6, g_dwAITick) <= 0)
        return 0;
    if (!pTarget)
        return 2;
    *pbyMode = 0xFF;
    float fDist = AI_GetDistance(m_pOwner, pTarget);
    if (!((float)(int)(m_pRef->dw7C + 100) > fDist))
    {
        *pbyMode = 1;
        return 2;
    }
    if (g_dwAITick - m_aTarget[0].dwTime < 5000)
        return 0;
    float fLimit = pTarget->IsMoving() == 1 ? 200.0f : 250.0f;
    *pbyMode = fLimit > fDist ? 2 : 3;
    return 2;
}

// ---------------------------------------------------------------------------------------------
// Action 8: follow the leader +14C (dwParam2 the BYTE result, 0: give up)

// A monster follows its leader: 65 or more away it gives up; within its BC radius (and not
// moving) it steps to a random place around the leader.
int AI::CTactics::Act_5485B0(DWORD dwParam1, DWORD dwParam2)
{
    BYTE* pbyResult = (BYTE*)(DWORD_PTR)dwParam2;
    if (!m_dw14C || m_TimeManager.CheckTimer(7, g_dwAITick) <= 0)
        return 0;
    CGObjChar* pLeader = IsValidTarget(Game_FindObjectByID(m_dw14C));
    if (!pLeader)
        return 0;
    if (pLeader->IsPC() == 1
        && static_cast<CGObjPC*>(pLeader)->m_COSManager.m_pRide == (CGObjCOS*)m_pOwner)
    {
        return 0;
    }
    float fDist = AI_GetDistance(m_pOwner, pLeader);
    if (!(fDist < 65.0f))
    {
        *pbyResult = 0;
        return 2;
    }
    if (m_fBCRadius < fDist || m_pOwner->IsMoving())
        return 0;

    float fRadius = (float)((int)pLeader->GetBCRadius() + m_fBCRadius);
    GOBJ_PLACE ownerPlace = GObj_Place(m_pOwner);
    GOBJ_PLACE place = GObj_Place(pLeader);
    int nDir = abs(rand()) % 36;
    GetSingleton_CGameAI();
    float fStep = (float)((int)(abs(rand()) % 5 + 1) + fRadius);
    float afOffset[3];
    afOffset[0] = g_afAIDirection[nDir][0] * fStep;
    afOffset[1] = g_afAIDirection[nDir][1] * fStep;
    afOffset[2] = fStep * g_afAIDirection[nDir][2];
    place.x = place.x + afOffset[0];
    place.y = place.y + afOffset[1];
    place.z = place.z + afOffset[2];
    Region_Normalize(&place.x, &place.wRegionID);
    float afDir[3];
    Region_GetOffsetXZ(afDir, &ownerPlace.x, &place.x, &ownerPlace.wRegionID, &place.wRegionID);
    float fLength = Vec3_Length(afDir);
    Vec3_Normalize(afDir);
    MoveTo(afDir, fLength);
    return 0;
}

// A COS or mercenary (slot 19): gives up a living leader near enough in the regions once it
// is 200 (a monster leader: its largest skill range + 200) or more away.
int AI::CTactics::Act_5487B0(DWORD dwParam1, DWORD dwParam2)
{
    BYTE* pbyResult = (BYTE*)(DWORD_PTR)dwParam2;
    if (!m_dw14C || m_TimeManager.CheckTimer(7, g_dwAITick) <= 0)
        return 0;
    CGObjChar* pLeader = Game_FindObjectByID(m_dw14C);
    if (!pLeader || pLeader->GetLifeState() != 1)
        return 0;
    CGObjChar* pOwner = m_pOwner;
    if (!Region_IsNear(&GObj_Place(pOwner).wRegionID, &GObj_Place(pLeader).wRegionID))
        return 0;
    float fDist = AI_GetDistance(pOwner, pLeader);
    float fLimit;
    if (pLeader->IsMonster())
        fLimit = (float)((double)((CTactics*)pLeader->m_pCmdSource)->m_wMaxSkillRange + 200.0);
    else
        fLimit = 200.0f;
    if (fLimit > fDist)
        return 0;
    *pbyResult = 0;
    return 2;
}

// A pet (slot 18): gives up a living leader more than 66 away unless it is in state 3.
int AI::CTactics::Act_5488B0(DWORD dwParam1, DWORD dwParam2)
{
    BYTE* pbyResult = (BYTE*)(DWORD_PTR)dwParam2;
    if (!m_dw14C || m_TimeManager.CheckTimer(7, g_dwAITick) <= 0)
        return 0;
    CGObjChar* pLeader = Game_FindObjectByID(m_dw14C);
    if (!pLeader || pLeader->GetLifeState() != 1 || m_pCurState->GetStateID() == 3)
        return 0;
    if (!(AI_GetDistance(m_pOwner, pLeader) > 66.0f))
        return 0;
    *pbyResult = 0;
    return 2;
}

// ---------------------------------------------------------------------------------------------
// Action 9: the call for help (once)

int AI::CTactics::Act_548950(DWORD dwParam1, DWORD dwParam2)
{
    DWORD dwKind = m_pRef->dw90;
    // BUG(GS-991): the HP grade is never negative, so the call for help never happens.
    if ((dwKind & 4) || (dwKind & 0x80) || m_pRef->ab20[1] == 2 || m_bAC
        || !FindValidTarget(m_aTarget[0].dwID) || GetHPGrade() >= 0)
    {
        return 1;
    }
    m_bAC = 1;
    CallForHelp();
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 10: the run mode (dwParam2 the BYTE result: 1 run, 0 walk)

int AI::CTactics::Act_5489B0(DWORD dwParam1, DWORD dwParam2)
{
    BYTE* pbyRun = (BYTE*)(DWORD_PTR)dwParam2;
    CGObjChar* pOwner = m_pOwner;
    if (pOwner->m_fRunSpeed <= 0.000001f)
    {
        *pbyRun = 0;
        return 0;
    }
    if (pOwner->m_fWalkSpeed <= 0.000001f)
    {
        *pbyRun = 1;
        return 0;
    }
    WORD wState = m_pCurState->GetStateID();
    if (wState == 2)
    {
        *pbyRun = 0;
        return 0;
    }
    if (wState == 4)
    {
        if (GetHPGrade() < 3)
            return 0;
        *pbyRun = 0;
        return 0;
    }
    *pbyRun = 1;
    return 0;
}

// A pet or mercenary (slots 18 / 19): runs, at the speed of its owner (dwParam1 points to the
// float distance to the owner: from 80 on the owner's run speed, x 1.25 while it runs).
int AI::CTactics::Act_548A30(DWORD dwParam1, DWORD dwParam2)
{
    float fDist = *(const float*)(DWORD_PTR)dwParam1;
    BYTE* pbyRun = (BYTE*)(DWORD_PTR)dwParam2;
    WORD wState = m_pCurState->GetStateID();
    if (wState == 3 || wState == 13)
    {
        *pbyRun = 1;
        CGObjChar* pOwner = m_pOwner;
        if ((float)(int)GObjChar_GetRefRunSpeed(pOwner) > pOwner->m_fSpeed)
        {
            m_pOwner->m_Param.Set(24, 3, 0, 100.0f);
            m_pOwner->UpdateSpeed();
            return 0;
        }
        return 0;
    }

    *pbyRun = 1;
    CGObjChar* pOwner = m_pOwner;
    CGObjChar* pMaster = static_cast<CGObjCOS*>(pOwner)->m_pOwner;
    float fRefSpeed = (float)(int)GObjChar_GetRefRunSpeed(pOwner);
    float fSpeed;
    if (80.0f > fDist)
    {
        fSpeed = pMaster->m_fSpeed;
    }
    else
    {
        fSpeed = pMaster->m_fRunSpeed;
        if (pMaster->m_Move.bySpeedMode == 1)
            fSpeed = (float)(fSpeed * 1.25);
    }
    float fPercent = (float)(fSpeed * 100.0 / fRefSpeed);
    if ((int)fPercent == 100000)
        return 0;
    float fValue = pOwner->m_Param.GetValue(24);
    float fWanted = (float)(fPercent * fRefSpeed / 100.0);
    float fDiff = (float)fabs((float)(fValue - fWanted));
    if (fDiff < 0.000001f)
        return 0;
    pOwner->m_Param.Set(24, 3, 0, fPercent);
    pOwner->UpdateSpeed();
    return 0;
}
