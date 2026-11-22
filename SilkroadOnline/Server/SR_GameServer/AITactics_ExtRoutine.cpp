#include "SR_GameServer/AITactics.h"

#include <math.h>
#include <stdlib.h>
#include <list>
#include <vector>

#include "BSLib/BSDebug.h"
#include "ServerCommon/RefDataObj.h"            // RefObjChar
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow
#include "SR_GameServer/GameAI.h"
#include "SR_GameServer/GameTime.h"
#include "SR_GameServer/GameExtern.h"              // GetSingleton_CGameAI
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameServerExtern.h"        // Game_FindObjectByID, Game_FindPCByJID
#include "SR_GameServer/GameWorldExtern.h"         // GObj_Place
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjPC.h"
#include "NavMesh_new/RegionManagerBody.h"

#include "SR_GameServer/GObjCOS_Pet.h"
#include <strsafe.h>
#include "BSNet/Msg.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/AINavDataManager.h"
#include "SR_GameServer/GObjMoverByDest.h"
#include "SR_GameServer/GObjMoverByCmd.h"              // MoveInfo_Write
#include "SR_GameServer/RefBlock.h"
#include "SR_GameServer/AITactics_ExtRoutine.h"
#include <windows.h>
#include "SR_GameServer/GameWorld.h"
#include "SR_GameServer/MsgBlockTerrain.h"
#include "SR_GameServer/AIStateManager.h"
#include "SR_GameServer/Game.h"
#include "SR_GameServer/GameEventArg.h"
#include "SR_GameServer/Region.h"

// AITacticsExtRoutine.cpp (the original AITactics_ExtRoutine.cpp): the actions of AI::CTactics
// (the member pointers +E8 that SetupActions and slots 18 .. 21 choose) and the slots that
// choose them.

// AITacticsHandler.cpp: the scan handlers of AI::CTactics (the member pointers +128 that
// ScanCells calls for every object of the cells around the owner). Every handler gets the
// flags of the object kinds, the result vector (entry 0 the object found), the object, the
// range (DWORD*) and the distance of the object found so far (DWORD*, whole units). The
// original handlers return nothing; the rewrite returns 0.

// AITacticsMove.cpp: the move, turn and warp commands of AI::CTactics and the checks of the
// places it moves to (the free steps, the home and the pursuit range).

// ---------------------------------------------------------------------------------------------
// CLineUpper_MK

// AITacticsTarget.cpp: the targets of AI::CTactics, its squad, the scans of the cells around
// the owner and the AI messages between the monsters.

// ---------------------------------------------------------------------------------------------
// AI::CSquad

// AITacticsState.cpp: the state, timer and skill helpers of AI::CTactics and the small AI
// helpers of the states.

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

// The navigation check of a move (slot 12 of 0xCC387C) with the flag of a player or COS
// owner; pnOut (2 before) is passed where the other callers pass 0.
inline DWORD AI_ResolveMoveOf(CGObjChar* pOwner, GOBJ_PLACE* pCur, GOBJ_PLACE* pNew, int* pnOut)
{
    int nPCorCOS = (pOwner->IsPC() || pOwner->IsCOS()) ? 1 : 0;
    return g_pRegionManager->ResolveMove(nPCorCOS, 1, pCur, pNew, pnOut, NULL);
}

// The length of the X / Z vector as the originals compute it ((y y + x x) + z z as a float,
// then sqrt).
inline float AI_LengthXZ(const float* pv)
{
    float fSquare = pv[1] * pv[1] + pv[0] * pv[0] + pv[2] * pv[2];
    return (float)sqrt((double)fSquare);
}

// The place the owner is moving to (m_Move as a place).
inline void AI_GetMoveDest(CGObjChar* pOwner, GOBJ_PLACE* pPlace)
{
    pPlace->dw00 = 0;
    pPlace->dw04 = 0;
    pPlace->wRegionID = pOwner->m_Move.wRegionID;
    pPlace->x = (float)pOwner->m_Move.x;
    pPlace->y = (float)pOwner->m_Move.y;
    pPlace->z = (float)pOwner->m_Move.z;
}

enum AI_MOVE_CHECK
{
    AI_MOVE_CHECK_NEAR_3D,      // the regions must be near; the offset with Y
    AI_MOVE_CHECK_NEAR_XZ,      // the regions must be near; the X / Z offset
    AI_MOVE_CHECK_XZ            // the X / Z offset only
};

// The end of the chase actions: straight along pvDir when the way is short (bShortCheck: 30
// or less), when the owner turns by 5 degrees or more or when its heading leaves the way by
// more than 100; nothing while it moves to a place more than 30 away; else along its heading.
int AI_FinishChase(AI::CTactics* pTactics, float* pvDir, float fLen, float fAngle,
                   const GOBJ_PLACE* pOwnerPlace, bool bShortCheck, AI_MOVE_CHECK eCheck)
{
    if ((bShortCheck && !(fLen > 30.0)) || !(5.0f > fAngle))
    {
        pTactics->MoveTo(pvDir, fLen);
        return 0;
    }
    CGObjChar* pOwner = pTactics->m_pOwner;
    float afHeading[3];
    afHeading[0] = pOwner->m_vDir[0] * fLen;
    afHeading[1] = pOwner->m_vDir[1] * fLen;
    afHeading[2] = pOwner->m_vDir[2] * fLen;
    float afWay[3];
    afWay[0] = pvDir[0] * fLen;
    afWay[1] = pvDir[1] * fLen;
    afWay[2] = fLen * pvDir[2];
    float afDiff[3];
    afDiff[0] = afHeading[0] - afWay[0];
    afDiff[1] = afHeading[1] - afWay[1];
    afDiff[2] = afHeading[2] - afWay[2];
    float fDiff = eCheck == AI_MOVE_CHECK_XZ ? AI_LengthXZ(afDiff) : Vec3_Length(afDiff);
    if (fDiff > 100.0)
    {
        pTactics->MoveTo(pvDir, fLen);
        return 0;
    }
    if (pOwner->IsMoving() == 1)
    {
        GOBJ_PLACE dest;
        AI_GetMoveDest(pOwner, &dest);
        if (eCheck == AI_MOVE_CHECK_XZ
            || Region_IsNear(&pOwnerPlace->wRegionID, &dest.wRegionID) == 1)
        {
            float afOffset[3];
            if (eCheck == AI_MOVE_CHECK_NEAR_3D)
                Region_GetOffset(afOffset, &dest.x, &pOwnerPlace->x, &pOwnerPlace->wRegionID,
                                 &dest.wRegionID);
            else
                Region_GetOffsetXZ(afOffset, &pOwnerPlace->x, &dest.x, &pOwnerPlace->wRegionID,
                                   &dest.wRegionID);
            if (Vec3_Length(afOffset) > 30.0)
                return 0;
        }
    }
    float afDir[3];
    afDir[0] = pOwner->m_vDir[0];
    afDir[1] = pOwner->m_vDir[1];
    afDir[2] = pOwner->m_vDir[2];
    pTactics->MoveTo(afDir, fLen);
    return 0;
}

