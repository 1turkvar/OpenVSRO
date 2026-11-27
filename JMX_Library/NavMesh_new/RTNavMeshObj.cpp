#include "NavMesh_new/RTNavMeshObj.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "BSNet/NetEngineLog.h"                 // NetEngineLog (the CLAMP() log)

static const char s_szRTNavMeshObjFile[] =
    "D:\\WORK2005\\Source\\JMX_Library\\NavMesh_new\\RTNavMeshObj.cpp";

// In the binary linked in the RTNavCellTri.cpp range (0x9C0050).
SNavBuildRecord3C::SNavBuildRecord3C()
{
    m_Line.bNormal = false;
    dw14 = 0;
    apVertex[0] = NULL;
    apVertex[1] = NULL;
    apCell[0] = NULL;
    apCell[1] = NULL;
    byUsed = 0;
}

// In the binary linked in the RTNavCellTri.cpp range (0x9C0110).
Vector3* SNavBuildRecord3C::GetVertex(int nIndex) const
{
    if (!nIndex)
        return apVertex[0];
    if (nIndex == 1)
        return apVertex[1];
    return NULL;
}

BOOL SNavBuildRecord3C::IsFree() const
{
    return (!byKind || byKind == 4) && !byUsed;
}

// The checked index (STL_vector_Xran_285) cannot fail inside the count.
short SNavBuildRecord3C::IndexOf(const std::vector<SNavBuildRecord3C>* pVec,
                                 const SNavBuildRecord3C* pRecord)
{
    int nCount = (int)pVec->size();
    for (int i = 0; i < nCount; ++i)
    {
        if (&pVec->at(i) == pRecord)
            return (short)i;
    }
    return -1;
}

BOOL SNavBuildRecord8C::IsFree() const
{
    return !wLink && !byUsed;
}

// ---------------------------------------------------------------------------------------------
// CRTNavMeshObj

CRTNavCellTri* CRTNavMeshObj::FindNearestHit(Vector3* pOut, const Vector3* pFrom,
                                             const Vector3* pTo)
{
    float fBest = REGION_FAR_DISTANCE;
    CRTNavCellTri* pBest = NULL;
    for (std::vector<CRTNavCellTri>::iterator it = m_vecCell.begin(); it != m_vecCell.end();
         ++it)
    {
        Vector3 vHit;
        if (it->GetTriangle()->IntersectSegment(&vHit, pTo, pFrom) != 1)
            continue;
        float fDX = vHit.x - pFrom->x;
        float fDY = vHit.y - pFrom->y;
        float fDZ = vHit.z - pFrom->z;
        float fDistSq = fDY * fDY + fDX * fDX + fDZ * fDZ;
        float fDist = (float)sqrt(fDistSq);
        if (fDist < fBest)
        {
            fBest = fDist;
            *pOut = vHit;
            pBest = &*it;
        }
    }
    return pBest;
}

// ---------------------------------------------------------------------------------------------
// The checks of the mesh builder

