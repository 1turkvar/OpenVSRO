#include "SR_GameServer/GameAI.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "ServerCommon/ReferenceData.h"         // RefTacticsRow
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "SR_GameServer/GameExtern.h"              // GetSingleton_CGameAI
#include "EngineCommon/EngineMath.h"
#include "SR_GameServer/GameServerExtern.h"        // Game_FindObjectByID
#include "SR_GameServer/GameWorldExtern.h"         // GObj_Place, g_pRegionManager
#include "SR_GameServer/GObjChar.h"
#include "NavMesh_new/RegionManagerBody.h"

// AISquad.cpp: AI::CSquad, the monsters that attack one target from the 8 places around it
// (0x55DB40 .. 0x55E3B0), and the place helpers of the squads.

AI::CSquad::CSquad()
{
    m_dw04 = 0;
    m_dwTargetID = 0;
    m_nPlaceCount = 0;
}

AI::CSquad::~CSquad()
{
}

BYTE AI::CSquad::Init(DWORD dwTargetID, CSquadManager* pManager)
{
    if (!Game_FindObjectByID(dwTargetID))
        return FALSE;
    m_pManager = pManager;
    m_nPlaceCount = 0;
    m_dwTargetID = dwTargetID;
    for (int i = 0; i < 8; ++i)
        m_apPlace[i] = NULL;
    return TRUE;
}

BYTE AI::CSquad::RemoveMember(CTactics* pTactics)
{
    DWORD dwID = pTactics->GetID();
    std::map<DWORD, CTactics*>::iterator it = m_mapMember.find(dwID);
    if (it == m_mapMember.end())
        return FALSE;
    m_mapMember.erase(it);
    DWORD dwSlot = pTactics->m_dwSquadSlot;
    if (dwSlot <= 7 && m_apPlace[dwSlot] == pTactics)
    {
        m_apPlace[dwSlot] = NULL;
        --m_nPlaceCount;
    }
    return TRUE;
}

BYTE AI::CSquad::Leave(CSquad** ppSquad, CTactics* pTactics)
{
    if (RemoveMember(pTactics) != 1)
    {
        BSAssertFail();
        *ppSquad = NULL;
        return FALSE;
    }
    if ((int)m_mapMember.size() <= 0)
    {
        if (!m_pManager)
            BSAssertFail();
        // The squad goes back to the pool first; its fields are cleared after that.
        m_pManager->ReleaseSquad(ppSquad);
        m_pManager = NULL;
        for (int i = 0; i < 8; ++i)
            m_apPlace[i] = NULL;
    }
    DWORD dwSlot = pTactics->m_dwSquadSlot;
    if (dwSlot < 8 && m_apPlace[dwSlot] == pTactics)
    {
        m_apPlace[dwSlot] = NULL;
        --m_nPlaceCount;
    }
    *ppSquad = NULL;
    return TRUE;
}

int AI::CSquad::FindFreePlace(int* pnTry, int nSlot, CTactics* pTactics)
{
    if (nSlot == -1)
    {
        BSAssertFail();
        return -1;
    }
    int nTry = ++*pnTry;
    int nNext = (nTry + nSlot) % 8;
    if (nNext < 0 || nNext >= 8)
    {
        BSAssertFail();
        return nSlot;
    }
    if (!m_apPlace[nNext])
        return nNext;
    int nPrev = (nSlot - nTry + 8) % 8;
    if (nPrev < 0 || nPrev >= 8)
    {
        BSAssertFail();
        return nSlot;
    }
    if (!m_apPlace[nPrev])
        return nPrev;
    CGObjChar* pTarget = Game_FindObjectByID(m_dwTargetID);
    if (!pTarget)
    {
        BSAssertFail();
        return -1;
    }
    // Both distances are computed and dropped.
    CGObjChar* pHolder = m_apPlace[nPrev]->m_pOwner;
    if (pHolder->IsMoving() == 1)
    {
        AI_GetDistance(m_apPlace[nPrev]->m_pOwner, pTarget);
        AI_GetDistance(pTactics->m_pOwner, pTarget);
    }
    return -1;
}

int AI::CSquad::TakePlace(CTactics* pTactics)
{
    CGObjChar* pTarget = Game_FindObjectByID(m_dwTargetID);
    if (!pTarget)
    {
        if (pTactics)
        {
            const RefTacticsRow* pRef = pTactics->m_pRef;
            DWORD dwObjID = pRef->dw04;
            DWORD dwTacticsID = pRef->TacticsID;
            DWORD dwOwnerGID = pTactics->m_pOwner ? pTactics->m_pOwner->m_dwGameID : 0;
            LogPrintf(0x2000001,
                      "Why not exist SquadTargetCharID!! SquadTargetCharID : %d, "
                      "TacticsOwnerGID : %d, TacticsID : %d, TacticsObjID : %d",
                      m_dwTargetID, dwOwnerGID, dwTacticsID, dwObjID);
        }
        BSAssertFail();
        return -1;
    }
    GOBJ_PLACE ownerPlace = GObj_Place(pTactics->m_pOwner);
    GOBJ_PLACE targetPlace = GObj_Place(pTarget);
    if (!Region_IsNear(&ownerPlace.wRegionID, &targetPlace.wRegionID))
        return -1;
    float afOffset[3];
    Region_GetOffsetXZ(afOffset, &ownerPlace.x, &targetPlace.x, &ownerPlace.wRegionID,
                       &targetPlace.wRegionID);
    int nSlot = AI_GetDirectionSlot(afOffset);
    // A full squad hands out the slot without taking the place.
    if (m_nPlaceCount < 8)
    {
        if (m_apPlace[nSlot])
        {
            int nTry = 0;
            int nFree;
            do
            {
                nFree = FindFreePlace(&nTry, nSlot, pTactics);
            }
            while (nFree == -1);
            if (nFree < 0 || nFree >= 8)
                BSAssertFail();
            if (!m_apPlace[nFree])
                ++m_nPlaceCount;
            m_apPlace[nFree] = pTactics;
            pTactics->m_dwSquadSlot = nFree;
            return nFree;
        }
        ++m_nPlaceCount;
        m_apPlace[nSlot] = pTactics;
    }
    pTactics->m_dwSquadSlot = nSlot;
    return nSlot;
}