// sub_548BE0 / sub_549040 (action 11): the chase of the target to the squad place. 2 when the
// owner cannot run, 1 when the place is not near; a place within 30 that the navigation
// refuses gives up the squad slot. bDetour: a standing owner walks around obstacles.
int AI_ChaseToSquadPlace(AI::CTactics* pTactics, CGObjChar* pTarget, bool bDetour)
{
    if (!(0.0f < pTactics->m_pOwner->m_fRunSpeed))
        return 2;
    if (pTactics->m_TimeManager.CheckTimer(3, g_dwAITick) <= 0)
        return 0;
    pTactics->m_pSquad->ChangePlace(pTactics);
    GOBJ_PLACE ownerPlace = GObj_Place(pTactics->m_pOwner);
    GOBJ_PLACE dest;
    dest.dw00 = 0;
    dest.dw04 = 0;
    dest.wRegionID = 0;
    dest.x = 0.0f;
    dest.y = 0.0f;
    dest.z = 0.0f;
    AI_GetSquadPlace((int)pTactics->m_dwSquadSlot, pTactics, &dest, pTarget);
    if (!Region_IsNear(&ownerPlace.wRegionID, &dest.wRegionID))
        return 1;
    float afDir[3];
    Region_GetOffset(afDir, &dest.x, &ownerPlace.x, &ownerPlace.wRegionID, &dest.wRegionID);
    float fLen;
    if (pTarget->IsMoving() == 1)
    {
        // A moving target: the place lies the target's distance along the way.
        fLen = AI_GetDistance(pTactics->m_pOwner, pTarget);
        Vec3_Normalize(afDir);
        dest.wRegionID = ownerPlace.wRegionID;
        float afStep[3];
        afStep[0] = afDir[0] * fLen;
        afStep[1] = afDir[1] * fLen;
        afStep[2] = fLen * afDir[2];
        dest.x = ownerPlace.x + afStep[0];
        dest.y = ownerPlace.y + afStep[1];
        dest.z = ownerPlace.z + afStep[2];
        Region_Normalize(&dest.x, &dest.wRegionID);
        if (!Region_IsNear(&ownerPlace.wRegionID, &dest.wRegionID))
            return 1;
    }
    else
    {
        fLen = Vec3_Length(afDir);
        Vec3_Normalize(afDir);
    }
    if (pTactics->m_dwSquadSlot != 0xFFFFFFFF && fLen < 30.0)
    {
        DWORD dwResult = AI_ResolveMoveOf(pTactics->m_pOwner, &ownerPlace, &dest, NULL);
        if ((dwResult & 0x10000000) || (dwResult & 1))
        {
            pTactics->m_pSquad->ReleasePlace(pTactics->m_dwSquadSlot, pTactics);
            pTactics->m_dwSquadSlot = 0xFFFFFFFF;
        }
    }
    if (bDetour && !pTactics->m_pOwner->IsMoving())
        pTactics->CheckDetour(afDir, &ownerPlace, &fLen);
    pTactics->m_pSkill->Slot09(1);
    float fAngle = (float)(Vec3_Angle(pTactics->m_pOwner->m_vDir, afDir) * 57.29578018188477);
    return AI_FinishChase(pTactics, afDir, fLen, fAngle, &ownerPlace, true,
                          AI_MOVE_CHECK_NEAR_3D);
}

// ---------------------------------------------------------------------------------------------
// Action 14: flee (dwParam1 the target)


// sub_5460D0 (tactics in ebx; owner place, target place, out direction, out distance
// pushed): the way away from the target, pulled towards the leader +14C (or the nest, half of
// it within the home radius); a random way when it is 0 on X and Z. The distance is 3 times
// the reference run speed + 5. FALSE when the regions are not near or the target is more than
// 2.5 home ranges away.
bool AI_GetFleeWay(AI::CTactics* pTactics, const GOBJ_PLACE* pOwnerPlace,
                   const GOBJ_PLACE* pTargetPlace, float* pvDir, float* pfDist)
{
    if (!Region_IsNear(&pOwnerPlace->wRegionID, &pTargetPlace->wRegionID))
        return false;
    float afAway[3];
    Region_GetOffsetXZ(afAway, &pTargetPlace->x, &pOwnerPlace->x, &pTargetPlace->wRegionID,
                       &pOwnerPlace->wRegionID);
    float fDist = AI_LengthXZ(afAway);
    float afPull[3];
    afPull[0] = 0.0f;
    afPull[1] = 0.0f;
    afPull[2] = 0.0f;
    if (pTactics->m_dw14C)
    {
        CGObjChar* pLeader =
            pTactics->CheckValidTarget(Game_FindObjectByID(pTactics->m_dw14C));
        if (pLeader)
            Region_GetOffsetXZ(afPull, &pOwnerPlace->x, &GObj_Place(pLeader).x,
                               &pOwnerPlace->wRegionID, &GObj_Place(pLeader).wRegionID);
    }
    else if (pTactics->m_pNest)
    {
        GOBJ_PLACE nest = pTactics->m_pNest->m_Place;
        Region_GetOffsetXZ(afPull, &pOwnerPlace->x, &nest.x, &pOwnerPlace->wRegionID,
                           &nest.wRegionID);
        if (pTactics->IsInHomeRadius(pOwnerPlace) == 1)
        {
            afPull[0] = (float)(afPull[0] * 0.5);
            afPull[1] = (float)(afPull[1] * 0.5);
            afPull[2] = (float)(0.5 * afPull[2]);
        }
    }
    pvDir[0] = afPull[0] + afAway[0];
    pvDir[1] = afPull[1] + afAway[1];
    pvDir[2] = afPull[2] + afAway[2];
    if (!(0.000001f < (float)fabs(pvDir[0])) && !(0.000001f < (float)fabs(pvDir[2])))
    {
        pvDir[0] = (float)rand();
        pvDir[2] = (float)rand();
    }
    Vec3_Normalize(pvDir);
    *pfDist = (float)((double)(3 * (int)GObjChar_GetRefRunSpeed(pTactics->m_pOwner)) + 5.0);
    return !(pTactics->m_fHomeRange * 2.5 < fDist);
}

}  // namespace

bool AI_IsObjKind(CGObj* pObj, BYTE byMask);

