#include "GameServer/AITactics.h"

#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow, RefNestRow
#include "GameServer/GameAI.h"
#include "GameServer/GameExtern.h"              // GetSingleton_CGameAI
#include "GameServer/GameMath.h"                // REGION_SIZE
#include "GameServer/GameServerExtern.h"        // Game_FindObjectByID
#include "GameServer/GameWorldExtern.h"         // GObj_Place, g_pCC387C
#include "GameServer/GObjChar.h"
#include "GameServer/LineUpper_MK.h"
#include "GameServer/MsgBlock.h"

// AITacticsTarget.cpp: the targets of AI::CTactics, its squad, the scans of the cells around
// the owner and the AI messages between the monsters.

std::vector<void*> g_vecAICells;

// ---------------------------------------------------------------------------------------------
// Provided by GS50 / GS53: the AI message factory of CGameAI and the squad.

// sub_54C6A0 (CGameAI in eax, type pushed): a message of the factory (+9C) with the type,
// reset; NULL (asserted) when the factory is empty. Provided by GS50.
AI::CAIMsg* GameAI_AllocAIMsg(CGameAI* pAI, WORD wType);

// ---------------------------------------------------------------------------------------------
// The helpers

// sub_540B90 (object in esi, mask pushed): TRUE when the object is of a kind of the mask (1 a
// player, 2 a monster, 4 a COS, 8 an item, 0x10 a siege object of type 1, 4 or 3).
bool AI_IsObjKind(CGObj* pObj, BYTE byMask)
{
    bool bResult = false;
    if (byMask & 1)
        bResult = pObj->IsPC() == 1;
    if ((byMask & 2) && pObj->IsMonster() == 1)
        bResult = true;
    if ((byMask & 4) && pObj->IsCOS() == 1)
        bResult = true;
    if ((byMask & 8) && pObj->IsItem() == 1)
        bResult = true;
    if ((byMask & 0x10)
        && (pObj->IsSiegeObjectType1() == 1 || pObj->IsSiegeObjectType4() == 1
            || pObj->IsSiegeObjectType3() == 1))
    {
        return true;
    }
    return bResult;
}

// sub_545550 (destination in eax, source in ecx): the fields of the target (not +0E).
AI::AI_TARGET* AITarget_Copy(AI::AI_TARGET* pDest, const AI::AI_TARGET* pSrc)
{
    pDest->dwID = pSrc->dwID;
    pDest->dw04 = pSrc->dw04;
    pDest->dwAggro = pSrc->dwAggro;
    pDest->b0C = pSrc->b0C;
    pDest->bSet = pSrc->bSet;
    pDest->dwTime = pSrc->dwTime;
    return pDest;
}

// sub_545580 (eax, ecx): the fields of the two targets swapped (std::swap through a copy).
AI::AI_TARGET* AITarget_Swap(AI::AI_TARGET* pA, AI::AI_TARGET* pB)
{
    BYTE b0C = pB->b0C;
    BYTE bSet = pB->bSet;
    DWORD dwAggro = pB->dwAggro;
    DWORD dwTime = pB->dwTime;
    DWORD dwID = pB->dwID;
    pB->dwID = pA->dwID;
    DWORD dw04 = pB->dw04;
    pB->dw04 = pA->dw04;
    pB->dwAggro = pA->dwAggro;
    pB->b0C = pA->b0C;
    pB->bSet = pA->bSet;
    pB->dwTime = pA->dwTime;
    pA->dw04 = dw04;
    pA->dwID = dwID;
    pA->dwAggro = dwAggro;
    pA->b0C = b0C;
    pA->bSet = bSet;
    pA->dwTime = dwTime;
    return pA;
}

