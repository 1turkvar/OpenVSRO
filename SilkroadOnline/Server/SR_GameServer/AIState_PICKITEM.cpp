#include "SR_GameServer/AIState.h"
#include "SR_GameServer/AIState_PICKITEM.h"

#include <math.h>
#include <stdlib.h>

#include "BSLib/BSDebug.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow
#include "SR_GameServer/AITactics.h"
#include "SR_GameServer/GameAI.h"                  // AI_GetDistance
#include "EngineCommon/EngineMath.h"                // Region_GetOffsetChecked, Vec3_Normalize
#include "SR_GameServer/GameServerExtern.h"        // Game_FindObjectByID
#include "SR_GameServer/GameWorldExtern.h"         // GObj_Place
#include "SR_GameServer/GItem.h"
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjCOS.h"

// The AI states (0x53DB90 .. 0x53E980 constructors, 0x559C00 .. 0x55B090 slots).

// sub_545B70 (AITacticsState.cpp): a random time in ms for the kind.
int AI_GetRandomDelay(int nKind);

namespace
{

// The actions of the tactics (+E8) as the states call them.
inline int AI_Act(AI::CTactics* pTactics, int nAction, DWORD dwParam1, DWORD dwParam2)
{
    return (pTactics->*pTactics->m_apfnAction[nAction])(dwParam1, dwParam2);
}

// The current target (NULL without one).
inline CGObjChar* AI_FindTarget(AI::CTactics* pTactics)
{
    if (!pTactics->m_aTarget[0].dwID)
        return NULL;
    return Game_FindObjectByID(pTactics->m_aTarget[0].dwID);
}

// sub_55A8B0: Update of IDLE and EMOTION (one function in the binary).
int AIState_UpdateIdle(CAIState* pState)
{
    if (pState->CAIState::Update() < 0)
    {
        pState->OnAIEvent(37, 0, 0);
        return 0;
    }
    if (AI_Act(pState->m_pTactics, 4, 0, 0) != 2 || pState->OnAIEvent(34, 0, 0) != 2)
    {
        BYTE byValue = 0xFF;
        if (AI_Act(pState->m_pTactics, 8, 0, (DWORD)(DWORD_PTR)&byValue) == 2)
            pState->OnAIEvent(43, byValue, 0);
    }
    return 0;
}

}  // namespace

int CAIState_EMOTION::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    m_dwDuration = AI_GetRandomDelay(m_wStateID);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// FLEE

int CAIState_FLEE::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    m_dwDuration = AI_GetRandomDelay(4);
    m_pTactics->SetTimer(4, 100, 0, g_dwAITick, 0);
    m_pTactics->UpdateRunMode(0.0f);
    return 0;
}

int CAIState_FLEE::Update()
{
    if (CAIState::Update() < 0)
    {
        m_pTactics->ChangeState((int)m_dwNextState, 0, 0);
        return 0;
    }
    CGObjChar* pTarget = AI_FindTarget(m_pTactics);
    if ((m_pTactics->CheckValidTarget(pTarget) || OnAIEvent(35, 0, 0) != 2)
        && AI_Act(m_pTactics, 14, (DWORD)(DWORD_PTR)pTarget, 0) == 1)
    {
        m_dwDuration = 1;
    }
    return 0;
}

int CAIState_FLEE::Leave()
{
    m_pTactics->SetTarget(0, 0);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// HOMING

int CAIState_HOMING::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    AI::CTactics* pTactics = m_pTactics;
    // A home: the nest or a region of the home place (the original tests the WORD, its low byte
    // and then the high byte of a copy).
    if (!pTactics->m_pNest && !pTactics->m_HomePlace.wRegionID
        && !(BYTE)pTactics->m_HomePlace.wRegionID)
    {
        GOBJ_PLACE home = pTactics->m_HomePlace;
        if (!HIBYTE(home.wRegionID))
        {
            BSAssertFail();
            m_pTactics->ChangeState(AI_STATE_IDLE, 0, 0);
            return 0;
        }
    }
    DWORD dwNow = g_dwAITick;
    int nRandom = rand();
    m_pTactics->SetTimer(2, 500, abs(nRandom) % 491 + 10, dwNow, 0);
    m_dwDuration = AI_GetRandomDelay(GetStateID());
    m_pTactics->SetHomingPlace(&GObj_Place(m_pTactics->m_pOwner));
    pTactics = m_pTactics;
    m_dwHomingTime = (DWORD)(__int64)((double)pTactics->m_fHomeRange
                                      / pTactics->m_pOwner->m_fRunSpeed * 1000.0);
    pTactics->UpdateRunMode(0.0f);
    m_pTactics->m_nTurnSign = (rand() % 2 != 0) ? 1 : -1;
    m_pTactics->SetTarget(0, 0);
    return 0;
}