namespace
{

typedef std::vector<DWORD> AIFoundVector;

// The object and its distance (truncated) become the result.
inline void AI_SetFound(AIFoundVector* pvecFound, DWORD* pdwBest, CGObj* pObj, float fDist)
{
    *pdwBest = (DWORD)(__int64)fDist;
    pvecFound->at(0) = (DWORD)(DWORD_PTR)pObj;
}

// FALSE when the object is beyond the range.
inline bool AI_IsInRange(const DWORD* pdwRange, float fDist)
{
    return !((double)*pdwRange < (double)fDist);
}

// The nearest one wins; no distance yet (0) lets any object win.
inline void AI_TakeNearest(AIFoundVector* pvecFound, DWORD* pdwBest, CGObj* pObj, float fDist)
{
    if (!pvecFound->at(0))
    {
        AI_SetFound(pvecFound, pdwBest, pObj, fDist);
        return;
    }
    if (*pdwBest && !((double)*pdwBest > (double)fDist))
        return;
    AI_SetFound(pvecFound, pdwBest, pObj, fDist);
}

// The nearest one wins (strictly nearer than the distance so far).
inline void AI_TakeNearer(AIFoundVector* pvecFound, DWORD* pdwBest, CGObj* pObj, float fDist)
{
    if (!pvecFound->at(0))
    {
        AI_SetFound(pvecFound, pdwBest, pObj, fDist);
        return;
    }
    if (!((double)fDist < (double)*pdwBest))
        return;
    AI_SetFound(pvecFound, pdwBest, pObj, fDist);
}

typedef int (CGObjChar::*PFN_SIDEJOB)();

// Handlers 3 / 4: an object of the side job is taken over one without it; otherwise the
// nearer one of the same kind.
inline void AI_TakeBySideJob(AIFoundVector* pvecFound, DWORD* pdwBest, CGObjChar* pObj,
                             float fDist, PFN_SIDEJOB pfnSideJob)
{
    CGObjChar* pCur = (CGObjChar*)(DWORD_PTR)pvecFound->at(0);
    if (!pCur)
    {
        AI_SetFound(pvecFound, pdwBest, pObj, fDist);
        return;
    }
    int nNew = (pObj->*pfnSideJob)();
    int nCur = (pCur->*pfnSideJob)();
    if (nNew == 0)
    {
        if (nCur == 1 || nCur != 0)
            return;
        if (!((double)fDist < (double)*pdwBest))
            return;
        AI_SetFound(pvecFound, pdwBest, pObj, fDist);
    }
    else if (nNew == 1)
    {
        if (nCur == 0)
        {
            AI_SetFound(pvecFound, pdwBest, pObj, fDist);
            return;
        }
        if (nCur != 1 || !((double)fDist < (double)*pdwBest))
            return;
        AI_SetFound(pvecFound, pdwBest, pObj, fDist);
    }
}

// The navigation check of a move from pCur to pNew (slot 12 of 0xCC387C) with the flag of a
// player or COS owner, as the callers compute it.
inline DWORD AI_ResolveMove(CGObjChar* pOwner, const GOBJ_PLACE* pCur, GOBJ_PLACE* pNew)
{
    int nPCorCOS = (pOwner->IsPC() || pOwner->IsCOS()) ? 1 : 0;
    return g_pRegionManager->ResolveMove(nPCorCOS, 1, (GOBJ_PLACE*)pCur, pNew, 0,
                                         NULL);
}

inline bool AI_IsBlocked(DWORD dwResult)
{
    return (dwResult & 0x10000000) || (dwResult & 1);
}

inline void AITarget_Clear(AI::AI_TARGET* pTarget)
{
    pTarget->bSet = 0;
    pTarget->dwTime = 0;
    pTarget->dw04 = 0;
    pTarget->dwAggro = 0;
    pTarget->b0C = 0;
}

}  // namespace

void CLineUpper_MK::Reset()
{
    m_nCount = 0;
    m_vecHeap.erase(m_vecHeap.begin(), m_vecHeap.end());
    ENTRY entry;
    entry.fKey = 0.0f;
    entry.dwValue = 0;
    m_vecHeap.push_back(entry);
}

BOOL CLineUpper_MK::Push(DWORD dwValue, float fKey)
{
    DWORD dwIndex = (DWORD)m_nCount + 1;
    if (m_vecHeap.size() > dwIndex)
    {
        ENTRY& entry = m_vecHeap.at(dwIndex);
        entry.fKey = fKey;
        entry.dwValue = dwValue;
        ++m_nCount;
        return TRUE;
    }
    ENTRY entry;
    entry.fKey = fKey;
    entry.dwValue = dwValue;
    m_vecHeap.push_back(entry);
    ++m_nCount;
    return TRUE;
}

void CLineUpper_MK::SiftUp(DWORD dwIndex)
{
    while (dwIndex != 1)
    {
        DWORD dwParent = dwIndex >> 1;
        if (m_vecHeap.at(dwParent).fKey < m_vecHeap.at(dwIndex).fKey)
            return;
        ENTRY entry = m_vecHeap.at(dwParent);
        m_vecHeap.at(dwParent) = m_vecHeap.at(dwIndex);
        m_vecHeap.at(dwIndex) = entry;
        dwIndex = dwParent;
    }
}