BOOL NavBuild_SegmentsCross(const Vector3* pA0, const Vector3* pA1, const Vector3* pB0,
                            const Vector3* pB1)
{
    Point2D ptA0 = { pA0->x, pA0->z };
    Point2D ptA1 = { pA1->x, pA1->z };
    Point2D ptB0 = { pB0->x, pB0->z };
    Point2D ptB1 = { pB1->x, pB1->z };
    float fDX = ptA0.x - ptA1.x;
    float fDZ = ptA0.z - ptA1.z;
    float fLenSq = fDZ * fDZ + fDX * fDX;
    if (0.0 == fLenSq)
        return FALSE;
    fDX = ptB0.x - ptB1.x;
    fDZ = ptB0.z - ptB1.z;
    fLenSq = fDZ * fDZ + fDX * fDX;
    if (fLenSq == 0.0)
        return FALSE;
    if (ptA0.x == ptB0.x && ptA0.z == ptB0.z)
        return FALSE;
    if (ptB1.x == ptA0.x && ptA0.z == ptB1.z)
        return FALSE;
    if (ptB0 == ptA1 || ptB1 == ptA1)
        return FALSE;
    Line2D lineA = { ptA0, ptA1 };
    Line2D lineB = { ptB0, ptB1 };
    // The crossing (on A) goes into ptB0; it is written only when the lines are not parallel.
    switch (Line2D_Intersect(&lineB, &ptB0, &lineA))
    {
    case 0:
    {
        // BUG(GS-2451): collinear segments: only B0 is tested against the range of A.
        float fMin;
        float fMax;
        if (ptA1.x > ptA0.x)
        {
            fMin = ptA0.x;
            fMax = ptA1.x;
        }
        else if (ptA1.x < ptA0.x)
        {
            fMin = ptA1.x;
            fMax = ptA0.x;
        }
        else
        {
            // A vertical in X-Z: the z range (equal z cannot happen here, A has a length; the
            // binary would compare with stale locals then).
            if (ptA1.z > ptA0.z)
            {
                fMin = ptA0.z;
                fMax = ptA1.z;
            }
            else
            {
                fMin = ptA1.z;
                fMax = ptA0.z;
            }
            if (fMin > ptB0.z)
                return FALSE;
            return !(fMax < ptB0.z);
        }
        if (fMin > ptB0.x)
            return FALSE;
        return !(fMax < ptB0.x);
    }
    case 2:
        return TRUE;
    default:
        return FALSE;
    }
}

BOOL NavBuild_IsEdgeClear(const std::vector<SNavBuildRecord3C>* pEdges,
                          const std::vector<SNavBuildRecord3C>* pOther, size_t nIndex)
{
    const SNavBuildRecord3C& edge = pEdges->at(nIndex);
    const Vector3* pA0 = edge.GetVertex(0);
    const Vector3* pA1 = edge.GetVertex(1);
    for (size_t i = 0; i < pOther->size(); ++i)
    {
        const SNavBuildRecord3C& other = pOther->at(i);
        if (NavBuild_SegmentsCross(pA0, pA1, other.GetVertex(0), other.GetVertex(1)) == 1)
            return FALSE;
    }
    for (size_t i = 0; i < pEdges->size(); ++i)
    {
        if (nIndex == i)
            continue;
        const SNavBuildRecord3C& other = pEdges->at(i);
        if (NavBuild_SegmentsCross(pA0, pA1, other.GetVertex(0), other.GetVertex(1)) == 1)
            return FALSE;
    }
    return TRUE;
}

BOOL NavBuild_CanCollapseEdge(std::vector<SNavBuildRecord3C>* pEdges,
                              std::vector<SNavBuildRecord3C>* pOther,
                              const std::vector<DWORD>* pEdgeIDs, SNavBuildRecord3C* pEdge,
                              const Vector3* pPos)
{
    Vector3* pV0 = pEdge->GetVertex(0);
    Vector3* pV1 = pEdge->GetVertex(1);
    Vector3 vOld0 = *pV0;
    Vector3 vOld1 = *pV1;
    *pV1 = *pPos;
    *pV0 = *pV1;
    BOOL bResult = TRUE;
    for (std::vector<DWORD>::const_iterator it = pEdgeIDs->begin(); it != pEdgeIDs->end(); ++it)
    {
        DWORD dwIndex = *it;
        if (&pEdges->at(dwIndex) != pEdge && !NavBuild_IsEdgeClear(pEdges, pOther, dwIndex))
        {
            bResult = FALSE;
            break;
        }
    }
    *pV0 = vOld0;
    *pV1 = vOld1;
    return bResult;
}