namespace
{

inline void AITarget_Clear(AI::AI_TARGET* pTarget)
{
    pTarget->bSet = 0;
    pTarget->dwTime = 0;
    pTarget->dw04 = 0;
    pTarget->dwAggro = 0;
    pTarget->b0C = 0;
}

// The owner's command for the emotion / run mode (0x704F, one BYTE); a refused message is
// skipped and released (asserted).
void PushByteCmd(AI::CTactics* pTactics, WORD wOpcode, BYTE byValue, BOOL bAssert)
{
    CMsg* pMsg = pTactics->AllocCmdMsg(wOpcode);
    pMsg->WriteBytes(&byValue, 1);
    if (!pTactics->PushCmd(pMsg))
    {
        if (bAssert)
            BSAssertFail();
        pMsg->m_wReadPos = pMsg->m_wWritePos;
        pTactics->ReleaseCmdMsg(pMsg);
    }
}

} // namespace

// ---------------------------------------------------------------------------------------------
// AI::CTactics: the targets and the squad

bool AI::CTactics::SetTarget(DWORD dwTargetID, BYTE bForce)
{
    if (!dwTargetID)
    {
        LeaveSquad();
        for (int i = 0; i < 10; ++i)
            m_adwSquadData[i] = 0;
        return true;
    }
    DWORD dwFlags = m_pRef->dw90;
    if ((dwFlags & 4) || (dwFlags & 0x80))
        bForce = 1;
    m_aTarget[0].dwID = dwTargetID;
    m_aTarget[0].dwTime = g_dwAITick;
    if (JoinTargetSquad(bForce))
    {
        for (int i = 0; i < 10; ++i)
            m_adwSquadData[i] = 0;
        return false;
    }
    return m_aTarget[0].dwID != 0;
}

DWORD AI::CTactics::GetSquadMax()
{
    return GameWorld_GetSquadMax(m_pOwner->m_WorldContext.m_pGameWorld);
}

BOOL AI::CTactics::JoinTargetSquad(BYTE bForce)
{
    if (!m_aTarget[0].dwID)
        return TRUE;
    LeaveSquad();
    m_pSquad = GetSingleton_CGameAI()->m_pSquadManager->JoinSquad(m_aTarget[0].dwID, this,
                                                                   bForce);
    return m_pSquad == NULL;
}

int AI::CTactics::LeaveSquad()
{
    CSquad* pSquad = m_pSquad;
    if (pSquad)
        pSquad->Leave(&pSquad, this);
    m_pSquad = NULL;
    m_dwSquadSlot = 0;
    return 0;
}

CGObjChar* AI::CTactics::FindValidTarget(DWORD dwID)
{
    if (!dwID)
        return NULL;
    CGObjChar* pChar = Game_FindObjectByID(dwID);
    return IsValidTarget(pChar) ? pChar : NULL;
}

CGObjChar* AI::CTactics::CheckValidTarget(CGObjChar* pChar)
{
    if (!pChar)
        return NULL;
    return IsValidTarget(pChar) ? pChar : NULL;
}

CGObjChar* AI::CTactics::IsValidTarget(CGObjChar* pChar)
{
    if (!pChar || !pChar->IsChar() || pChar->GetLifeState() != 1 || !m_pOwner)
        return NULL;
    if (m_pOwner->IsCOS() || m_pOwner->IsCart())
        return pChar;
    BYTE byBodyMode = pChar->GetBodyMode();
    if ((byBodyMode < 2 || byBodyMode > 4)
        && ((byBodyMode != 6 && byBodyMode != 7) || (m_pRef->dw90 & 0x200)))
    {
        return pChar;
    }
    return NULL;
}