DWORD CLineUpper_MK::Pop()
{
    DWORD dwCount = (DWORD)m_nCount;
    if (!dwCount)
        return 0;
    DWORD dwResult = m_vecHeap.at(1).dwValue;
    m_nCount = (int)(dwCount - 1);
    ENTRY last = m_vecHeap.at(dwCount);
    m_vecHeap.at(1) = last;

    DWORD i = 1;
    for (;;)
    {
        DWORD dwOld = i;
        DWORD dwLeft = 2 * i;
        if (dwLeft + 1 > (DWORD)m_nCount)
        {
            if (dwLeft > (DWORD)m_nCount)
                return dwResult;
            if (m_vecHeap.at(dwLeft).fKey > m_vecHeap.at(i).fKey)
                return dwResult;
            i = dwLeft;
        }
        else
        {
            // Ties go to the children: left first, then right.
            if (m_vecHeap.at(dwLeft).fKey <= m_vecHeap.at(i).fKey)
                i = dwLeft;
            if (m_vecHeap.at(dwLeft + 1).fKey <= m_vecHeap.at(i).fKey)
                i = dwLeft + 1;
        }
        if (dwOld == i)
            break;
        ENTRY entry = m_vecHeap.at(dwOld);
        m_vecHeap.at(dwOld) = m_vecHeap.at(i);
        m_vecHeap.at(i) = entry;
    }
    return dwResult;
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

AI::CSquad* AI::CSquad::ReleasePlace(DWORD dwPlace, CTactics* pTactics)
{
    if (dwPlace <= 7 && m_apPlace[dwPlace] == pTactics)
    {
        m_apPlace[dwPlace] = NULL;
        --m_nPlaceCount;
    }
    return this;
}

int AI::CSquad::ChangePlace(CTactics* pTactics)
{
    DWORD dwPlace = pTactics->m_dwSquadSlot;
    if (dwPlace == 0xFFFFFFFF && m_mapMember.size() >= 8)
        return -1;
    if (dwPlace <= 7 && m_apPlace[dwPlace] == pTactics)
    {
        m_apPlace[dwPlace] = NULL;
        --m_nPlaceCount;
    }
    TakePlace(pTactics);
    return 0;
}

float Vec3_Angle(const float* pA, const float* pB)
{
    float fDot = pA[0] * pB[0] + pA[1] * pB[1] + pA[2] * pB[2];
    float fSquareB = pB[1] * pB[1] + pB[0] * pB[0] + pB[2] * pB[2];
    float fLengthB = (float)sqrt((double)fSquareB);
    float fSquareA = pA[1] * pA[1] + pA[0] * pA[0] + pA[2] * pA[2];
    float fLengthA = (float)sqrt((double)fSquareA);
    float fLengths = fLengthA * fLengthB;
    float fCos = fDot / fLengths;
    if (fCos < -1.0f)
        return (float)acos(-1.0);
    // Not below 1 (a zero vector's NaN included): 0.
    if (!(fCos < 1.0f))
        return (float)acos(1.0);
    return (float)acos((double)fCos);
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

BYTE AI::CTactics::GetWanderDirection(float* pvDir, float* pfDist)
{
    CGObjChar* pOwner = m_pOwner;
    if (pOwner->m_fRunSpeed <= 0.000001 || !GObj_Place(pOwner).dw00)
        return 0;
    GOBJ_PLACE place = GObj_Place(pOwner);

    int nSign = rand() % 2;
    int nDistance = rand() % 40;
    *pfDist = (float)((double)((nSign != 0 ? 1 : -1) * nDistance) + 85.0);
    // BUG(GS-971): the Z component of the owner's direction (+2C) is taken as its angle.
    float fBase = m_pOwner->m_vDir[2];
    int nDegree = abs(rand()) % 91 + 45;
    int nTurn = (rand() % 2 != 0) ? 1 : -1;
    float fTurn = (float)((double)(nDegree * nTurn) * (double)0.017453292f);
    const float* pvOwnerDir = m_pOwner->m_vDir;
    float fAngle = fBase + fTurn;
    float fCos = (float)cos(fAngle);
    float fSin = (float)sin(fAngle);
    pvDir[0] = pvOwnerDir[0] + fCos;
    pvDir[1] = (float)(pvOwnerDir[1] + 0.0);
    pvDir[2] = pvOwnerDir[2] + fSin;
    Vec3_Normalize(pvDir);
    if (m_dw14C)
    {
        CGObjChar* pLeader = Game_FindObjectByID(m_dw14C);
        if (pLeader)
        {
            // Towards the leader.
            float afOffset[3];
            Region_GetOffsetXZ(afOffset, &place.x, &GObj_Place(pLeader).x, &place.wRegionID,
                               &GObj_Place(pLeader).wRegionID);
            Vec3_Normalize(afOffset);
            pvDir[0] = pvDir[0] + afOffset[0];
            pvDir[1] = pvDir[1] + afOffset[1];
            pvDir[2] = pvDir[2] + afOffset[2];
        }
    }
    Vec3_Normalize(pvDir);

    GOBJ_PLACE dest;
    dest.wRegionID = place.wRegionID;
    dest.dw00 = 0;
    dest.dw04 = 0;
    float fX = pvDir[0] * 30.0f;
    float fY = pvDir[1] * 30.0f;
    float fZ = 30.0f * pvDir[2];
    dest.x = fX + place.x;
    dest.y = place.y + fY;
    dest.z = place.z + fZ;
    Region_Normalize(&dest.x, &dest.wRegionID);
    if (AI_IsBlocked(AI_ResolveMove(m_pOwner, &place, &dest)))
    {
        pvDir[0] = (float)(pvDir[0] * -1.0);
        pvDir[1] = (float)(pvDir[1] * -1.0);
        pvDir[2] = (float)(-1.0 * pvDir[2]);
    }
    return 1;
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

DWORD AI::CTactics::SetHomingPlace(const GOBJ_PLACE* pPlace)
{
    CNest* pNest = m_pNest;
    const GOBJ_PLACE* pHome = pNest ? &pNest->m_Place : &m_HomePlace;
    GOBJ_PLACE home = *pHome;
    WORD wPlaceRegion = pPlace->wRegionID;
    float afPlace[3];
    afPlace[0] = pPlace->x;
    afPlace[1] = pPlace->y;
    afPlace[2] = pPlace->z;
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &home.x, afPlace, &home.wRegionID, &wPlaceRegion);
    Vec3_Normalize(afOffset);
    float fRadius;
    if (pNest)
        fRadius = (float)(double)(int)pNest->m_pRef->Radius;
    else
        fRadius = m_fHomeRadius;
    int nRandom = rand() % (1 - (int)(fRadius / -3.0));
    // The original copies the region as a DWORD whose high WORD is the stack's.
    m_Place16C = home;
    float fStep = (float)((double)nRandom + (double)(float)(fRadius / 3.0));
    if (!m_pOwner->IsSiegeObjectType4())
    {
        float fX = afOffset[0] * fStep;
        float fY = afOffset[1] * fStep;
        float fZ = fStep * afOffset[2];
        m_Place16C.x = m_Place16C.x + fX;
        m_Place16C.y = m_Place16C.y + fY;
        m_Place16C.z = fZ + m_Place16C.z;
    }
    Region_Normalize(&m_Place16C.x, &m_Place16C.wRegionID);
    return AI_ResolveMove(m_pOwner, &home, &m_Place16C);
}

bool AI::CTactics::IsInPursuitRange(float fDist)
{
    float fRange = (float)(int)m_pRef->dw7C;
    if (!m_pRef->b79 || m_pRef->b79 == 2)
        return true;
    if (fRange == 0.0f)
        return true;
    if (!m_pNest)
        return fDist < fRange;
    GOBJ_PLACE home = m_HomePlace;
    const GOBJ_PLACE& owner = GObj_Place(m_pOwner);
    if (!Region_IsNear(&owner.wRegionID, &home.wRegionID))
        return false;
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &owner.x, &home.x, &owner.wRegionID, &home.wRegionID);
    float fHomeDist = Vec3_Length(afOffset);
    float fLimit = (float)(m_fHomeRadius * 1.5);
    float fOver = fHomeDist - fLimit;
    if (fOver > 0.0f)
        fRange = fRange - fOver;
    return !(fRange < fDist);
}

bool AI::CTactics::IsInHomeRadius(const GOBJ_PLACE* pPlace)
{
    GOBJ_PLACE home;
    float fRadius;
    bool bNest = false;
    if (!m_pOwner->IsSiegeObjectType1() && !m_pOwner->IsSiegeObjectType4())
    {
        if (m_pNest)
        {
            home = m_pNest->m_Place;
            fRadius = (float)(double)(int)m_pNest->m_pRef->Radius;
            bNest = true;
        }
        else if ((int)m_pRef->dw84 <= 0)
        {
            return true;
        }
    }
    if (!bNest)
    {
        fRadius = m_fHomeRadius;
        home = m_HomePlace;
    }
    float fLimit;
    BYTE byKind = m_pRef->b80;
    if (byKind == 0)
        fLimit = fRadius;
    else if (byKind == 1)
        fLimit = (float)(fRadius * 1.5);
    else
        return true;
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &pPlace->x, &home.x, &pPlace->wRegionID, &home.wRegionID);
    float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0]
                  + afOffset[2] * afOffset[2];
    return (float)sqrt((double)fSquare) < fLimit;
}