BOOL NavBuild_CollapseKeepsOrientation(const std::vector<CRTNavCellTri>* pCells,
                                       const std::vector<DWORD>* pCellIDs,
                                       const SNavBuildRecord3C* pEdge, const Vector3* pPos)
{
    const Vector3* pV0 = pEdge->GetVertex(0);
    const Vector3* pV1 = pEdge->GetVertex(1);
    for (std::vector<DWORD>::const_iterator it = pCellIDs->begin(); it != pCellIDs->end(); ++it)
    {
        if (*it >= pCells->size()
            && !BSAssertDialog(1983, s_szRTNavMeshObjFile, "(*itCellID) < Cells.size()"))
        {
            DebugBreak();
        }
        const CRTNavCellTri& cell = pCells->at(*it);
        if ((DWORD)pEdge == cell.GetSideValue(0) || (DWORD)pEdge == cell.GetSideValue(1)
            || (DWORD)pEdge == cell.GetSideValue(2))
        {
            continue;
        }
        Vector3 avOld[3];
        Vector3 avNew[3];
        for (int i = 0; i < 3; ++i)
        {
            const Vector3* pV = cell.GetVertex(i);
            avOld[i] = *pV;
            if (pV == pV0 || pV == pV1)
                pV = pPos;
            avNew[i] = *pV;
        }
        // The normals of the corners in the X-Z plane (y taken as 0): (1 - 0) x (2 - 0).
        float fE1X = avOld[1].x - avOld[0].x;
        float fE1Z = avOld[1].z - avOld[0].z;
        float fE2X = avOld[2].x - avOld[0].x;
        float fE2Z = avOld[2].z - avOld[0].z;
        float fOldX = fE2Z * 0.0f - fE1Z * 0.0f;
        float fOldY = fE1Z * fE2X - fE2Z * fE1X;
        float fOldZ = fE1X * 0.0f - fE2X * 0.0f;
        fE1X = avNew[1].x - avNew[0].x;
        fE1Z = avNew[1].z - avNew[0].z;
        fE2X = avNew[2].x - avNew[0].x;
        fE2Z = avNew[2].z - avNew[0].z;
        float fNewX = fE2Z * 0.0f - fE1Z * 0.0f;
        float fNewY = fE1Z * fE2X - fE2Z * fE1X;
        float fNewZ = fE1X * 0.0f - fE2X * 0.0f;
        float fDot = fNewY * fOldY + fNewX * fOldX + fNewZ * fOldZ;
        if (fDot < 0.0f)
            return FALSE;
    }
    return TRUE;
}

BOOL NavBuild_MoveKeepsMinAngles(const std::vector<CRTNavCellTri>* pCells,
                                 const std::vector<DWORD>* pCellIDs,
                                 const SNavBuildRecord3C* pEdge, const Vector3* pOld,
                                 const Vector3* pNew)
{
    for (std::vector<DWORD>::const_iterator it = pCellIDs->begin(); it != pCellIDs->end(); ++it)
    {
        if (*it >= pCells->size()
            && !BSAssertDialog(2030, s_szRTNavMeshObjFile, "(*itCellID) < Cells.size()"))
        {
            DebugBreak();
        }
        const CRTNavCellTri& cell = pCells->at(*it);
        if ((DWORD)pEdge == cell.GetSideValue(0) || (DWORD)pEdge == cell.GetSideValue(1)
            || (DWORD)pEdge == cell.GetSideValue(2))
        {
            continue;
        }
        Vector3 av[3];
        for (int i = 0; i < 3; ++i)
        {
            const Vector3* pV = cell.GetVertex(i);
            if (pV == pOld)
                pV = pNew;
            av[i] = *pV;
        }
        if (!NavTriangle::HasMinAngles(&av[2], &av[0], &av[1]))
            return FALSE;
    }
    return TRUE;
}

