#include "SR_GameServer/Positioner.h"

#include "BSLib/BSDebug.h"
#include "SR_GameServer/AITactics.h"
#include "SR_GameServer/GameAI.h"                  // AI_GetDirectionSlot
#include "EngineCommon/EngineMath.h"                // RegionID::IsNear, RegionID::GetOffsetXZ
#include "SR_GameServer/GameWorldExtern.h"         // CGObj::GetPlace
#include "SR_GameServer/GObjChar.h"
#include "NavMesh_new/RegionID.h"

CPositioner::~CPositioner()
{
}

CPositioner* CPositioner::Leave(DWORD dwSlot, AI::CTactics* pTactics)
{
    if (dwSlot <= 7 && m_apSlot[dwSlot] == pTactics)
    {
        m_apSlot[dwSlot] = NULL;
        --m_nCount;
    }
    return this;
}

int CPositioner::Take(DWORD dwSlot, AI::CTactics* pTactics, const GOBJ_PLACE* pPlace)
{
    Leave(dwSlot, pTactics)->TakeAround(pPlace, pTactics);
    return 0;
}

int CPositioner::TakeAround(const GOBJ_PLACE* pPlace, AI::CTactics* pTactics)
{
    GOBJ_PLACE ownerPlace = pTactics->m_pOwner->GetPlace();
    GOBJ_PLACE place = *pPlace;
    if (!RegionID::IsNear(&ownerPlace.wRegionID, &place.wRegionID))
        return -1;
    // Not in the original (fix, GS-1050): AI_GetDirectionSlot takes the offset from the one who takes a place to the one it stands
    // around (as CSquad::TakePlace passes it, monster to target) and reverses it, so the pet
    // gets the slot on its own side of the owner. The original passes owner to pet here, which
    // with the GS-1050 fix sent every pet across its owner to the far side.
    Vector3 vOffset;
    RegionID::GetOffsetXZ(&vOffset, &ownerPlace.pos, &place.pos, &ownerPlace.wRegionID,
                       &place.wRegionID);
    int nSlot = AI_GetDirectionSlot(&vOffset);
    // A full positioner leaves the tactics' slot index as it is.
    if (m_nCount >= SLOT_COUNT)
        return nSlot;
    if (!m_apSlot[nSlot])
    {
        int nResult = SetSlot(nSlot, pTactics);
        pTactics->m_dwE4 = (DWORD)nSlot;
        return nResult;
    }
    int nStep = 0;
    int nFree;
    do
    {
        nFree = FindFreeSlot(&nStep, nSlot);
    } while (nFree == -1);
    if (nFree < 0 || nFree >= SLOT_COUNT)
        BSAssertFail();
    int nResult = SetSlot(nFree, pTactics);
    pTactics->m_dwE4 = (DWORD)nFree;
    return nResult;
}

int CPositioner::SetSlot(int nSlot, AI::CTactics* pTactics)
{
    if (!m_apSlot[nSlot])
        ++m_nCount;
    m_apSlot[nSlot] = pTactics;
    return nSlot;
}

int CPositioner::FindFreeSlot(int* pnStep, int nSlot)
{
    // The caller retries while -1 comes back: a slot of -1 asserts on every try.
    if (nSlot == -1)
    {
        BSAssertFail();
        return -1;
    }
    int nStep = ++*pnStep;
    int nTry = (nStep + nSlot) % SLOT_COUNT;
    if (nTry < 0 || nTry >= SLOT_COUNT)
    {
        BSAssertFail();
        return nSlot;
    }
    if (!m_apSlot[nTry])
        return nTry;
    nTry = (nSlot - nStep + SLOT_COUNT) % SLOT_COUNT;
    if (nTry < 0 || nTry >= SLOT_COUNT)
    {
        BSAssertFail();
        return nSlot;
    }
    if (!m_apSlot[nTry])
        return nTry;
    return -1;
}