// sub_546330 (handler 0): the nearest object of the kinds (its distance measured again when it
// is the first one).
int AI::CTactics::Handler_546330(DWORD dwFlags, DWORD dwFound, DWORD dwObj, DWORD dwRange,
                                 DWORD dwBest)
{
    AIFoundVector* pvecFound = (AIFoundVector*)(DWORD_PTR)dwFound;
    CGObjChar* pObj = (CGObjChar*)(DWORD_PTR)dwObj;
    DWORD* pdwBest = (DWORD*)(DWORD_PTR)dwBest;
    if (!AI_IsObjKind(pObj, (BYTE)dwFlags))
        return 0;
    CGObjChar* pOwner = m_pOwner;
    float fDist = AI_GetDistance(pOwner, pObj);
    if (!AI_IsInRange((const DWORD*)(DWORD_PTR)dwRange, fDist))
        return 0;
    if (!pvecFound->at(0))
    {
        AI_SetFound(pvecFound, pdwBest, pObj, AI_GetDistance(pOwner, pObj));
        return 0;
    }
    if (*pdwBest && !((double)*pdwBest > (double)fDist))
        return 0;
    AI_SetFound(pvecFound, pdwBest, pObj, fDist);
    return 0;
}

// sub_546460 (handler 1): every object of the kinds within the range.
int AI::CTactics::Handler_546460(DWORD dwFlags, DWORD dwFound, DWORD dwObj, DWORD dwRange,
                                 DWORD dwBest)
{
    AIFoundVector* pvecFound = (AIFoundVector*)(DWORD_PTR)dwFound;
    CGObjChar* pObj = (CGObjChar*)(DWORD_PTR)dwObj;
    if (!AI_IsObjKind(pObj, (BYTE)dwFlags))
        return 0;
    float fDist = AI_GetDistance(m_pOwner, pObj);
    if (!AI_IsInRange((const DWORD*)(DWORD_PTR)dwRange, fDist))
        return 0;
    if (pvecFound->at(0))
        pvecFound->push_back(dwObj);
    else
        pvecFound->at(0) = dwObj;
    return 0;
}

// sub_5464E0 (handler 2): the nearest enemy; for a player the nearer of the player and its
// COS the owner is hostile to (assert on a COS or an item).
int AI::CTactics::Handler_5464E0(DWORD dwFlags, DWORD dwFound, DWORD dwObj, DWORD dwRange,
                                 DWORD dwBest)
{
    AIFoundVector* pvecFound = (AIFoundVector*)(DWORD_PTR)dwFound;
    CGObjChar* pObj = (CGObjChar*)(DWORD_PTR)dwObj;
    DWORD* pdwBest = (DWORD*)(DWORD_PTR)dwBest;
    if (!AI_IsObjKind(pObj, (BYTE)dwFlags))
        return 0;
    if (pObj->IsCOS() || pObj->IsItem())
        BSAssertFail();
    float fBest = AI_GetDistance(m_pOwner, pObj);
    CGObjChar* pFound = pObj;
    if (pObj->IsPC() == 1)
    {
        std::vector<CGObjCOS*> vecCOS;
        int nCount = CGObjPC_COSManager::CollectCOS(
            &vecCOS, &static_cast<CGObjPC*>(pObj)->m_COSManager);
        CGObjChar* pBest = CheckValidTarget(pObj);
        if (pBest && !m_pOwner->IsEnemy((int)(DWORD_PTR)pBest, 1))
            pBest = NULL;
        if (nCount > 0)
        {
            for (int i = 0; i < nCount; ++i)
            {
                CGObjChar* pCOS = CheckValidTarget(vecCOS.at(i));
                if (!pCOS)
                    continue;
                float fCur = 1000000.0f;
                float fCOS = 1000000.0f;
                if (!m_pOwner->IsEnemy((int)(DWORD_PTR)pCOS, 1))
                    pCOS = NULL;
                if (pBest)
                    fCur = fBest;
                if (pCOS)
                    fCOS = AI_GetDistance(m_pOwner, pCOS);
                if (fCur > fCOS)
                {
                    fBest = fCOS;
                    pBest = pCOS;
                }
            }
        }
        pFound = pBest;
    }
    if (!AI_IsInRange((const DWORD*)(DWORD_PTR)dwRange, fBest))
        return 0;
    AI_TakeNearest(pvecFound, pdwBest, pFound, fBest);
    return 0;
}

// sub_546790 (handler 3, tactics flag 4): the nearest hostile character, traders first (no
// player or COS owner in job state 2 or 4; assert on a monster or an item).
int AI::CTactics::Handler_546790(DWORD dwFlags, DWORD dwFound, DWORD dwObj, DWORD dwRange,
                                 DWORD dwBest)
{
    AIFoundVector* pvecFound = (AIFoundVector*)(DWORD_PTR)dwFound;
    CGObjChar* pObj = (CGObjChar*)(DWORD_PTR)dwObj;
    DWORD* pdwBest = (DWORD*)(DWORD_PTR)dwBest;
    if (!AI_IsObjKind(pObj, (BYTE)dwFlags))
        return 0;
    if (pObj->IsMonster() || pObj->IsItem())
        BSAssertFail();
    if (!m_pOwner->IsEnemy((int)(DWORD_PTR)pObj, 1))
        return 0;
    if (pObj->IsPC())
    {
        if (pObj->GetJobState() == 4 || pObj->GetJobState() == 2)
            return 0;
    }
    else if (pObj->IsCOS())
    {
        CGObjChar* pMaster = static_cast<CGObjCOS*>(pObj)->m_pOwner;
        if (!pMaster || pMaster->GetJobState() == 4 || pMaster->GetJobState() == 2)
            return 0;
    }
    float fDist = AI_GetDistance(m_pOwner, pObj);
    if (!AI_IsInRange((const DWORD*)(DWORD_PTR)dwRange, fDist))
        return 0;
    AI_TakeBySideJob(pvecFound, pdwBest, pObj, fDist, &CGObjChar::IsTraderSideJob);
    return 0;
}