BOOL NavBuild_SameCorners(DWORD dwA0, DWORD dwA1, DWORD dwA2, DWORD dwB0, DWORD dwB1,
                          DWORD dwB2)
{
    // BUG(GS-1970): every corner is compared with every corner and all tests are joined with
    // "and", so only six equal values match (a test per corner joined with "or" was meant).
    return dwB0 == dwA0 && dwB0 == dwA1 && dwB0 == dwA2
        && dwB1 == dwA0 && dwB1 == dwA1 && dwB1 == dwA2
        && dwB2 == dwA0 && dwB2 == dwA1 && dwB2 == dwA2;
}

// ---------------------------------------------------------------------------------------------
// The edge search of the object mesh (chunk 69)

// 0xD67DDC
Vector3 g_vNavObjEdgeHit;

// sub_9B58D0
int CRTNavCellTri::ClassifyPointXZ(const Point2D* pPoint)
{
    float fX = pPoint->x;
    float fZ = pPoint->z;
    const NavTriangle* pTri = GetTriangle();
    float fZero = 0.0f * 0.0f;

    float fEdgeX = pTri->v[1].x - pTri->v[0].x;
    float fEdgeZ = pTri->v[1].z - pTri->v[0].z;
    float fNormX = fEdgeZ - fZero;
    float fNormZ = fZero - fEdgeX;
    float fDX = fX - pTri->v[0].x;
    float fDZ = fZ - pTri->v[0].z;
    float fSide0 = fDZ * fNormZ + fDX * fNormX;
    if (fSide0 < 0.0f)
        return -1;

    fEdgeX = pTri->v[2].x - pTri->v[1].x;
    fEdgeZ = pTri->v[2].z - pTri->v[1].z;
    fNormX = fEdgeZ - fZero;
    fNormZ = fZero - fEdgeX;
    fDX = fX - pTri->v[1].x;
    fDZ = fZ - pTri->v[1].z;
    float fSide1 = fDZ * fNormZ + fDX * fNormX;
    if (fSide1 < 0.0f)
        return -1;

    fEdgeX = pTri->v[0].x - pTri->v[2].x;
    fEdgeZ = pTri->v[0].z - pTri->v[2].z;
    fNormX = fEdgeZ - fZero;
    fNormZ = fZero - fEdgeX;
    fDX = fX - pTri->v[2].x;
    fDZ = fZ - pTri->v[2].z;
    float fSide2 = fDZ * fNormZ + fDX * fNormX;
    if (fSide2 < 0.0f)
        return -1;

    return 0.0f != fSide0 && 0.0f != fSide1 && fSide2 != 0.0f;
}

// The CLAMP() of the grid indexes (lines 720 / 721 / 723 / 724): with an empty dimension the
// log, 0, and then the upper bound still applies (the index becomes count - 1, negative).
static int ClampGridIndex(int nValue, int nCount, int nLine)
{
    if (nCount - 1 >= 0)
    {
        if (nValue < 0)
            return 0;
    }
    else
    {
        NetEngineLog(0x2000001,
                     "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d", 0.0,
                     (double)nCount - 1.0, s_szRTNavMeshObjFile, nLine);
        nValue = 0;
    }
    if (nValue >= nCount - 1)
        nValue = nCount - 1;
    return nValue;
}

