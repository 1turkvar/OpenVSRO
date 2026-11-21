#include "GameServer/GameAI.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "GameServer/GameMath.h"                // Region_GetOffset
#include "GameServer/GameWorldExtern.h"         // GObj_Place

// ---------------------------------------------------------------------------------------------
// AI::CSquad

BYTE AI::CSquad::AddTactics(CTactics* pTactics, BYTE bForce)
{
    DWORD dwMax = pTactics->GetSquadMax();
    if (!bForce && m_mapMember.size() >= dwMax)
        return FALSE;
    if (m_mapMember.find(pTactics->GetID()) != m_mapMember.end())
        return FALSE;
    if (TakePlace(pTactics) == -1)
        return FALSE;
    m_mapMember.insert(std::map<DWORD, CTactics*>::value_type(pTactics->GetID(), pTactics));
    return TRUE;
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

// ---------------------------------------------------------------------------------------------
// AI::CSquadManager

AI::CSquad* AI::CSquadManager::JoinSquad(DWORD dwTargetID, CTactics* pTactics, BYTE bForce)
{
    if (!dwTargetID)
    {
        if (pTactics)
            return NULL;
        BSAssertFail();
        return NULL;
    }
    if (!pTactics)
    {
        BSAssertFail();
        return NULL;
    }

    std::map<DWORD, CSquad*>::iterator it = m_mapSquad.find(dwTargetID);
    if (it != m_mapSquad.end())
    {
        CSquad* pSquad = it->second;
        return pSquad->AddTactics(pTactics, bForce) ? pSquad : NULL;
    }

    CSquad* pSquad = m_SquadAlloc.Alloc();
    if (!pSquad)
    {
        BSAssertFail();
        return NULL;
    }
    if (pSquad->Init(dwTargetID, this) == 1 && pSquad->AddTactics(pTactics, bForce))
    {
        m_mapSquad.insert(std::map<DWORD, CSquad*>::value_type(dwTargetID, pSquad));
        return pSquad;
    }
    m_SquadAlloc.Free(pSquad);
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// CGameAI

BYTE CGameAI::ReserveDeleteTactics(DWORD dwTacticsID)
{
    if (m_mapTactics.find(dwTacticsID) == m_mapTactics.end())
    {
        BSAssertFail();
        LogPrintf(0x2000000, "Trying to delete tactics is already deleted!!!");
        return FALSE;
    }
    m_vecDeleteTactics.push_back(dwTacticsID);
    return TRUE;
}

int CGameAI::GetDirectionIndex(const float* pvDir)
{
    // The angle between +X and the reversed vector (Y left out), in degrees (the factor is the
    // float 57.29578 as a double, 0xB45C38).
    float afBack[3];
    afBack[0] = (float)(pvDir[0] * -1.0);
    afBack[2] = (float)(-1.0 * pvDir[2]);
    afBack[1] = 0.0f;
    float afAxis[3];
    afAxis[0] = 1.0f;
    afAxis[1] = 0.0f;
    afAxis[2] = 0.0f;
    float fDegree = (float)(Vec3_Angle(afAxis, afBack) * (double)57.29578f);
    int nIndex = (int)(fDegree / 10.0);
    if (nIndex < 0 || nIndex >= 36)
        BSAssertFail();
    if (nIndex < 0)
        return 0;
    return nIndex >= 35 ? 35 : nIndex;
}

// ---------------------------------------------------------------------------------------------

float AI_GetDistance(CGObj* pFrom, CGObj* pTo)
{
    float afTo[3];
    afTo[0] = GObj_Place(pTo).x;
    afTo[1] = GObj_Place(pTo).y;
    afTo[2] = GObj_Place(pTo).z;
    float afFrom[3];
    afFrom[0] = GObj_Place(pFrom).x;
    afFrom[1] = GObj_Place(pFrom).y;
    afFrom[2] = GObj_Place(pFrom).z;
    WORD wToRegion;
    WORD wFromRegion;
    const WORD* pToRegion = pTo->GetRegionID(&wToRegion);
    const WORD* pFromRegion = pFrom->GetRegionID(&wFromRegion);
    float afOffset[3];
    Region_GetOffset(afOffset, afTo, afFrom, pFromRegion, pToRegion);
    float fSquare = afOffset[1] * afOffset[1] + afOffset[0] * afOffset[0]
                  + afOffset[2] * afOffset[2];
    return (float)sqrt((double)fSquare);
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