// sub_546A30 (handler 4, tactics flag 0x80): the nearest hostile character, thieves first
// (players and COS owners only in job state 2; assert on a monster or an item).
int AI::CTactics::Handler_546A30(DWORD dwFlags, DWORD dwFound, DWORD dwObj, DWORD dwRange,
                                 DWORD dwBest)
{
    AIFoundVector* pvecFound = (AIFoundVector*)(DWORD_PTR)dwFound;
    CGObjChar* pObj = (CGObjChar*)(DWORD_PTR)dwObj;
    DWORD* pdwBest = (DWORD*)(DWORD_PTR)dwBest;
    if (!AI_IsObjKind(pObj, (BYTE)dwFlags))
        return 0;
    if (pObj->IsMonster() || pObj->IsItem())
        BSAssertFail();
    if (!m_pOwner->IsEnemy((int)(DWORD_PTR)pObj, 1))
        return 0;
    if (pObj->IsPC())
    {
        if (pObj->GetJobState() != 2)
            return 0;
    }
    else if (pObj->IsCOS())
    {
        CGObjChar* pMaster = static_cast<CGObjCOS*>(pObj)->m_pOwner;
        if (!pMaster || pMaster->GetJobState() != 2)
            return 0;
    }
    float fDist = AI_GetDistance(m_pOwner, pObj);
    if (!AI_IsInRange((const DWORD*)(DWORD_PTR)dwRange, fDist))
        return 0;
    AI_TakeBySideJob(pvecFound, pdwBest, pObj, fDist, &CGObjChar::IsThiefSideJob);
    return 0;
}

// sub_547070 (handler 5, a siege object owner): the nearest hostile object.
int AI::CTactics::Handler_547070(DWORD dwFlags, DWORD dwFound, DWORD dwObj, DWORD dwRange,
                                 DWORD dwBest)
{
    AIFoundVector* pvecFound = (AIFoundVector*)(DWORD_PTR)dwFound;
    CGObjChar* pObj = (CGObjChar*)(DWORD_PTR)dwObj;
    DWORD* pdwBest = (DWORD*)(DWORD_PTR)dwBest;
    if (m_pOwner->IsSiegeObject() != 1)
        BSAssertFail();
    if (!AI_IsObjKind(pObj, (BYTE)dwFlags))
        return 0;
    if (!m_pOwner->IsEnemy((int)(DWORD_PTR)pObj, 1))
        return 0;
    float fDist = AI_GetDistance(m_pOwner, pObj);
    if (!AI_IsInRange((const DWORD*)(DWORD_PTR)dwRange, fDist))
        return 0;
    AI_TakeNearest(pvecFound, pdwBest, pObj, fDist);
    return 0;
}

// sub_546CA0 (handler 6, a mercenary owner): the nearest valid enemy that the master's world
// controller accepts (a player, or the owner of a COS that is not a mercenary in state 9).
int AI::CTactics::Handler_546CA0(DWORD dwFlags, DWORD dwFound, DWORD dwObj, DWORD dwRange,
                                 DWORD dwBest)
{
    AIFoundVector* pvecFound = (AIFoundVector*)(DWORD_PTR)dwFound;
    CGObjChar* pObj = (CGObjChar*)(DWORD_PTR)dwObj;
    DWORD* pdwBest = (DWORD*)(DWORD_PTR)dwBest;
    if (m_pOwner->IsMercenary() != 1)
        BSAssertFail();
    if (!AI_IsObjKind(pObj, (BYTE)dwFlags))
        return 0;
    CGObjChar* pTarget = CheckValidTarget(pObj);
    if (!pTarget || !m_pOwner->IsEnemy((int)(DWORD_PTR)pTarget, 1))
        return 0;
    CGObjPC* pMaster = (CGObjPC*)static_cast<CGObjCOS*>(m_pOwner)->m_pOwner;
    if (!pMaster)
        return 0;
    CGObjChar* pChecked = NULL;
    if (pTarget->IsPC() == 1)
    {
        pChecked = pTarget;
    }
    else if (pTarget->IsCOS() == 1)
    {
        if (pTarget->IsMercenary() == 1 && CmdSource_GetKind(pTarget->m_pCmdSource) == 9)
            return 0;
        pChecked = static_cast<CGObjCOS*>(pTarget)->m_pOwner;
        if (!pChecked)
            return 0;
    }
    if (pChecked && !GObjPC_CallController8(pMaster, (int)(DWORD_PTR)pChecked))
        return 0;
    float fDist = AI_GetDistance(m_pOwner, pTarget);
    if (!AI_IsInRange((const DWORD*)(DWORD_PTR)dwRange, fDist))
        return 0;
    AI_TakeNearer(pvecFound, pdwBest, pTarget, fDist);
    return 0;
}

// sub_546E60 (handler 7, a COS of TypeID 1-2-3-8 that is asserted to be 2-1-2-3-8): as handler
// 6 (a COS of TypeID 1-2-3-8 instead of a mercenary), and only the last attacker of the master.
int AI::CTactics::Handler_546E60(DWORD dwFlags, DWORD dwFound, DWORD dwObj, DWORD dwRange,
                                 DWORD dwBest)
{
    AIFoundVector* pvecFound = (AIFoundVector*)(DWORD_PTR)dwFound;
    CGObjChar* pObj = (CGObjChar*)(DWORD_PTR)dwObj;
    DWORD* pdwBest = (DWORD*)(DWORD_PTR)dwBest;
    WORD wTypeID;
    WORD wOwnerType = *m_pOwner->GetTID(&wTypeID);
    if (!(wOwnerType & 2) || (wOwnerType & 0x1C) != 4 || (wOwnerType & 0x60) != 0x40
        || (wOwnerType & 0x780) != 0x180 || (wOwnerType & 0xF800) != 0x4000)
    {
        BSAssertFail();
    }
    if (!AI_IsObjKind(pObj, (BYTE)dwFlags))
        return 0;
    CGObjChar* pTarget = CheckValidTarget(pObj);
    if (!pTarget || !m_pOwner->IsEnemy((int)(DWORD_PTR)pTarget, 1))
        return 0;
    CGObjPC* pMaster = (CGObjPC*)static_cast<CGObjCOS*>(m_pOwner)->m_pOwner;
    if (!pMaster)
        return 0;
    CGObjChar* pChecked = NULL;
    if (pTarget->IsPC() == 1)
    {
        pChecked = pTarget;
    }
    else if (pTarget->IsCOS() == 1)
    {
        WORD wTargetType;
        if (TypeID_Is1_2_3_8(pTarget->GetTID(&wTargetType)) == 1
            && CmdSource_GetKind(pTarget->m_pCmdSource) == 9)
        {
            return 0;
        }
        pChecked = static_cast<CGObjCOS*>(pTarget)->m_pOwner;
        if (!pChecked)
            return 0;
    }
    if (pChecked && !GObjPC_CallController8(pMaster, (int)(DWORD_PTR)pChecked))
        return 0;
    if (pMaster->m_dwLastAttackerID != pTarget->m_dwGameID)
        return 0;
    float fDist = AI_GetDistance(m_pOwner, pTarget);
    if (!AI_IsInRange((const DWORD*)(DWORD_PTR)dwRange, fDist))
        return 0;
    AI_TakeNearer(pvecFound, pdwBest, pTarget, fDist);
    return 0;
}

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
    UpdateRunMode(0.0f);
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