// sub_9B4D30
CRTNavCellTri* CRTNavMeshObj::FindEdgeCross(const Vector3* pFrom, CRTNavCellTri* pCell,
                                            Vector3* pTo, DWORD* pdwFlags, int nMode)
{
    int nMinX = (int)((pTo->x - m_fGridOriginX) / 100.0);
    int nMinZ = (int)((pTo->z - m_fGridOriginZ) / 100.0);
    float fFromZ = pFrom->z - m_fGridOriginZ;
    int nMaxX = (int)((pFrom->x - m_fGridOriginX) / 100.0);
    int nMaxZ = (int)(fFromZ / 100.0);
    nMinX = ClampGridIndex(nMinX, m_nGridWidth, 720);
    nMinZ = ClampGridIndex(nMinZ, m_nGridHeight, 721);
    nMaxX = ClampGridIndex(nMaxX, m_nGridWidth, 723);
    nMaxZ = ClampGridIndex(nMaxZ, m_nGridHeight, 724);
    if (nMinX > nMaxX)
    {
        int nSwap = nMinX;
        nMinX = nMaxX;
        nMaxX = nSwap;
    }
    if (nMinZ > nMaxZ)
    {
        int nSwap = nMinZ;
        nMinZ = nMaxZ;
        nMaxZ = nSwap;
    }

    SNavBuildRecord3C* pBest = NULL;
    float fBest = 0.0f;
    Point2D ptBest;
    Line2D segment;
    segment.p0.x = pTo->x;
    segment.p0.z = pTo->z;
    segment.p1.x = pFrom->x;
    segment.p1.z = pFrom->z;
    for (int z = nMinZ; z <= nMaxZ; ++z)
    {
        for (int x = nMinX; x <= nMaxX; ++x)
        {
            if (x < 0 || z < 0 || x >= m_nGridWidth || z >= m_nGridHeight)
                continue;
            size_t nIndex = (size_t)(x + z * m_nGridWidth);
            if (nIndex >= m_vecGrid.size())
                continue;
            std::vector<SNavObjGridEdge>& vecEdges = m_vecGrid[nIndex];
            for (std::vector<SNavObjGridEdge>::iterator it = vecEdges.begin();
                 it != vecEdges.end(); ++it)
            {
                SNavBuildRecord3C* pEdge = it->pEdge;
                if (pEdge->byKind & 0x10)
                    continue;
                pEdge->GetLine();
                Point2D ptHit;
                if (Line2D_Intersect(pEdge->GetLine(), &ptHit, &segment) != 2)
                    continue;
                float fDX = pTo->x - ptHit.x;
                float fDZ = pTo->z - ptHit.z;
                float fDist = fDZ * fDZ + fDX * fDX;
                if (!pBest || fBest > fDist)
                {
                    fBest = fDist;
                    pBest = pEdge;
                    ptBest = ptHit;
                }
            }
        }
    }
    if (!pBest)
        return pCell;

    CRTNavCellTri* pCell0 = pBest->GetCell(0);
    if (pBest->byUsed & 0xC0)
    {
        DWORD dwResult = DispatchEdgeEvent(pBest->byUsed & 0x3F, pBest->byUsed >> 6, -1,
                                           (int)pCell0->m_dw08);
        if (dwResult & 0x10000001)
        {
            *pdwFlags |= dwResult;
            return NULL;
        }
    }
    if (pBest->byKind & 0x80)
    {
        *pdwFlags |= 0x80;
        if (m_dwFlags98 & 8)
            *pdwFlags |= 0x100;
        g_vNavObjEdgeHit.x = ptBest.x;
        g_vNavObjEdgeHit.z = ptBest.z;
        pCell0->CalcHeight(&g_vNavObjEdgeHit);
    }
    if (pBest->byKind & 0x20)
        *pdwFlags |= 8;
    if ((pBest->byKind & 1) && nMode == 1)
    {
        const Vector3* pV0 = pBest->GetVertex(0);
        float fDX0 = pV0->x - ptBest.x;
        float fDZ0 = pBest->GetVertex(0)->z - ptBest.z;
        float fDist0 = fDZ0 * fDZ0 + fDX0 * fDX0;
        float fDX1 = pBest->GetVertex(1)->x - ptBest.x;
        float fDZ1 = pBest->GetVertex(1)->z - ptBest.z;
        float fDist1 = fDZ1 * fDZ1 + fDX1 * fDX1;
        const Vector3* pCorner = fDist1 <= fDist0 ? pBest->GetVertex(1) : pBest->GetVertex(0);
        // The vertex array element of the object mesh goes on after the position: two floats
        // +0C / +10 (an X-Z direction); its type comes with the builder (chunk 106).
        const float* pfCorner = (const float*)pCorner;
        float fStepX = pfCorner[3] * 0.01f;
        float fStepZ = 0.01f * pfCorner[4];
        pTo->x = ptBest.x + fStepX;
        pTo->z = ptBest.z + fStepZ;
        *pdwFlags |= 1;
        return pCell;
    }
    if (pCell0->m_by8B & 0xC0)
    {
        DWORD dwResult = DispatchEdgeEvent(pCell0->m_by8B & 0x3F, pCell0->m_by8B >> 6, -1,
                                           (int)pCell0->m_dw08);
        if (dwResult & 0x10000001)
        {
            *pdwFlags |= dwResult;
            return NULL;
        }
    }
    *pdwFlags |= 4;
    pCell0->StepToCenter(&ptBest);
    pTo->x = ptBest.x;
    pTo->z = ptBest.z;
    return pCell0;
}