CGObjChar* AI::CTactics::SelectTarget(BYTE bMode, DWORD dwID)
{
    if (bMode == 0)
        return Game_FindObjectByID(m_aTarget[0].dwID);

    if (bMode == 1)
    {
        DWORD dwSkillRange = m_pSkill->m_dw48;
        CGObjChar* pCur = Game_FindObjectByID(m_aTarget[0].dwID);
        CGObjChar* pReserve = Game_FindObjectByID(m_aTarget[1].dwID);
        CGObjChar* pValid = CheckValidTarget(pCur);
        if (!pValid)
        {
            // The reserve takes over.
            m_aTarget[0].dwID = m_aTarget[1].dwID;
            m_aTarget[0].dw04 = m_aTarget[1].dw04;
            m_aTarget[0].dwAggro = m_aTarget[1].dwAggro;
            m_aTarget[0].b0C = m_aTarget[1].b0C;
            m_aTarget[0].bSet = m_aTarget[1].bSet;
            m_aTarget[0].dwTime = m_aTarget[1].dwTime;
            m_aTarget[1].dwID = 0;
            m_aTarget[1].dw04 = 0;
            m_aTarget[1].dwAggro = 0;
            m_aTarget[1].bSet = 0;
            m_aTarget[1].b0C = 0;
            m_aTarget[1].dwTime = 0;
            return pReserve;
        }
        CGObjChar* pValidReserve = CheckValidTarget(pReserve);
        if (!pValidReserve)
            return pValid;
        if ((int)m_aTarget[1].dwAggro <= (int)m_aTarget[0].dwAggro
            && g_dwAITick - m_aTarget[0].dwTime < 2 * dwSkillRange)
        {
            return pValid;
        }
        AITarget_Swap(&m_aTarget[1], &m_aTarget[0]);
        return pValidReserve;
    }

    CGObjChar* pCur = Game_FindObjectByID(m_aTarget[0].dwID);
    CGObjChar* pNew = Game_FindObjectByID(dwID);
    if (!pNew)
        return pCur;
    CGObjChar* pValid = CheckValidTarget(pCur);
    if (pValid)
    {
        float fNewDist = AI_GetDistance(m_pOwner, pNew);
        float fCurDist = AI_GetDistance(m_pOwner, pValid);
        if (fCurDist <= fNewDist)
            return pValid;
        // The new one is nearer: the current one goes into reserve.
        AITarget_Copy(&m_aTarget[1], &m_aTarget[0]);
    }
    AITarget_Clear(&m_aTarget[0]);
    m_aTarget[0].dwID = dwID;
    m_aTarget[0].dwTime = g_dwAITick;
    m_aTarget[0].bSet = 1;
    return pNew;
}

// ---------------------------------------------------------------------------------------------
// AI::CTactics: the scans

BYTE AI::CTactics::GetScanRange(DWORD* pdwRange, CGObjChar* pTarget)
{
    if (!pTarget)
    {
        *pdwRange = (DWORD)(__int64)m_fHomeRange;
        return 1;
    }
    float fRange = m_fHomeRange;
    int nOwnerLevel = m_pOwner->GetLevel();
    int nDiff = nOwnerLevel - pTarget->GetLevel();
    if (nDiff >= 4)
        fRange = (float)((double)fRange * (double)1.4f);
    else if (nDiff >= 1)
        fRange = (float)((double)fRange * (double)1.2f);
    else if (nDiff <= -7)
        fRange = (float)((double)fRange * (double)0.6f);
    else if (nDiff <= -4)
        fRange = (float)((double)fRange * (double)0.8f);
    *pdwRange = (DWORD)(__int64)fRange;
    return 1;
}

bool AI::CTactics::CollectNearMonsters(CGObjChar* pTarget)
{
    DWORD dwRange = 0;
    GetScanRange(&dwRange, pTarget);
    return CollectNearestMonsters(&dwRange, &m_vec80);
}