// ---------------------------------------------------------------------------------------------
// Action 11: the chase (dwParam1 the target)

int AI::CTactics::Act_548BE0(DWORD dwParam1, DWORD dwParam2)
{
    return AI_ChaseToSquadPlace(this, (CGObjChar*)(DWORD_PTR)dwParam1, true);
}

// A pet (slot 18): the same without the detour.
int AI::CTactics::Act_549040(DWORD dwParam1, DWORD dwParam2)
{
    return AI_ChaseToSquadPlace(this, (CGObjChar*)(DWORD_PTR)dwParam1, false);
}

// Tactics flags 4 / 0x80: straight to the squad place in the same world; elsewhere through
// the dungeon portals when the navigation reports a collision.
int AI::CTactics::Act_549460(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    if (!(0.0f < m_pOwner->m_fRunSpeed))
        return 2;
    if (m_TimeManager.CheckTimer(3, g_dwAITick) <= 0)
        return 0;
    m_pSquad->ChangePlace(this);
    GOBJ_PLACE ownerPlace = GObj_Place(m_pOwner);
    GOBJ_PLACE dest = GObj_Place(pTarget);
    AI_GetSquadPlace((int)m_dwSquadSlot, this, &dest, pTarget);
    if (!Region_IsNear(&ownerPlace.wRegionID, &dest.wRegionID))
        return 1;
    float afDir[3];
    if (ownerPlace.dw00 != dest.dw00)
    {
        GOBJ_PLACE check = dest;
        int nOut = 2;
        if (AI_ResolveMoveOf(m_pOwner, &ownerPlace, &check, &nOut) & 1)
            return MoveInDungeon(&dest, &ownerPlace);
    }
    Region_GetOffset(afDir, &dest.x, &ownerPlace.x, &ownerPlace.wRegionID, &dest.wRegionID);
    float fLen = Vec3_Length(afDir);
    Vec3_Normalize(afDir);
    MoveTo(afDir, fLen);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 12: back home (to m_Place16C)

// 2 when the place is reached or lies farther from home than the owner; outside the home
// radius the owner's heading is mixed in (50 .. 150 %); a free step of 3 tries.
int AI::CTactics::Act_5496C0(DWORD dwParam1, DWORD dwParam2)
{
    if (m_TimeManager.CheckTimer(0, g_dwAITick) <= 0)
        return 0;
    if (IsNear(&m_Place16C))
        return 2;
    GOBJ_PLACE ownerPlace = GObj_Place(m_pOwner);
    float afDir[3];
    Region_GetOffsetXZ(afDir, &ownerPlace.x, &m_Place16C.x, &ownerPlace.wRegionID,
                       &m_Place16C.wRegionID);
    float fLen = AI_LengthXZ(afDir);
    Vec3_Normalize(afDir);
    GOBJ_PLACE home = m_HomePlace;
    float afOwnerHome[3];
    Region_GetOffsetXZ(afOwnerHome, &ownerPlace.x, &home.x, &ownerPlace.wRegionID,
                       &home.wRegionID);
    float afPlaceHome[3];
    Region_GetOffsetXZ(afPlaceHome, &m_Place16C.x, &home.x, &m_Place16C.wRegionID,
                       &home.wRegionID);
    float fOwnerHome = AI_LengthXZ(afOwnerHome);
    float fSquare = afPlaceHome[1] * afPlaceHome[1] + afPlaceHome[0] * afPlaceHome[0]
                  + afPlaceHome[2] * afPlaceHome[2];
    if (sqrt((double)fSquare) > (double)fOwnerHome)
        return 2;
    if (fOwnerHome > m_fHomeRadius)
    {
        float fShare = (float)((double)(abs(rand()) % 101 + 50) * 0.009999999776482582);
        const float* pvHeading = m_pOwner->m_vDir;
        float afMix[3];
        afMix[0] = pvHeading[0] * fShare;
        afMix[1] = pvHeading[1] * fShare;
        afMix[2] = fShare * pvHeading[2];
        afDir[0] = afMix[0] + afDir[0];
        afDir[1] = afMix[1] + afDir[1];
        afDir[2] = afMix[2] + afDir[2];
        Vec3_Normalize(afDir);
    }
    BYTE byTries = 3;
    if (!FindFreeStep(afDir, &ownerPlace, &byTries))
        MoveTo(afDir, fLen);
    return 0;
}

// Tactics flags 4 / 0x80: straight to the place in the same world, else through the dungeon
// portals (1 when that fails).
int AI::CTactics::Act_549970(DWORD dwParam1, DWORD dwParam2)
{
    if (m_TimeManager.CheckTimer(0, g_dwAITick) <= 0)
        return 0;
    GOBJ_PLACE ownerPlace = GObj_Place(m_pOwner);
    if (m_Place16C.dw00 == ownerPlace.dw00)
    {
        if (IsNear(&m_Place16C))
            return 2;
        float afDir[3];
        Region_GetOffsetXZ(afDir, &ownerPlace.x, &m_Place16C.x, &ownerPlace.wRegionID,
                           &m_Place16C.wRegionID);
        float fLen = AI_LengthXZ(afDir);
        Vec3_Normalize(afDir);
        MoveTo(afDir, fLen);
        return 0;
    }
    GOBJ_PLACE dest = m_Place16C;
    return MoveInDungeon(&dest, &ownerPlace) != 0;
}

// ---------------------------------------------------------------------------------------------
// Action 13: keep the distance (dwParam1 the target)

// 1 within the BC radius + 50 of the target; else to a random distance beside the target, on
// the side the owner stands (the obstacle direction of the target's heading turned by 90
// degrees).
int AI::CTactics::Act_549AC0(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    GOBJ_PLACE place = GObj_Place(pTarget);
    GOBJ_PLACE ownerPlace = GObj_Place(m_pOwner);
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &ownerPlace.x, &place.x, &ownerPlace.wRegionID,
                       &place.wRegionID);
    float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0]
                  + afOffset[2] * afOffset[2];
    if ((double)m_fBCRadius + 50.0 > sqrt((double)fSquare))
        return 1;

    float afHeading[3];
    afHeading[0] = m_pOwner->m_vDir[0];
    afHeading[1] = m_pOwner->m_vDir[1];
    afHeading[2] = m_pOwner->m_vDir[2];
    float fAwayX = -afOffset[0];
    float fAwayZ = -afOffset[2];
    float afTargetDir[3];
    afTargetDir[0] = pTarget->m_vDir[0];
    afTargetDir[1] = pTarget->m_vDir[1];
    afTargetDir[2] = pTarget->m_vDir[2];
    float fSide = 1.0f;
    float fCross = fAwayZ * afHeading[0] - afHeading[2] * fAwayX;
    if (fCross < 0.0f)
        fSide = -1.0f;
    float afSideDir[3];
    double dY = afTargetDir[1] * 0.0;
    afSideDir[0] = (float)(dY - afTargetDir[2] * fSide);
    afSideDir[1] = (float)(afTargetDir[2] * 0.0 - 0.0 * afTargetDir[0]);
    afSideDir[2] = (float)(afTargetDir[0] * fSide - dY);
    int nDir = GetSingleton_CGameAI()->GetDirectionIndex(afSideDir);
    GetSingleton_CGameAI();
    float fBCRadius = m_fBCRadius;
    float afStep[3];
    afStep[0] = g_afAIDirection[nDir][0];
    afStep[1] = g_afAIDirection[nDir][1];
    afStep[2] = g_afAIDirection[nDir][2];
    float fRandom = (float)(abs(rand()) % 10 + 1);
    float fDist = (float)((int)pTarget->GetBCRadius() + fBCRadius + fRandom);
    float afMove[3];
    afMove[0] = fDist * afStep[0];
    afMove[1] = afStep[1] * fDist;
    afMove[2] = fDist * afStep[2];
    place.x = afMove[0] + place.x;
    place.y = place.y + afMove[1];
    place.z = place.z + afMove[2];
    Region_Normalize(&place.x, &place.wRegionID);
    float afDir[3];
    Region_GetOffsetXZ(afDir, &ownerPlace.x, &place.x, &ownerPlace.wRegionID,
                       &place.wRegionID);
    float fLen = AI_LengthXZ(afDir);
    Vec3_Normalize(afDir);
    float fAngle = (float)(Vec3_Angle(afHeading, afDir) * 57.29578018188477);
    UpdateRunMode(fLen);
    return AI_FinishChase(this, afDir, fLen, fAngle, &ownerPlace, false, AI_MOVE_CHECK_XZ);
}

