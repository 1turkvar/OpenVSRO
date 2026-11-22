#include "SR_GameServer/AITactics.h"

#include <vector>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GameAI.h"                  // AI_GetDistance
#include "SR_GameServer/GObjChar.h"
#include "SR_GameServer/GObjCOS.h"
#include "SR_GameServer/GObjCOS_Summoned.h"        // CmdSource_GetKind
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GObjPC_Basic.h"            // GObjPC_CallController8

// AITacticsHandler.cpp: the scan handlers of AI::CTactics (the member pointers +128 that
// ScanCells calls for every object of the cells around the owner). Every handler gets the
// flags of the object kinds, the result vector (entry 0 the object found), the object, the
// range (DWORD*) and the distance of the object found so far (DWORD*, whole units). The
// original handlers return nothing; the rewrite returns 0.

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

} // namespace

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