int CAIState_HOMING::Update()
{
    if (CAIState::Update() < 0)
    {
        OnAIEvent(37, 5, 0);
        return 0;
    }
    if ((IsHomingTimeOver() != 1 || AI_Act(m_pTactics, 4, 0, 0) != 2
         || OnAIEvent(34, 0, 0) != 2)
        && AI_Act(m_pTactics, 12, 0, 0) == 2)
    {
        OnAIEvent(36, 0, 0);
    }
    return 0;
}

bool CAIState_HOMING::IsHomingTimeOver()
{
    return g_dwAITick - m_dwStartTime > m_dwHomingTime;
}

// ---------------------------------------------------------------------------------------------
// MOVING

int CAIState_MOVING::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    GOBJ_PLACE dest = m_pTactics->m_Place16C;
    CGObjChar* pOwner = m_pTactics->m_pOwner;
    float afDir[3];
    Region_GetOffsetChecked(afDir, &dest.x, &GObj_Place(pOwner).x, &GObj_Place(pOwner).wRegionID,
                            &dest.wRegionID);
    float fSquare = afDir[1] * afDir[1] + afDir[0] * afDir[0] + afDir[2] * afDir[2];
    float fDist = (float)sqrt((double)fSquare);
    Vec3_Normalize(afDir);
    m_pTactics->MoveTo(afDir, fDist);
    return 0;
}

int CAIState_MOVING::Update()
{
    GOBJ_PLACE dest = m_pTactics->m_Place16C;
    if (m_pTactics->IsAhead(&dest))
        OnAIEvent(36, 0, 0);
    return 0;
}

int CAIState_FOLLOW::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    m_pTactics->SetTimer(0, 100, 0, g_dwAITick, 0);
    return 0;
}

int CAIState_FOLLOW::Update()
{
    if (m_pTactics->m_TimeManager.CheckTimer(0, g_dwAITick) > 0)
    {
        CGObjChar* pLeader = Game_FindObjectByID(m_pTactics->m_dw14C);
        if (pLeader && pLeader->GetLifeState() == 1
            && AI_Act(m_pTactics, 13, (DWORD)(DWORD_PTR)pLeader, 0))
        {
            OnAIEvent(36, 0, 0);
        }
    }
    return 0;
}

int CAIState_FOLLOW::OnCSNM28(DWORD dwParam1, DWORD dwParam2)
{
    if (m_pTactics->m_pOwner->IsMoving())
        return 0;
    m_pTactics->ChangeState(AI_STATE_PICKITEM, dwParam1, dwParam2);
    return 1;
}

int CAIState_WATCHOUT::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    m_Place = GObj_Place(m_pTactics->m_pOwner);
    return 0;
}

int CAIState_WATCHOUT::Update()
{
    if (AI_Act(m_pTactics, 4, 0, 0) == 2)
        OnAIEvent(34, 0, 0);
    return 0;
}

int CAIState_PATROL::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    AI::CTactics* pTactics = m_pTactics;
    m_byPlace = 1;
    m_aPlace[0] = GObj_Place(pTactics->m_pOwner);
    m_aPlace[1] = pTactics->m_Place16C;
    return 0;
}