// A pet or mercenary (slots 18 / 19): far from its master's region it warps to the master;
// within 60 it stays; else it runs to its slot of the master's positioner (the master's own
// way added when the master moves farther than the way).
int AI::CTactics::Act_549F80(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    if (!(m_pOwner->m_fRunSpeed > 0.0f))
        return 2;
    if (m_TimeManager.CheckTimer(3, g_dwAITick) <= 0)
        return 0;
    CGObjChar* pOwner = m_pOwner;
    CGObjPC* pMaster = (CGObjPC*)static_cast<CGObjCOS*>(pOwner)->m_pOwner;
    CPositioner* pPositioner = &pMaster->m_COSManager.m_Positioner;
    GOBJ_PLACE masterPlace = GObj_Place(pMaster);
    GOBJ_PLACE ownerPlace = GObj_Place(pOwner);
    if (!Region_IsNear(&ownerPlace.wRegionID, &masterPlace.wRegionID))
    {
        pPositioner->Leave(m_dwE4, this);
        SendWarpCmd(masterPlace);
        return 2;
    }
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &ownerPlace.x, &masterPlace.x, &ownerPlace.wRegionID,
                       &masterPlace.wRegionID);
    float fMasterDist = AI_LengthXZ(afOffset);
    if (!(fMasterDist > 60.0))
    {
        pPositioner->Leave(m_dwE4, this);
        return 2;
    }
    UpdateRunMode(fMasterDist);
    pPositioner->Take(m_dwE4, this, &masterPlace);
    GOBJ_PLACE dest;
    dest.dw00 = 0;
    dest.dw04 = 0;
    dest.wRegionID = 0;
    dest.x = 0.0f;
    dest.y = 0.0f;
    dest.z = 0.0f;
    AI_GetSquadPlace((int)m_dwE4, this, &dest, pTarget);
    if (!Region_IsNear(&ownerPlace.wRegionID, &dest.wRegionID))
    {
        pPositioner->Leave(m_dwE4, this);
        return 1;
    }
    float afDir[3];
    Region_GetOffsetXZ(afDir, &ownerPlace.x, &dest.x, &ownerPlace.wRegionID, &dest.wRegionID);
    float fLen = Vec3_Length(afDir);
    if (pMaster->m_Move.byType == 1)
    {
        GOBJ_PLACE masterDest;
        AI_GetMoveDest(pMaster, &masterDest);
        float afMasterWay[3];
        Region_GetOffsetXZ(afMasterWay, &masterPlace.x, &masterDest.x, &masterPlace.wRegionID,
                           &masterDest.wRegionID);
        float fMasterWay = Vec3_Length(afMasterWay);
        if (fLen > fMasterWay)
            fLen = fLen + fMasterWay;
    }
    Vec3_Normalize(afDir);
    float fAngle = (float)(Vec3_Angle(m_pOwner->m_vDir, afDir) * 57.29578018188477);
    return AI_FinishChase(this, afDir, fLen, fAngle, &ownerPlace, true, AI_MOVE_CHECK_NEAR_XZ);
}

int AI::CTactics::Act_54A440(DWORD dwParam1, DWORD dwParam2)
{
    CGObjChar* pTarget = (CGObjChar*)(DWORD_PTR)dwParam1;
    if (!pTarget || m_pOwner->m_fRunSpeed <= 0.0f)
        return 1;
    if (m_TimeManager.CheckTimer(4, g_dwAITick) <= 0)
        return 2;
    float fDist = 0.0f;
    GOBJ_PLACE ownerPlace = GObj_Place(m_pOwner);
    GOBJ_PLACE targetPlace = GObj_Place(pTarget);
    float afDir[3];
    if (!AI_GetFleeWay(this, &ownerPlace, &targetPlace, afDir, &fDist))
        return 1;
    BYTE byTries = 5;
    if (FindFreeStep(afDir, &ownerPlace, &byTries) == 1)
        return 1;
    MoveTo(afDir, fDist);
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Action 15: to a place (dwParam1 the GOBJ_PLACE); 2 when it is reached

int AI::CTactics::Act_54A570(DWORD dwParam1, DWORD dwParam2)
{
    const GOBJ_PLACE* pPlace = (const GOBJ_PLACE*)(DWORD_PTR)dwParam1;
    if (m_TimeManager.CheckTimer(0, g_dwAITick) > 0)
    {
        GOBJ_PLACE ownerPlace = GObj_Place(m_pOwner);
        if (IsNear(pPlace) == 1)
            return 2;
        float afDir[3];
        Region_GetOffsetXZ(afDir, &ownerPlace.x, &pPlace->x, &ownerPlace.wRegionID,
                           &pPlace->wRegionID);
        float fLen = AI_LengthXZ(afDir);
        Vec3_Normalize(afDir);
        BYTE byTries = 3;
        if (!FindFreeStep(afDir, &ownerPlace, &byTries))
            MoveTo(afDir, fLen);
    }
    return 0;
}