bool AI::CTactics::CollectNearestMonsters(const DWORD* pdwRange, std::vector<DWORD>* pvecID)
{
    if (!m_pOwner->m_pRegionLink)
        return false;
    if ((double)*pdwRange >= REGION_SIZE)
        BSAssertFail();

    CLineUpper_MK lineUp;
    lineUp.Reset();
    float fRange = (float)(double)*pdwRange;
    pvecID->erase(pvecID->begin(), pvecID->end());
    g_vecAICells.erase(g_vecAICells.begin(), g_vecAICells.end());
    GOBJ_POSITION pos;
    Map_CollectCells(&g_vecAICells, &GObj_Place(m_pOwner),
                     (const DWORD*)m_pOwner->GetWorldID(&pos), fRange);

    // The cell index is a WORD compared with the low WORD of the count.
    DWORD dwCells = g_vecAICells.size();
    if (dwCells)
    {
        WORD i = 0;
        do
        {
            CMsgBlock* pBlock = (CMsgBlock*)g_vecAICells.at(i);
            if (pBlock)
            {
                LayerObjMap::iterator it;
                DWORD dwCount;
                pBlock->GetObjLayerObjs(m_pOwner, &it, &dwCount);
                for (DWORD n = 0; n < dwCount; ++n, ++it)
                {
                    CGObj* pObj = it->second;
                    if (pObj == (CGObj*)m_pOwner || !AI_IsObjKind(pObj, 2))
                        continue;
                    const char* pszName = pObj->GetCodeName();
                    int nAutoLen = lstrlenA("MOB_AUTOMOB");
                    int nLen = lstrlenA(pszName);
                    if (CompareStringA(LOCALE_USER_DEFAULT, 0, pszName, nLen, "MOB_AUTOMOB",
                                       nAutoLen) == CSTR_EQUAL)
                    {
                        continue;
                    }
                    float fDist = AI_GetDistance(m_pOwner, pObj);
                    if (fRange >= fDist)
                    {
                        lineUp.Push(pObj->m_dwGameID, fDist);
                        lineUp.SiftUp((DWORD)lineUp.m_nCount);
                    }
                }
            }
            ++i;
        }
        while (i < (WORD)dwCells);
    }

    for (DWORD n = 0; n < 10; ++n)
    {
        DWORD dwID = lineUp.Pop();
        if (!dwID)
            break;
        pvecID->push_back(dwID);
    }
    return pvecID->size() == 0;
}

bool AI::CTactics::ScanCells(DWORD dwFlags, BYTE byHandler, std::vector<DWORD>* pvecResult,
                             DWORD* pdwRange)
{
    pvecResult->resize(1);
    if (!m_pOwner->m_pRegionLink)
        return false;
    if ((double)*pdwRange >= REGION_SIZE)
        BSAssertFail();
    float fRange = (float)*pdwRange;
    g_vecAICells.erase(g_vecAICells.begin(), g_vecAICells.end());
    GOBJ_POSITION pos;
    Map_CollectCells(&g_vecAICells, &GObj_Place(m_pOwner),
                     (const DWORD*)m_pOwner->GetWorldID(&pos), fRange);

    PFN_HANDLER pfnHandler = m_apfnHandler[byHandler];
    DWORD dwFound = 0;
    WORD wCells = (WORD)g_vecAICells.size();
    if (wCells)
    {
        WORD i = 0;
        do
        {
            CMsgBlock* pBlock = (CMsgBlock*)g_vecAICells.at(i);
            if (pBlock)
            {
                if (dwFlags & 1)
                {
                    LayerPCMap::iterator it;
                    DWORD dwCount;
                    pBlock->GetObjLayerPCs(m_pOwner, &it, &dwCount);
                    for (DWORD n = 0; n < dwCount; ++n, ++it)
                    {
                        CGObj* pObj = (CGObj*)it->second;
                        if (pObj != (CGObj*)m_pOwner)
                        {
                            (this->*pfnHandler)(dwFlags, (DWORD)(DWORD_PTR)pvecResult,
                                                (DWORD)(DWORD_PTR)pObj,
                                                (DWORD)(DWORD_PTR)pdwRange,
                                                (DWORD)(DWORD_PTR)&dwFound);
                        }
                    }
                }
                if (dwFlags & 0x1E)
                {
                    LayerObjMap::iterator it;
                    DWORD dwCount;
                    pBlock->GetObjLayerObjs(m_pOwner, &it, &dwCount);
                    for (DWORD n = 0; n < dwCount; ++n, ++it)
                    {
                        CGObj* pObj = it->second;
                        if (pObj != (CGObj*)m_pOwner)
                        {
                            (this->*pfnHandler)(dwFlags, (DWORD)(DWORD_PTR)pvecResult,
                                                (DWORD)(DWORD_PTR)pObj,
                                                (DWORD)(DWORD_PTR)pdwRange,
                                                (DWORD)(DWORD_PTR)&dwFound);
                        }
                    }
                }
            }
            ++i;
        }
        while (i < wCells);
    }
    return pvecResult->at(0) != 0;
}

// ---------------------------------------------------------------------------------------------
// AI::CTactics: the AI messages to the other monsters