BYTE AI::CSquadManager::ReleaseSquad(CSquad** ppSquad)
{
    DWORD dwTargetID = (*ppSquad)->m_dwTargetID;
    std::map<DWORD, CSquad*>::iterator it = m_mapSquad.find(dwTargetID);
    if (it == m_mapSquad.end())
    {
        BSAssertFail();
        return FALSE;
    }
    m_SquadAlloc.Free(it->second);
    m_mapSquad.erase(it);
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// The place helpers

int AI_GetDirectionSlot(const float* pvOffset)
{
    float afReversed[3];
    afReversed[0] = (float)(pvOffset[0] * -1.0);
    afReversed[2] = (float)(-1.0 * pvOffset[2]);
    afReversed[1] = 0.0f;
    float afAxis[3];
    afAxis[0] = 1.0f;
    afAxis[1] = 0.0f;
    afAxis[2] = 0.0f;
    float fDegree = (float)(Vec3_Angle(afAxis, afReversed) * 57.295780181884766);
    // BUG(GS-1050): the 0 .. 180 degrees are divided by 180, not by the 22.5 / 45 of a slot:
    // the slot is 0 (1 only at exactly 180 degrees).
    int nSlot = (int)(fDegree / 180.0);
    if (nSlot < 0 || nSlot >= 8)
        BSAssertFail();
    if (nSlot < 0)
        return 0;
    return nSlot < 7 ? nSlot : 7;
}

char AI_GetSquadPlace(int nSlot, AI::CTactics* pTactics, GOBJ_PLACE* pPlace, CGObjChar* pTarget)
{
    if (nSlot < 0)
    {
        *pPlace = GObj_Place(pTarget);
        return 1;
    }
    float fRadius = (float)(pTactics->Slot25() * 0.800000011920929);
    *pPlace = GObj_Place(pTarget);
    const float* pvDir = GetSingleton_CGameAI()->m_pSquadManager->m_avPlaceDir[nSlot];
    float afStep[3];
    afStep[0] = pvDir[0] * fRadius;
    afStep[1] = pvDir[1] * fRadius;
    afStep[2] = fRadius * pvDir[2];
    const float* pvTarget = &GObj_Place(pTarget).x;
    float fX = pvTarget[0] + afStep[0];
    float fY = pvTarget[1] + afStep[1];
    float fZ = pvTarget[2] + afStep[2];
    pPlace->x = fX;
    pPlace->y = fY;
    pPlace->z = fZ;
    Region_Normalize(&pPlace->x, &pPlace->wRegionID);

    // Towards the target in steps of 0.7 until the place is within the radius and valid (50
    // steps at most; then the place is used as it is).
    const WORD* pTargetRegion = &GObj_Place(pTarget).wRegionID;
    DWORD dwTry = 0;
    for (;;)
    {
        BOOL bValid = g_pRegionManager->ResolveCell(pPlace, 0);
        float afOffset[3];
        Region_GetOffset(afOffset, pvTarget, &pPlace->x, &pPlace->wRegionID, pTargetRegion);
        float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0]
                      + afOffset[2] * afOffset[2];
        if (!(sqrt((double)fSquare) > (double)fRadius) && bValid)
            break;
        Vec3_Normalize(afOffset);
        float fStepX = (float)(afOffset[0] * 0.699999988079071);
        float fStepY = (float)(afOffset[1] * 0.699999988079071);
        float fStepZ = (float)(0.699999988079071 * afOffset[2]);
        pPlace->x = fStepX + pPlace->x;
        pPlace->y = pPlace->y + fStepY;
        pPlace->z = pPlace->z + fStepZ;
        Region_Normalize(&pPlace->x, &pPlace->wRegionID);
        if (++dwTry >= 50)
            return 1;
    }

    // The place snaps to whole units, one unit towards the target where it had a fraction.
    float afLast[3];
    Region_GetOffset(afLast, pvTarget, &pPlace->x, &pPlace->wRegionID, pTargetRegion);
    float fFloorZ = (float)floor((double)pPlace->z);
    float fFracZ = pPlace->z - fFloorZ;
    float fFloorX = (float)floor((double)pPlace->x);
    float fFracX = pPlace->x - fFloorX;
    fFracX = (float)fabs(fFracX);
    const float fEpsilon = 0.0099999998f;
    float fAdjustX;
    if (fEpsilon < fFracX)
        fAdjustX = (fEpsilon < afLast[0]) ? 1.0f : -1.0f;
    else
        fAdjustX = 0.0f;
    float fAdjustZ;
    float fAbsFracZ = (float)fabs(fFracZ);
    if (fAbsFracZ > fEpsilon)
        fAdjustZ = (fEpsilon < afLast[2]) ? 1.0f : -1.0f;
    else
        fAdjustZ = 0.0f;
    pPlace->x = fFloorX + fAdjustX;
    pPlace->z = fFloorZ + fAdjustZ;
    return 1;
}