// ---------------------------------------------------------------------------------------------
// Chunk 85

namespace
{

// The squared distances of the builder's corner checks: the differences and the sum are stored
// as float (the order of the products as in the binary), the limit is the double 0.0001.
inline float CornerDistSqXY(const Vector3* pA, const Vector3* pB)
{
    float fX = pA->x - pB->x;
    float fY = pA->y - pB->y;
    float fZ = pA->z - pB->z;
    float fDist = fX * fX + fY * fY + fZ * fZ;
    return fDist;
}

inline float CornerDistSqYX(const Vector3* pA, const Vector3* pB)
{
    float fX = pA->x - pB->x;
    float fY = pA->y - pB->y;
    float fZ = pA->z - pB->z;
    float fDist = fY * fY + fX * fX + fZ * fZ;
    return fDist;
}

// dbl_B45F28: the float 0.0001 widened to double (0.00009999999747378752).
const double NAV_CORNER_EPSILON = (double)0.0001f;

}  // namespace

// sub_9BA0E0
BOOL CRTNavMeshObj::IsEdgeUnique(const SNavBuildRecord3C* pEdge, int nVector, int nIndex)
{
    Vector3* pEdge0 = pEdge->GetVertex(0);
    Vector3* pEdge1 = pEdge->GetVertex(1);
    for (int nVec = 0; nVec < 2; ++nVec)
    {
        const std::vector<SNavBuildRecord3C>& vecEdge = m_avecEdge[nVec];
        int nPos = 0;
        for (std::vector<SNavBuildRecord3C>::const_iterator it = vecEdge.begin();
             it != vecEdge.end(); ++it, ++nPos)
        {
            if (nVector == nVec && nIndex == nPos)
                continue;
            Vector3* pOther0 = it->GetVertex(0);
            Vector3* pOther1 = it->GetVertex(1);
            if (CornerDistSqXY(pEdge0, pOther0) < NAV_CORNER_EPSILON
                && CornerDistSqYX(pEdge1, pOther1) < NAV_CORNER_EPSILON)
            {
                return FALSE;
            }
            if (CornerDistSqYX(pEdge0, pOther1) < NAV_CORNER_EPSILON
                && CornerDistSqYX(pEdge1, pOther0) < NAV_CORNER_EPSILON)
            {
                return FALSE;
            }
        }
    }
    return TRUE;
}

// sub_9B30B0. The vectors are emptied with erase(begin, end) as in the binary.
void CRTNavMeshObj::ResetForPool(int nValue)
{
    if (nValue)
        return;
    m_pLinkedMesh = NULL;
    m_vec14.erase(m_vec14.begin(), m_vec14.end());
    for (int i = 0; i < 2; ++i)
        m_avecEdge[i].erase(m_avecEdge[i].begin(), m_avecEdge[i].end());
    m_vecCell.erase(m_vecCell.begin(), m_vecCell.end());
    m_vecGrid.clear();
    m_vec74.erase(m_vec74.begin(), m_vec74.end());
    m_vecEvent.erase(m_vecEvent.begin(), m_vecEvent.end());
    m_by94 = 0;
    m_nType = 2;
}