DWORD_PTR AI::CTactics::CallForHelp()
{
    if (m_pRef->ab20[1] == 2)
        return (DWORD_PTR)m_pRef;
    CAIMsg* pMsg = GameAI_AllocAIMsg(GetSingleton_CGameAI(), 1);
    if (!pMsg)
        return 0;

    // The message read by OnMsg1.
    DWORD dwTargetID = m_aTarget[0].dwID;
    pMsg->Write<BYTE>(m_pRef->ab20[1]);
    pMsg->Write<DWORD>(m_pOwner->m_dwGameID);
    pMsg->Write<DWORD>(m_pRef->TacticsID);
    pMsg->Write<BYTE>(m_pOwner->GetLevel());
    pMsg->Write<DWORD>(dwTargetID);
    ++pMsg->m_nRefCount;

    float fRadius = 500.0f;
    if (m_pNest)
        fRadius = (float)(int)m_pNest->m_pRef->Radius;
    g_vecAICells.erase(g_vecAICells.begin(), g_vecAICells.end());
    GOBJ_POSITION pos;
    Map_CollectCells(&g_vecAICells, &GObj_Place(m_pOwner),
                     (const DWORD*)m_pOwner->GetWorldID(&pos), fRadius);
    DWORD dwCells = g_vecAICells.size();
    for (DWORD i = 0; i < dwCells; ++i)
    {
        CMsgBlock* pBlock = (CMsgBlock*)g_vecAICells.at(i);
        if (!pBlock)
            continue;
        LayerObjMap::iterator it;
        DWORD dwCount = 0;
        pBlock->GetObjLayerObjs(m_pOwner, &it, &dwCount);
        for (DWORD n = 0; n < dwCount; ++n, ++it)
        {
            CGObjChar* pObj = (CGObjChar*)it->second;
            if (pObj->IsMonster() != 1)
                continue;
            CCmdSource* pSource = pObj->m_pCmdSource;
            if (pSource && pSource != this)
                ((CTactics*)pSource)->SetMsg(pMsg);
        }
    }
    pMsg->Release();

    PushByteCmd(this, 0x704F, 12, TRUE);
    return (DWORD_PTR)m_TimeManager.SetTimer(3000, 11, 0, g_dwAITick, 1);
}

LONG AI::CTactics::CallMonstersAround(CMsgBlock* pBlock)
{
    CAIMsg* pMsg = GameAI_AllocAIMsg(GetSingleton_CGameAI(), 4);
    if (!pMsg)
        return 0;
    pMsg->Write<DWORD>(m_pOwner->m_dwGameID);
    ++pMsg->m_nRefCount;

    CMsgBlock* pOwnBlock = (CMsgBlock*)m_pOwner->m_pRegionLink;
    DWORD dwCount = 0;
    LayerObjMap::iterator it;
    if (pOwnBlock)
    {
        pOwnBlock->GetObjLayerObjs(m_pOwner, &it, &dwCount);
        for (DWORD n = 0; n < dwCount; ++n, ++it)
        {
            CGObjChar* pObj = (CGObjChar*)it->second;
            if (pObj != m_pOwner && pObj->IsMonster() == 1)
            {
                CCmdSource* pSource = pObj->m_pCmdSource;
                if (pSource)
                    ((CTactics*)pSource)->SetMsg(pMsg);
            }
        }
    }
    pBlock->GetObjLayerObjs(m_pOwner, &it, &dwCount);
    for (DWORD n = 0; n < dwCount; ++n, ++it)
    {
        CGObjChar* pObj = (CGObjChar*)it->second;
        if (pObj->IsMonster() == 1)
        {
            CCmdSource* pSource = pObj->m_pCmdSource;
            if (pSource)
                ((CTactics*)pSource)->SetMsg(pMsg);
        }
    }
    return pMsg->Release();
}