int CAIState_PATROL::Update()
{
    if (AI_Act(m_pTactics, 15, (DWORD)(DWORD_PTR)&m_aPlace[m_byPlace], 0) == 2)
        m_byPlace = (BYTE)((m_byPlace + 1) % 2);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// PICKITEM

int CAIState_PICKITEM::Enter(DWORD dwParam1, DWORD dwParam2)
{
    CAIState::Enter(dwParam1, dwParam2);
    m_dwDuration = 0;
    if (m_pTactics->m_pOwner->IsPet() != 1)
        BSAssertFail();
    WORD wResult = m_pTactics->m_pOwner->CheckPickItem(dwParam1);
    if (wResult != 1)
    {
        SendPickResult(dwParam1, wResult);
        return -1;
    }
    m_dwItemID = dwParam1;
    m_pTactics->UpdateRunMode(0.0f);
    m_pTactics->m_pOwner->m_AutoNavigator.SetTarget(m_dwItemID, 2, 10);
    m_pTactics->SetTimer(8, 500, 0, g_dwAITick, 0);
    return 0;
}

int CAIState_PICKITEM::Update()
{
    if (CAIState::Update() < 0)
    {
        OnAIEvent(37, 0, 0);
        return 0;
    }
    if (!m_dwItemID && m_dwDuration)
        return 0;
    DWORD dwError = 1;
    CGObj* pItem = FindItem(m_dwItemID, (WORD*)&dwError);
    if (!pItem || (WORD)dwError != 1)
    {
        SendPickResult(m_dwItemID, (int)dwError);
        m_dwItemID = 0;
        if (OnAIEvent(37, 0, 0) == 2)
            return -1;
    }
    AI::CTactics* pTactics = m_pTactics;
    if (!(AI_GetDistance(pTactics->m_pOwner, pItem) <= 10.0f))
    {
        pTactics->m_pOwner->m_AutoNavigator.Update();
        return 0;
    }
    CMsg* pMsg = pTactics->AllocCmdMsg(0x7034);
    DWORD dwGameID = m_pTactics->m_pOwner->m_dwGameID;
    BYTE byCmd = 0x11;
    pMsg->WriteBytes(&byCmd, 1);
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&m_dwItemID, 4);
    m_pTactics->PushCmd(pMsg);
    m_dwItemID = 0;
    m_dwDuration = g_dwAITick - m_dwStartTime + 3000;
    return 0;
}

int CAIState_PICKITEM::Leave()
{
    if (m_pTactics->m_pOwner->IsMoving() == 1)
        m_pTactics->m_pOwner->m_AutoNavigator.Stop(TRUE);
    if (m_dwItemID)
        SendPickResult(m_dwItemID, 0x189C);
    m_dwItemID = 0;
    return 0;
}

int CAIState_PICKITEM::OnCSNM28(DWORD dwParam1, DWORD dwParam2)
{
    if (!m_dwDuration || m_dwItemID)
        return 0;
    m_pTactics->ChangeState(AI_STATE_PICKITEM, dwParam1, dwParam2);
    return 1;
}

CGObj* CAIState_PICKITEM::FindItem(DWORD dwItemID, WORD* pwError)
{
    CGObjChar* pObj = Game_FindObjectByID(dwItemID);
    if (!pObj || !pObj->IsItem())
    {
        *pwError = 3;
        return NULL;
    }
    if (((CGItem*)(CGObj*)pObj)->m_pOwner)
    {
        *pwError = 0x1812;
        return NULL;
    }
    return pObj;
}

void CAIState_PICKITEM::SendPickResult(DWORD dwItemID, int nError)
{
    if (!dwItemID)
        return;
    CGObjChar* pPC = static_cast<CGObjCOS*>(m_pTactics->m_pOwner)->m_pOwner;
    CMsg* pMsg = pPC->AllocMsgForPeer(0xB0C5);
    DWORD dwGameID = m_pTactics->m_pOwner->m_dwGameID;
    BYTE byResult = 2;
    BYTE byKind = 8;
    pMsg->WriteBytes(&byResult, 1);
    pMsg->WriteBytes(&byKind, 1);
    pMsg->WriteBytes(&nError, 2);
    pMsg->WriteBytes(&dwGameID, 4);
    pMsg->WriteBytes(&dwItemID, 4);
    pPC->SendMsgToPeer(pMsg);
}
