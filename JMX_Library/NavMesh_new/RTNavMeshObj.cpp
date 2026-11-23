#include "NavMesh_new/RTNavMeshObj.h"

#include <math.h>

#include "BSLib/BSDebug.h"

static const char s_szRTNavMeshObjFile[] =
    "D:\\WORK2005\\Source\\JMX_Library\\NavMesh_new\\RTNavMeshObj.cpp";

// In the binary linked in the RTNavCellTri.cpp range (0x9C0050).
SNavBuildRecord3C::SNavBuildRecord3C()
{
    by34 = 0;
    adw0C[2] = 0;
    apVertex[0] = NULL;
    apVertex[1] = NULL;
    adw0C[0] = 0;
    adw0C[1] = 0;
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