int AI::CTactics::OnMsg1(CAIMsg* pMsg)
{
    if (m_pRef->ab20[2] == 2)
        return 0;
    BYTE bAnyTactics;
    DWORD dwSenderID;
    DWORD dwTacticsID;
    BYTE bForce;
    DWORD dwTargetID;
    pMsg->BeginRead();
    pMsg->Read(&bAnyTactics, 1);
    pMsg->Read(&dwSenderID, 4);
    pMsg->Read(&dwTacticsID, 4);
    pMsg->Read(&bForce, 1);
    pMsg->Read(&dwTargetID, 4);
    pMsg->EndRead();

    if (!bAnyTactics && dwTacticsID != m_pRef->TacticsID)
        return 0;
    if (!FindValidTarget(dwSenderID)
        || (bForce != 1 && m_pCurState->GetStateID() == AI_STATE_BATTLE))
    {
        return 0;
    }
    CGObjChar* pTarget = FindValidTarget(dwTargetID);
    if (!pTarget)
        return 0;
    if (!m_pOwner->IsEnemy((int)(INT_PTR)pTarget, 1))
        return 0;
    double dHP = (double)m_pOwner->GetCurHP() * 100.0;
    float fHPPercent = (float)(dHP / (double)m_pOwner->GetMaxHP());
    if (fHPPercent < 80.0f)
        return 0;
    if (IsInPursuitRange(AI_GetDistance(m_pOwner, pTarget)) != true)
        return 0;
    if (!(GObj_Place(m_pOwner).wRegionID & 0x8000))
    {
        GOBJ_PLACE place = GObj_Place(pTarget);
        int nPCorCOS = (m_pOwner->IsPC() || m_pOwner->IsCOS()) ? 1 : 0;
        DWORD dwResult = GameObjIDAllocator_ResolveMove(g_pCC387C, nPCorCOS, 1,
                                                        &GObj_Place(m_pOwner), &place, 0,
                                                        NULL);
        if (dwResult & 1)
            return 0;
    }
    if (SetTarget(dwTargetID, 1) != true)
        return 0;
    m_bAC = 1;
    ChangeState(AI_STATE_BATTLE, 0, 0);
    return 1;
}

int AI::CTactics::OnMsg2(CAIMsg* pMsg)
{
    DWORD dwTargetID = 0;
    DWORD dwDuration = 0;
    pMsg->BeginRead();
    pMsg->Read(&dwTargetID, 4);
    pMsg->Read(&dwDuration, 4);
    pMsg->EndRead();
    if (!Game_FindObjectByID(dwTargetID))
        return 0;
    SetTarget(0, 0);
    if (SetTarget(dwTargetID, 1))
    {
        WORD wState = m_pCurState->GetStateID();
        ChangeState(AI_STATE_BATTLE, 0, 0);
        m_pCurState->m_dwDuration = dwDuration;
        m_pCurState->m_dwNextState = wState;
        return 1;
    }
    ChangeState(AI_STATE_IDLE, 0, 0);
    return 0;
}

int AI::CTactics::OnMsg3(CAIMsg* pMsg)
{
    DWORD dwTargetID;
    DWORD dwDuration;
    pMsg->BeginRead();
    pMsg->Read(&dwTargetID, 4);
    pMsg->Read(&dwDuration, 4);
    pMsg->EndRead();
    if (!Game_FindObjectByID(dwTargetID))
        return 0;
    SetTarget(0, 0);
    if (SetTarget(dwTargetID, 1))
    {
        // The state left goes back to IDLE; the FLEE state gets the duration.
        m_pCurState->m_dwNextState = AI_STATE_IDLE;
        ChangeState(AI_STATE_FLEE, 0, 0);
        m_pCurState->m_dwDuration = dwDuration;
        return 1;
    }
    ChangeState(AI_STATE_IDLE, 0, 0);
    return 0;
}

int AI::CTactics::OnMsg4(CAIMsg* pMsg)
{
    DWORD dwSenderID;
    pMsg->BeginRead();
    pMsg->Read(&dwSenderID, 4);
    pMsg->EndRead();
    if (!Game_FindObjectByID(dwSenderID))
        return 0;
    DWORD dwRange = 0;
    GetScanRange(&dwRange, NULL);
    CollectNearestMonsters(&dwRange, &m_vec80);
    return 1;
}
