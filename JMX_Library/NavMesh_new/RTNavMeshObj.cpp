#include "NavMesh_new/RTNavMeshObj.h"

#include <math.h>
#include <string.h>

#include "BSLib/BSDebug.h"
#include "BSNet/NetEngineLog.h"                 // NetEngineLog (the CLAMP() log)
#include "GFXFileManager/GFXFileManager.h"
#include "GFXFileManager/JArchiveFm.h"
#include "NavMesh_new/MapLoader.h"              // CMapLoader::FindDirection, g_pMapLoader
#include "NavMesh_new/RegionManagerBody.h"      // DispatchZoneEvent, g_pRegionManager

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

// sub_9B6750 (in the RTNavMeshObj.cpp range; declared with CRTNavCellTri)
BOOL CRTNavCellTri::IsFree() const
{
    return !m_w20 && !m_by8B;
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
// The edge collapse of the builder (sub_9B6DE0, chunk 106b). One function in the binary; the
// phases are split into the Collapse* members below in the binary's order. Every container
// access is a checked one there (at(), checked iterators); at() is kept where the binary
// checks an index. All vertex addresses stay valid through the pass: m_vecVertex is cleared and
// resized to fewer elements (its storage stays), so the address keys of mapVFindID still name
// the slots the edges and cells point at.

static const DWORD NAV_NO_ID = (DWORD)-1;

// sub_9B6DE0
int CRTNavMeshObj::CollapseEdges()
{
    SNavCollapseState state;
    CollapseLinkVertices(&state);
    CollapsePickMerges(&state);
    int nRemoved = CollapseRebuildVertices(&state);
    if (!nRemoved)
        return 0;
    std::vector<SNavEdgeIdData> EdgeIdDatas;
    CollapseRebuildEdges(&state, &EdgeIdDatas);
    CollapseRebuildCells(&state, &EdgeIdDatas);
    CollapseRelinkCells();
    return nRemoved;
}

void CRTNavMeshObj::CollapseLinkVertices(SNavCollapseState* pState)
{
    DWORD dwVID = 0;
    for (std::vector<SNavObjVertex>::iterator it = m_vecVertex.begin(); it != m_vecVertex.end();
         ++it, ++dwVID)
    {
        pState->mapVFindID.insert(std::make_pair((DWORD)&*it, dwVID));
        pState->mapVLinks.insert(std::make_pair(dwVID, SNavVertexLinks()));
    }

    for (int nVec = 0; nVec < 2; ++nVec)
    {
        DWORD dwEdgeID = 0;
        for (std::vector<SNavBuildRecord3C>::iterator it = m_avecEdge[nVec].begin();
             it != m_avecEdge[nVec].end(); ++it, ++dwEdgeID)
        {
            Vector3* pV1 = it->GetVertex(1);
            Vector3* pV0 = it->GetVertex(0);
            std::map<DWORD, DWORD>::iterator itFindID1 = pState->mapVFindID.find((DWORD)pV0);
            std::map<DWORD, DWORD>::iterator itFindID2 = pState->mapVFindID.find((DWORD)pV1);
            if (itFindID1 == pState->mapVFindID.end()
                && !BSAssertDialog(2097, s_szRTNavMeshObjFile, "itFindID1 != mapVFindID.end()"))
            {
                DebugBreak();
            }
            if (itFindID2 == pState->mapVFindID.end()
                && !BSAssertDialog(2098, s_szRTNavMeshObjFile, "itFindID2 != mapVFindID.end()"))
            {
                DebugBreak();
            }
            DWORD dwVID1 = itFindID1->second;
            DWORD dwVID2 = itFindID2->second;
            std::map<DWORD, SNavVertexLinks>::iterator itVData1 = pState->mapVLinks.find(dwVID1);
            std::map<DWORD, SNavVertexLinks>::iterator itVData2 = pState->mapVLinks.find(dwVID2);
            if (itVData1 == pState->mapVLinks.end()
                && !BSAssertDialog(2105, s_szRTNavMeshObjFile, "itVData1 != mapVLinks.end()"))
            {
                DebugBreak();
            }
            if (itVData2 == pState->mapVLinks.end()
                && !BSAssertDialog(2106, s_szRTNavMeshObjFile, "itVData2 != mapVLinks.end()"))
            {
                DebugBreak();
            }
            SNavVertexLinks& VData1 = itVData1->second;
            SNavVertexLinks& VData2 = itVData2->second;
            switch (nVec)
            {
            case 0:
                VData1.dwOutEdgeIDs.push_back(dwEdgeID);
                VData2.dwOutEdgeIDs.push_back(dwEdgeID);
                break;
            case 1:
                VData1.dwInEdgeIDs.push_back(dwEdgeID);
                VData2.dwInEdgeIDs.push_back(dwEdgeID);
                pState->mapEdgeID.insert(std::make_pair((DWORD)&*it, dwEdgeID));
                break;
            default:
                if (!BSAssertDialog(2124, s_szRTNavMeshObjFile, "NULL"))
                    DebugBreak();
                break;
            }
        }
    }

    DWORD dwCellID = 0;
    for (std::vector<CRTNavCellTri>::iterator it = m_vecCell.begin(); it != m_vecCell.end();
         ++it, ++dwCellID)
    {
        Vector3* pV1 = it->GetVertex(1);
        Vector3* pV2 = it->GetVertex(2);
        Vector3* pV0 = it->GetVertex(0);
        std::map<DWORD, DWORD>::iterator itFindID1 = pState->mapVFindID.find((DWORD)pV0);
        std::map<DWORD, DWORD>::iterator itFindID2 = pState->mapVFindID.find((DWORD)pV1);
        std::map<DWORD, DWORD>::iterator itFindID3 = pState->mapVFindID.find((DWORD)pV2);
        if (itFindID1 == pState->mapVFindID.end()
            && !BSAssertDialog(2144, s_szRTNavMeshObjFile, "itFindID1 != mapVFindID.end()"))
        {
            DebugBreak();
        }
        if (itFindID2 == pState->mapVFindID.end()
            && !BSAssertDialog(2145, s_szRTNavMeshObjFile, "itFindID2 != mapVFindID.end()"))
        {
            DebugBreak();
        }
        if (itFindID3 == pState->mapVFindID.end()
            && !BSAssertDialog(2146, s_szRTNavMeshObjFile, "itFindID3 != mapVFindID.end()"))
        {
            DebugBreak();
        }
        DWORD dwVID1 = itFindID1->second;
        DWORD dwVID2 = itFindID2->second;
        DWORD dwVID3 = itFindID3->second;
        std::map<DWORD, SNavVertexLinks>::iterator itVData1 = pState->mapVLinks.find(dwVID1);
        std::map<DWORD, SNavVertexLinks>::iterator itVData2 = pState->mapVLinks.find(dwVID2);
        std::map<DWORD, SNavVertexLinks>::iterator itVData3 = pState->mapVLinks.find(dwVID3);
        if (itVData1 == pState->mapVLinks.end()
            && !BSAssertDialog(2155, s_szRTNavMeshObjFile, "itVData1 != mapVLinks.end()"))
        {
            DebugBreak();
        }
        if (itVData2 == pState->mapVLinks.end()
            && !BSAssertDialog(2156, s_szRTNavMeshObjFile, "itVData2 != mapVLinks.end()"))
        {
            DebugBreak();
        }
        if (itVData3 == pState->mapVLinks.end()
            && !BSAssertDialog(2157, s_szRTNavMeshObjFile, "itVData3 != mapVLinks.end()"))
        {
            DebugBreak();
        }
        SNavVertexLinks& VData1 = itVData1->second;
        SNavVertexLinks& VData2 = itVData2->second;
        SNavVertexLinks& VData3 = itVData3->second;
        VData1.dwCellIDs.push_back(dwCellID);
        VData2.dwCellIDs.push_back(dwCellID);
        VData3.dwCellIDs.push_back(dwCellID);
        pState->mapCellID.insert(std::make_pair((DWORD)&*it, dwCellID));
    }
}

void CRTNavMeshObj::CollapsePickMerges(SNavCollapseState* pState)
{
    // The movable vertices: no outline edge, at least one inner edge, every inner edge free and
    // at least one cell, every one free.
    DWORD dwVID = 0;
    for (std::vector<SNavObjVertex>::iterator it = m_vecVertex.begin(); it != m_vecVertex.end();
         ++it, ++dwVID)
    {
        std::map<DWORD, SNavVertexLinks>::iterator itVData = pState->mapVLinks.find(dwVID);
        if (itVData == pState->mapVLinks.end()
            && !BSAssertDialog(2179, s_szRTNavMeshObjFile, "itVData != mapVLinks.end()"))
        {
            DebugBreak();
        }
        const SNavVertexLinks& VLinkData = itVData->second;
        if (VLinkData.dwOutEdgeIDs.size() || !VLinkData.dwInEdgeIDs.size())
            continue;
        BOOL bFree = TRUE;
        for (std::vector<DWORD>::const_iterator itEdge = VLinkData.dwInEdgeIDs.begin();
             itEdge != VLinkData.dwInEdgeIDs.end(); ++itEdge)
        {
            if (!m_avecEdge[1].at(*itEdge).IsFree())
            {
                bFree = FALSE;
                break;
            }
        }
        if (!bFree || !VLinkData.dwCellIDs.size())
            continue;
        for (std::vector<DWORD>::const_iterator itCell = VLinkData.dwCellIDs.begin();
             itCell != VLinkData.dwCellIDs.end(); ++itCell)
        {
            if (!m_vecCell.at(*itCell).IsFree())
            {
                bFree = FALSE;
                break;
            }
        }
        if (bFree)
            pState->mapMerge.insert(std::make_pair(dwVID, NAV_NO_ID));
    }

    // In key order: the partner of a vertex that has none yet.
    for (std::map<DWORD, DWORD>::iterator itMerge = pState->mapMerge.begin();
         itMerge != pState->mapMerge.end(); ++itMerge)
    {
        DWORD dwVIndex = itMerge->first;
        if (itMerge->second != NAV_NO_ID)
            continue;
        std::map<DWORD, SNavVertexLinks>::iterator itFind = pState->mapVLinks.find(dwVIndex);
        if (itFind == pState->mapVLinks.end()
            && !BSAssertDialog(2244, s_szRTNavMeshObjFile, "itFind != mapVLinks.end()"))
        {
            DebugBreak();
        }
        SNavVertexLinks& VLinkData = itFind->second;
        if (!VLinkData.dwInEdgeIDs.size()
            && !BSAssertDialog(2247, s_szRTNavMeshObjFile, "VLinkData.dwInEdgeIDs.size() > 0"))
        {
            DebugBreak();
        }
        Vector3* pV = &m_vecVertex.at(dwVIndex).vPos;
        float fMinDistSq = 0.0f;
        DWORD dwMinEdgeID = NAV_NO_ID;
        DWORD dwMergeVIndex = NAV_NO_ID;
        for (std::vector<DWORD>::iterator itEdge = VLinkData.dwInEdgeIDs.begin();
             itEdge != VLinkData.dwInEdgeIDs.end(); ++itEdge)
        {
            DWORD dwEdgeID = *itEdge;
            SNavBuildRecord3C* pEdge = &m_avecEdge[1].at(dwEdgeID);
            Vector3* pV2 = pEdge->GetVertex(0);
            if (pV2 == pV)
                pV2 = pEdge->GetVertex(1);
            std::map<DWORD, DWORD>::iterator itFindID = pState->mapVFindID.find((DWORD)pV2);
            if (itFindID == pState->mapVFindID.end()
                && !BSAssertDialog(2265, s_szRTNavMeshObjFile, "itFindID != mapVFindID.end()"))
            {
                DebugBreak();
            }
            DWORD dwVIndex2 = itFindID->second;
            std::map<DWORD, DWORD>::iterator itMerge2 = pState->mapMerge.find(dwVIndex2);
            if (itMerge2 == pState->mapMerge.end() || itMerge2->second != NAV_NO_ID)
                continue;

            // The middle of the edge (the sums stored as float, then * 0.5).
            float fSumX = pV2->x + pV->x;
            float fSumY = pV2->y + pV->y;
            float fSumZ = pV2->z + pV->z;
            Vector3 vMid;
            vMid.x = (float)(fSumX * 0.5);
            vMid.y = (float)(fSumY * 0.5);
            vMid.z = (float)(fSumZ * 0.5);

            std::map<DWORD, SNavVertexLinks>::iterator itFindV2 =
                pState->mapVLinks.find(dwVIndex2);
            if (itFindV2 == pState->mapVLinks.end()
                && !BSAssertDialog(2285, s_szRTNavMeshObjFile, "itFindV2 != mapVLinks.end()"))
            {
                DebugBreak();
            }
            SNavVertexLinks& LinkEdges2 = itFindV2->second;
            if (!LinkEdges2.dwInEdgeIDs.size()
                && !BSAssertDialog(2288, s_szRTNavMeshObjFile,
                                   "LinkEdges2.dwInEdgeIDs.size() > 0"))
            {
                DebugBreak();
            }
            if (!NavBuild_CollapseKeepsOrientation(&m_vecCell, &VLinkData.dwCellIDs, pEdge,
                                                   &vMid)
                || !NavBuild_CollapseKeepsOrientation(&m_vecCell, &LinkEdges2.dwCellIDs, pEdge,
                                                      &vMid)
                || !NavBuild_MoveKeepsMinAngles(&m_vecCell, &VLinkData.dwCellIDs, pEdge, pV,
                                                &vMid)
                || !NavBuild_MoveKeepsMinAngles(&m_vecCell, &LinkEdges2.dwCellIDs, pEdge, pV2,
                                                &vMid)
                || !NavBuild_CanCollapseEdge(&m_avecEdge[1], &m_avecEdge[0],
                                             &VLinkData.dwInEdgeIDs, pEdge, &vMid)
                || !NavBuild_CanCollapseEdge(&m_avecEdge[1], &m_avecEdge[0],
                                             &LinkEdges2.dwInEdgeIDs, pEdge, &vMid))
            {
                continue;
            }
            float fDX = pV->x - pV2->x;
            float fDY = pV->y - pV2->y;
            float fDZ = pV->z - pV2->z;
            float fDistSq = fDX * fDX + fDY * fDY + fDZ * fDZ;
            // fucom / fcom: a NaN is neither 0 nor below the minimum.
            if (fMinDistSq == 0.0f || fDistSq < fMinDistSq)
            {
                fMinDistSq = fDistSq;
                dwMinEdgeID = dwEdgeID;
                dwMergeVIndex = dwVIndex2;
            }
        }
        if (dwMinEdgeID == NAV_NO_ID)
            continue;

        // Both vertices move to the middle and name each other.
        Vector3* pV2 = &m_vecVertex.at(dwMergeVIndex).vPos;
        float fSumX = pV->x + pV2->x;
        float fSumY = pV2->y + pV->y;
        float fSumZ = pV2->z + pV->z;
        Vector3 vMid;
        vMid.x = (float)(fSumX * 0.5);
        vMid.y = (float)(fSumY * 0.5);
        vMid.z = (float)(fSumZ * 0.5);
        *pV2 = vMid;
        *pV = vMid;
        itMerge->second = dwMergeVIndex;
        std::map<DWORD, DWORD>::iterator itFindV2 = pState->mapMerge.find(dwMergeVIndex);
        if (itFindV2->second != NAV_NO_ID
            && !BSAssertDialog(2339, s_szRTNavMeshObjFile, "(*itFindV2).second == -1"))
        {
            DebugBreak();
        }
        itFindV2->second = dwVIndex;
    }
}

int CRTNavMeshObj::CollapseRebuildVertices(SNavCollapseState* pState)
{
    // The count is taken at the start of the binary's function (nothing changes it before).
    pState->VNewMapsV.resize(m_vecVertex.size());
    std::vector<SNavObjVertex> vecNewVertex;
    DWORD dwVID = 0;
    for (std::vector<SNavObjVertex>::iterator it = m_vecVertex.begin(); it != m_vecVertex.end();
         ++it, ++dwVID)
    {
        std::map<DWORD, DWORD>::iterator itFind = pState->mapMerge.find(dwVID);
        if (itFind != pState->mapMerge.end())
        {
            DWORD dwMergeVIndex = itFind->second;
            if (dwVID == dwMergeVIndex
                && !BSAssertDialog(2370, s_szRTNavMeshObjFile, "dwVID != dwMergeVIndex"))
            {
                DebugBreak();
            }
            // The partner with the lower index keeps the vertex (unsigned: -1 keeps it too).
            if (dwVID > dwMergeVIndex)
            {
                DWORD dwNewIndex = pState->VNewMapsV.at(dwMergeVIndex);
                pState->VNewMapsV.at(dwVID) = dwNewIndex;
                continue;
            }
        }
        DWORD dwNewIndex = (DWORD)vecNewVertex.size();
        pState->VNewMapsV.at(dwVID) = dwNewIndex;
        vecNewVertex.push_back(*it);
    }

    int nRemoved = (int)m_vecVertex.size() - (int)vecNewVertex.size();
    if (!nRemoved)
        return 0;
    m_vecVertex.erase(m_vecVertex.begin(), m_vecVertex.end());
    // The binary passes an uninitialised SNavObjVertex as the fill value (sub_9BB2A0); every
    // element is overwritten below.
    m_vecVertex.resize(vecNewVertex.size());
    DWORD dwIndex = 0;
    for (std::vector<SNavObjVertex>::iterator it = vecNewVertex.begin();
         it != vecNewVertex.end(); ++it, ++dwIndex)
    {
        m_vecVertex.at(dwIndex) = *it;
    }
    vecNewVertex.erase(vecNewVertex.begin(), vecNewVertex.end());
    return nRemoved;
}

void CRTNavMeshObj::CollapseRebuildEdges(SNavCollapseState* pState,
                                         std::vector<SNavEdgeIdData>* pEdgeIdDatas)
{
    SNavEdgeIdData zero = { { 0, 0 }, 0 };
    pEdgeIdDatas->resize(m_avecEdge[1].size(), zero);
    for (int nVec = 0; nVec < 2; ++nVec)
    {
        DWORD dwEdgeID = 0;
        for (std::vector<SNavBuildRecord3C>::iterator it = m_avecEdge[nVec].begin();
             it != m_avecEdge[nVec].end(); ++it, ++dwEdgeID)
        {
            Vector3* pV1 = it->GetVertex(1);
            Vector3* pV0 = it->GetVertex(0);
            std::map<DWORD, DWORD>::iterator itFind1 = pState->mapVFindID.find((DWORD)pV0);
            std::map<DWORD, DWORD>::iterator itFind2 = pState->mapVFindID.find((DWORD)pV1);
            if (itFind1 == pState->mapVFindID.end()
                && !BSAssertDialog(2414, s_szRTNavMeshObjFile, "itFind1 != mapVFindID.end()"))
            {
                DebugBreak();
            }
            if (itFind2 == pState->mapVFindID.end()
                && !BSAssertDialog(2415, s_szRTNavMeshObjFile, "itFind2 != mapVFindID.end()"))
            {
                DebugBreak();
            }
            if (itFind1->second >= pState->VNewMapsV.size()
                && !BSAssertDialog(2417, s_szRTNavMeshObjFile,
                                   "(*itFind1).second < VNewMapsV.size()"))
            {
                DebugBreak();
            }
            if (itFind2->second >= pState->VNewMapsV.size()
                && !BSAssertDialog(2418, s_szRTNavMeshObjFile,
                                   "(*itFind2).second < VNewMapsV.size()"))
            {
                DebugBreak();
            }
            DWORD dwNewV0 = pState->VNewMapsV.at(itFind1->second);
            DWORD dwNewV1 = pState->VNewMapsV.at(itFind2->second);
            if (nVec == 1)
            {
                pEdgeIdDatas->at(dwEdgeID).adwVertex[0] = dwNewV0;
                pEdgeIdDatas->at(dwEdgeID).adwVertex[1] = dwNewV1;
                pEdgeIdDatas->at(dwEdgeID).dwNewIndex = NAV_NO_ID;
            }
            SNavObjVertex* pVertex0 = &m_vecVertex.at(dwNewV0);
            SNavObjVertex* pVertex1 = &m_vecVertex.at(dwNewV1);
            it->SetVertices(&pVertex0->vPos, &pVertex1->vPos);
        }
    }

    // The inner edges again: the collapsed ones (both corners one vertex) and the second of two
    // with the same corners (either way round) are left out.
    std::vector<SNavBuildRecord3C> vecEdgeCopy;
    vecEdgeCopy.resize(m_avecEdge[1].size());
    DWORD dwIndex = 0;
    for (std::vector<SNavBuildRecord3C>::iterator it = m_avecEdge[1].begin();
         it != m_avecEdge[1].end(); ++it, ++dwIndex)
    {
        vecEdgeCopy.at(dwIndex) = *it;
    }
    m_avecEdge[1].erase(m_avecEdge[1].begin(), m_avecEdge[1].end());
    dwIndex = 0;
    for (std::vector<SNavEdgeIdData>::iterator it = pEdgeIdDatas->begin();
         it != pEdgeIdDatas->end(); ++it, ++dwIndex)
    {
        DWORD dwV0 = it->adwVertex[0];
        DWORD dwV1 = it->adwVertex[1];
        if (dwV0 == dwV1)
        {
            it->dwNewIndex = NAV_NO_ID;
            continue;
        }
        const SNavEdgeIdData* pSame = NULL;
        for (DWORD dwPrev = 0; dwPrev < dwIndex; ++dwPrev)
        {
            const SNavEdgeIdData& prev = pEdgeIdDatas->at(dwPrev);
            if (prev.dwNewIndex != NAV_NO_ID
                && ((dwV0 == prev.adwVertex[0] && dwV1 == prev.adwVertex[1])
                    || (dwV0 == prev.adwVertex[1] && dwV1 == prev.adwVertex[0])))
            {
                pSame = &prev;
                break;
            }
        }
        if (pSame)
        {
            it->dwNewIndex = pSame->dwNewIndex;
            continue;
        }
        it->dwNewIndex = (DWORD)m_avecEdge[1].size();
        m_avecEdge[1].push_back(vecEdgeCopy.at(dwIndex));
    }
    vecEdgeCopy.erase(vecEdgeCopy.begin(), vecEdgeCopy.end());
}

void CRTNavMeshObj::CollapseRebuildCells(SNavCollapseState* pState,
                                         const std::vector<SNavEdgeIdData>* pEdgeIdDatas)
{
    std::vector<SNavCellIdData> CellIdDatas;
    SNavCellIdData zero;
    memset(&zero, 0, sizeof(zero));
    CellIdDatas.resize(m_vecCell.size(), zero);
    std::vector<CRTNavCellTri> vecCellCopy;
    vecCellCopy.resize(m_vecCell.size());

    DWORD dwCellID = 0;
    for (std::vector<CRTNavCellTri>::iterator itCell = m_vecCell.begin();
         itCell != m_vecCell.end(); ++itCell, ++dwCellID)
    {
        Vector3* pV1 = itCell->GetVertex(1);
        Vector3* pV2 = itCell->GetVertex(2);
        Vector3* pV0 = itCell->GetVertex(0);
        std::map<DWORD, DWORD>::iterator itFind1 = pState->mapVFindID.find((DWORD)pV0);
        std::map<DWORD, DWORD>::iterator itFind2 = pState->mapVFindID.find((DWORD)pV1);
        std::map<DWORD, DWORD>::iterator itFind3 = pState->mapVFindID.find((DWORD)pV2);
        if (itFind1 == pState->mapVFindID.end()
            && !BSAssertDialog(2520, s_szRTNavMeshObjFile, "itFind1 != mapVFindID.end()"))
        {
            DebugBreak();
        }
        if (itFind2 == pState->mapVFindID.end()
            && !BSAssertDialog(2521, s_szRTNavMeshObjFile, "itFind2 != mapVFindID.end()"))
        {
            DebugBreak();
        }
        if (itFind3 == pState->mapVFindID.end()
            && !BSAssertDialog(2522, s_szRTNavMeshObjFile, "itFind3 != mapVFindID.end()"))
        {
            DebugBreak();
        }
        if (itFind1->second >= pState->VNewMapsV.size()
            && !BSAssertDialog(2524, s_szRTNavMeshObjFile,
                               "(*itFind1).second < VNewMapsV.size()"))
        {
            DebugBreak();
        }
        if (itFind2->second >= pState->VNewMapsV.size()
            && !BSAssertDialog(2525, s_szRTNavMeshObjFile,
                               "(*itFind2).second < VNewMapsV.size()"))
        {
            DebugBreak();
        }
        if (itFind3->second >= pState->VNewMapsV.size()
            && !BSAssertDialog(2526, s_szRTNavMeshObjFile,
                               "(*itFind3).second < VNewMapsV.size()"))
        {
            DebugBreak();
        }
        DWORD dwNewV0 = pState->VNewMapsV.at(itFind1->second);
        DWORD dwNewV1 = pState->VNewMapsV.at(itFind2->second);
        DWORD dwNewV2 = pState->VNewMapsV.at(itFind3->second);
        SNavCellIdData& data = CellIdDatas.at(dwCellID);
        data.adwVertex[0] = dwNewV0;
        data.adwVertex[1] = dwNewV1;
        data.adwVertex[2] = dwNewV2;
        data.dwNewIndex = NAV_NO_ID;
        data.byOuter = 0;
        SNavObjVertex* pVertex0 = &m_vecVertex.at(dwNewV0);
        SNavObjVertex* pVertex1 = &m_vecVertex.at(dwNewV1);
        SNavObjVertex* pVertex2 = &m_vecVertex.at(dwNewV2);
        itCell->SetVertices(&pVertex0->vPos, &pVertex1->vPos, &pVertex2->vPos);

        // The sides: an inner edge takes its rebuilt address (0 when it collapsed); a side not
        // in mapEdgeID (an outline edge) keeps its value and marks the cell.
        DWORD adwSide[3];
        for (int nSide = 0; nSide < 3; ++nSide)
        {
            adwSide[nSide] = itCell->GetSideValue(nSide);
            DWORD dwNewEdge = NAV_NO_ID;
            std::map<DWORD, DWORD>::iterator itFind = pState->mapEdgeID.find(adwSide[nSide]);
            if (itFind == pState->mapEdgeID.end())
            {
                data.byOuter = 1;
            }
            else
            {
                if (itFind->second >= pEdgeIdDatas->size()
                    && !BSAssertDialog(2562, s_szRTNavMeshObjFile,
                                       "(*itFind).second < EdgeIdDatas.size()"))
                {
                    DebugBreak();
                }
                dwNewEdge = pEdgeIdDatas->at(itFind->second).dwNewIndex;
                if (dwNewEdge == NAV_NO_ID)
                    adwSide[nSide] = 0;
                else
                    adwSide[nSide] = (DWORD)&m_avecEdge[1].at(dwNewEdge);
            }
            data.adwEdge[nSide] = dwNewEdge;
        }
        itCell->SetSides(adwSide[0], adwSide[1], adwSide[2]);
        vecCellCopy.at(dwCellID) = *itCell;
    }

    // The cells again: a marked cell is always kept; another one only with three different
    // inner edges and three different corners, and not when an earlier kept cell has the same
    // corners (NavBuild_SameCorners, see BUG(GS-1970)).
    m_vecCell.clear();
    dwCellID = 0;
    for (std::vector<SNavCellIdData>::iterator it = CellIdDatas.begin();
         it != CellIdDatas.end(); ++it, ++dwCellID)
    {
        if (!it->byOuter)
        {
            DWORD dwE0 = it->adwEdge[0];
            DWORD dwE1 = it->adwEdge[1];
            DWORD dwE2 = it->adwEdge[2];
            if (dwE0 == NAV_NO_ID || dwE1 == NAV_NO_ID || dwE2 == NAV_NO_ID || dwE0 == dwE1
                || dwE1 == dwE2 || dwE2 == dwE0)
            {
                continue;
            }
            DWORD dwV0 = it->adwVertex[0];
            DWORD dwV1 = it->adwVertex[1];
            DWORD dwV2 = it->adwVertex[2];
            if (dwV0 == NAV_NO_ID || dwV0 == dwV1 || dwV1 == dwV2 || dwV2 == dwV0)
                continue;
            const SNavCellIdData* pSame = NULL;
            for (DWORD dwPrev = 0; dwPrev < dwCellID; ++dwPrev)
            {
                const SNavCellIdData& prev = CellIdDatas.at(dwPrev);
                if (prev.dwNewIndex != NAV_NO_ID
                    && NavBuild_SameCorners(prev.adwVertex[0], prev.adwVertex[1],
                                            prev.adwVertex[2], dwV0, dwV1, dwV2))
                {
                    pSame = &prev;
                    break;
                }
            }
            if (pSame)
            {
                it->dwNewIndex = pSame->dwNewIndex;
                continue;
            }
        }
        it->dwNewIndex = (DWORD)m_vecCell.size();
        m_vecCell.push_back(vecCellCopy.at(dwCellID));
    }
    vecCellCopy.clear();
}

void CRTNavMeshObj::CollapseRelinkCells()
{
    for (int nVec = 0; nVec < 2; ++nVec)
    {
        for (std::vector<SNavBuildRecord3C>::iterator it = m_avecEdge[nVec].begin();
             it != m_avecEdge[nVec].end(); ++it)
        {
            it->SetCells(NULL, NULL);
        }
    }

    DWORD dwCellID = 0;
    for (std::vector<CRTNavCellTri>::iterator itCell = m_vecCell.begin();
         itCell != m_vecCell.end(); ++itCell, ++dwCellID)
    {
        // CGObj::SetField_0x8 (cell in eax, value in ecx; a shared setter body): the index.
        itCell->m_dw08 = dwCellID;
        for (int nSide = 0; nSide < 3; ++nSide)
        {
            // A side of a kept cell is an edge (a 0 side, a collapsed edge, only in a cell with
            // an outline side, which the merge rules exclude; the binary would crash there).
            SNavBuildRecord3C* pEdge = (SNavBuildRecord3C*)itCell->GetSideValue(nSide);
            CRTNavCellTri* pCell1 = pEdge->GetCell(0);
            CRTNavCellTri* pCell2 = pEdge->GetCell(1);
            if (!pCell1)
            {
                pEdge->SetCells(&*itCell, pCell2);
            }
            else
            {
                if (pCell2 && !BSAssertDialog(2681, s_szRTNavMeshObjFile, "pCell2 == NULL"))
                    DebugBreak();
                pEdge->SetCells(pCell1, &*itCell);
            }
        }
    }

    for (int nVec = 0; nVec < 2; ++nVec)
    {
        for (std::vector<SNavBuildRecord3C>::iterator it = m_avecEdge[nVec].begin();
             it != m_avecEdge[nVec].end(); ++it)
        {
            if (nVec == 0)
            {
                if (it->GetCellCount() != 1
                    && !BSAssertDialog(2699, s_szRTNavMeshObjFile,
                                       "edge.GetLinkedCellCount() == 1"))
                {
                    DebugBreak();
                }
            }
            else if (nVec == 1)
            {
                if (it->GetCellCount() != 2
                    && !BSAssertDialog(2703, s_szRTNavMeshObjFile,
                                       "edge.GetLinkedCellCount() == 2"))
                {
                    DebugBreak();
                }
            }
        }
    }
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
    int nMinX = (int)((pTo->x - m_Grid.fOriginX) / 100.0);
    int nMinZ = (int)((pTo->z - m_Grid.fOriginZ) / 100.0);
    float fFromZ = pFrom->z - m_Grid.fOriginZ;
    int nMaxX = (int)((pFrom->x - m_Grid.fOriginX) / 100.0);
    int nMaxZ = (int)(fFromZ / 100.0);
    nMinX = ClampGridIndex(nMinX, m_Grid.nWidth, 720);
    nMinZ = ClampGridIndex(nMinZ, m_Grid.nHeight, 721);
    nMaxX = ClampGridIndex(nMaxX, m_Grid.nWidth, 723);
    nMaxZ = ClampGridIndex(nMaxZ, m_Grid.nHeight, 724);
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
            if (x < 0 || z < 0 || x >= m_Grid.nWidth || z >= m_Grid.nHeight)
                continue;
            size_t nIndex = (size_t)(x + z * m_Grid.nWidth);
            if (nIndex >= m_Grid.vecCell.size())
                continue;
            std::vector<SNavObjGridEdge>& vecEdges = m_Grid.vecCell[nIndex];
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
    m_vecVertex.erase(m_vecVertex.begin(), m_vecVertex.end());
    for (int i = 0; i < 2; ++i)
        m_avecEdge[i].erase(m_avecEdge[i].begin(), m_avecEdge[i].end());
    m_vecCell.erase(m_vecCell.begin(), m_vecCell.end());
    m_Grid.vecCell.clear();
    m_vecEventName.erase(m_vecEventName.begin(), m_vecEventName.end());
    m_vecEvent.erase(m_vecEvent.begin(), m_vecEvent.end());
    m_by94 = 0;
    m_nType = 2;
}

// ---------------------------------------------------------------------------------------------
// Construction (chunk 106)

// 0x9B2E10
CRTNavMeshObj::CRTNavMeshObj()
{
    m_nType = 2;
    m_by94 = 0;
    m_dwFlags98 = 0;
}

// 0x9B2F20. The members are then destroyed in reverse order (event entries, names, grid, cells,
// edges, vertices) and the base.
CRTNavMeshObj::~CRTNavMeshObj()
{
    m_pLinkedMesh = NULL;
    m_vecVertex.clear();
    for (int i = 0; i < 2; ++i)
        m_avecEdge[i].clear();
    m_vecCell.clear();
    m_Grid.vecCell.clear();
}

// ---------------------------------------------------------------------------------------------
// Events

// sub_9B4CD0
DWORD CRTNavMeshObj::DispatchEdgeEvent(BYTE byIndex, BYTE byKind, int nA, int nB)
{
    SNavCallBack2* pInfo = m_vecEvent.at(byIndex);
    if ((byKind & 1) && nA < nB)
        return CRegionManagerBody::DispatchZoneEvent(pInfo, 1);
    if ((byKind & 2) && nA > nB)
        return CRegionManagerBody::DispatchZoneEvent(pInfo, 0);
    return 0;
}

// sub_9B49E0. The binary walks the vectors with checked iterators.
BOOL CRTNavMeshObj::HasEdgeEvents()
{
    for (int i = 0; i < 2; ++i)
    {
        for (std::vector<SNavBuildRecord3C>::iterator it = m_avecEdge[i].begin();
             it != m_avecEdge[i].end(); ++it)
        {
            if (it->byUsed)
                return TRUE;
        }
    }
    return FALSE;
}

// sub_9B4A40
BOOL CRTNavMeshObj::HasCellEvents()
{
    for (std::vector<CRTNavCellTri>::iterator it = m_vecCell.begin(); it != m_vecCell.end();
         ++it)
    {
        if (it->m_by8B)
            return TRUE;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// Saving

namespace
{

// The index of a corner in the vertex vector (the byte distance divided by 20, as an int).
inline WORD VertexIndex(const Vector3* pPos, const SNavObjVertex* pFirst)
{
    return (WORD)(((const BYTE*)pPos - (const BYTE*)pFirst) / (int)sizeof(SNavObjVertex));
}

#pragma pack(push, 1)
// The record of a cell (8 bytes) and of an edge (9 bytes) as Save writes them.
struct SNavObjCellRecord
{
    WORD    awVertex[3];
    WORD    w20;
};

struct SNavObjEdgeRecord
{
    WORD    awVertex[2];
    WORD    awCell[2];
    BYTE    byKind;
};
#pragma pack(pop)

}  // namespace

// sub_9B3480
void SNavObjGrid::Save(CJArchiveFm* pArchive) const
{
    pArchive->WriteValue(fOriginX);
    pArchive->WriteValue(fOriginZ);
    pArchive->WriteValue(nWidth);
    pArchive->WriteValue(nHeight);
    pArchive->WriteValue((int)vecCell.size());
    for (std::vector<std::vector<SNavObjGridEdge> >::const_iterator itCell = vecCell.begin();
         itCell != vecCell.end(); ++itCell)
    {
        pArchive->WriteValue((int)itCell->size());
        for (std::vector<SNavObjGridEdge>::const_iterator it = itCell->begin();
             it != itCell->end(); ++it)
        {
            pArchive->WriteValue(it->w04);
        }
    }
}

// sub_9B43B0. The elements are read through checked iterators / at() as in the binary.
int CRTNavMeshObj::Save(SNavObjFileHeader* pHeader, CJArchiveFm* pArchive, CMapLoader* pLoader)
{
    if (HasEdgeEvents())
        pHeader->dwFlags |= 1;
    else
        pHeader->dwFlags &= ~1;
    if (HasCellEvents())
        pHeader->dwFlags |= 2;
    else
        pHeader->dwFlags &= ~2;
    if (m_vecEventName.size())
        pHeader->dwFlags |= 4;
    else
        pHeader->dwFlags &= ~4;

    pArchive->WriteValue((int)m_vecVertex.size());
    for (std::vector<SNavObjVertex>::iterator it = m_vecVertex.begin(); it != m_vecVertex.end();
         ++it)
    {
        BYTE byDir = pLoader->FindDirection(it->afDir);
        pArchive->WriteValue(it->vPos);
        pArchive->WriteValue(byDir);
    }

    int nCellCount = (int)m_vecCell.size();
    pArchive->WriteValue(nCellCount);
    const SNavObjVertex* pFirst = &m_vecVertex.at(0);
    char byEvent = 0;
    for (int i = 0; i < nCellCount; ++i)
    {
        CRTNavCellTri& cell = m_vecCell.at(i);
        SNavObjCellRecord record;
        record.awVertex[0] = VertexIndex(cell.GetVertex(0), pFirst);
        record.awVertex[1] = VertexIndex(cell.GetVertex(1), pFirst);
        record.awVertex[2] = VertexIndex(cell.GetVertex(2), pFirst);
        record.w20 = cell.m_w20;
        pArchive->Write((const char*)&record, sizeof(record));
        if (pHeader->dwFlags & 2)
        {
            byEvent = (char)cell.m_by8B;
            pArchive->Write(&byEvent, 1);
        }
    }

    for (int nVec = 0; nVec < 2; ++nVec)
    {
        std::vector<SNavBuildRecord3C>& vecEdge = m_avecEdge[nVec];
        pArchive->WriteValue((int)vecEdge.size());
        for (std::vector<SNavBuildRecord3C>::iterator it = vecEdge.begin(); it != vecEdge.end();
             ++it)
        {
            SNavObjEdgeRecord record;
            record.awVertex[0] = VertexIndex(it->GetVertex(0), pFirst);
            record.awVertex[1] = VertexIndex(it->GetVertex(1), pFirst);
            CRTNavCellTri* pCell1 = it->GetCell(1);
            record.awCell[0] = (WORD)it->GetCell(0)->m_dw08;
            record.awCell[1] = pCell1 ? (WORD)pCell1->m_dw08 : 0xFFFF;
            record.byKind = it->byKind;
            pArchive->Write((const char*)&record, sizeof(record));
            if (pHeader->dwFlags & 1)
            {
                byEvent = (char)it->byUsed;
                pArchive->Write(&byEvent, 1);
            }
        }
    }

    if (pHeader->dwFlags & 4)
    {
        if (g_pRegionManager->GetMemberC4()
            && !BSAssertDialog(457, s_szRTNavMeshObjFile, "REGIONMGR.IsEnableRegist() == FALSE"))
        {
            DebugBreak();
        }
        pArchive->WriteValue((int)m_vecEventName.size());
        for (std::vector<std::string>::iterator it = m_vecEventName.begin();
             it != m_vecEventName.end(); ++it)
        {
            const char* pszName = it->c_str();
            int nLength = lstrlenA(pszName);
            pArchive->Write((const char*)&nLength, 4);
            pArchive->Write(pszName, nLength);
        }
    }
    m_Grid.Save(pArchive);
    return 1;
}

// sub_9BA770
BOOL CRTNavMeshObj::SaveFile(CRTNavMeshObj* pMesh, IGFXFileManager* pFileManager,
                             const char* pszPath)
{
    if (!pMesh)
        return FALSE;
    CJArchiveFm arRead;
    CJArchiveFm arWrite;
    if (!pFileManager->OpenArchive(&arRead, pszPath, GENERIC_READ, 0))
        return FALSE;

    SNavObjFileHeader header;
    memset(&header, 0, sizeof(header));
    strcpy(header.szSignature, "JMXVBMS 0110");
    arRead.Read((char*)&header, sizeof(header));
    arRead.Flush();
    arRead.m_pFileManager->Seek(arRead.m_hFile, 0, FILE_BEGIN);
    char* pKeep = (char*)::operator new(header.dwKeepSize);
    if (header.dwKeepSize)
        arRead.Read(pKeep, header.dwKeepSize);
    if (arRead.m_hFile != INVALID_HANDLE_VALUE)
    {
        arRead.Flush();
        arRead.m_pFileManager->Close(arRead.m_hFile);
    }
    arRead.m_hFile = INVALID_HANDLE_VALUE;

    if (!pFileManager->OpenArchive(&arWrite, pszPath, GENERIC_WRITE, 0))
    {
        // BUG(GS-3310): the kept bytes (pKeep) are not freed on this path.
        return FALSE;
    }
    arWrite.Write(pKeep, header.dwKeepSize);
    ::operator delete(pKeep);
    pMesh->Save(&header, &arWrite, g_pMapLoader);
    arWrite.Flush();
    arWrite.m_pFileManager->Seek(arWrite.m_hFile, 0, FILE_BEGIN);
    arWrite.Write((const char*)&header, sizeof(header));
    if (arWrite.m_hFile != INVALID_HANDLE_VALUE)
    {
        arWrite.Flush();
        arWrite.m_pFileManager->Close(arWrite.m_hFile);
    }
    arWrite.m_hFile = INVALID_HANDLE_VALUE;
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// Checks of the builder

namespace
{

// flt_B45DF8 / dbl_B45DF0
const float NAV_MIN_EDGE_LENGTH = 0.01f;
const double NAV_MIN_CORNER_ANGLE = 0.0001745329;

}  // namespace

// sub_9B9EF0. The compares are x87 "below" tests: a NaN does not fail them.
BOOL CRTNavMeshObj::IsGoodTriangle(const Vector3* pC, const Vector3* pB, const Vector3* pA)
{
    if (pB->x == pA->x && pB->y == pA->y && pB->z == pA->z)
        return FALSE;
    if (pA->x == pB->x && pA->y == pB->y && pA->z == pB->z)
        return FALSE;
    if (Vector3::IsEqual(pA, pC))
        return FALSE;

    Vector3 vAB;                            // B - A
    vAB.x = pB->x - pA->x;
    vAB.y = pB->y - pA->y;
    vAB.z = pB->z - pA->z;
    Vector3 vBA;
    vBA.x = -vAB.x;
    vBA.y = -vAB.y;
    vBA.z = -vAB.z;
    Vector3 vBC;                            // C - B
    vBC.x = pC->x - pB->x;
    vBC.y = pC->y - pB->y;
    vBC.z = pC->z - pB->z;
    Vector3 vCB;
    vCB.x = -vBC.x;
    vCB.y = -vBC.y;
    vCB.z = -vBC.z;
    Vector3 vCA;                            // A - C
    vCA.x = pA->x - pC->x;
    vCA.y = pA->y - pC->y;
    vCA.z = pA->z - pC->z;
    Vector3 vAC;
    vAC.x = -vCA.x;
    vAC.y = -vCA.y;
    vAC.z = -vCA.z;

    float fLengthSq = vAB.x * vAB.x + vAB.y * vAB.y + vAB.z * vAB.z;
    if (sqrt(fLengthSq) < NAV_MIN_EDGE_LENGTH)
        return FALSE;
    if (vBC.Length() < NAV_MIN_EDGE_LENGTH)
        return FALSE;
    if (vCA.Length() < NAV_MIN_EDGE_LENGTH)
        return FALSE;
    if (Vector3::Angle(&vAC, &vAB) < NAV_MIN_CORNER_ANGLE)
        return FALSE;
    if (Vector3::Angle(&vBC, &vBA) < NAV_MIN_CORNER_ANGLE)
        return FALSE;
    if (Vector3::Angle(&vCB, &vCA) < NAV_MIN_CORNER_ANGLE)
        return FALSE;
    return TRUE;
}

// sub_9BA300. The vertices and cells are read through checked iterators / at().
BOOL CRTNavMeshObj::Validate()
{
    int nVertexCount = (int)m_vecVertex.size();
    for (std::vector<CRTNavCellTri>::iterator itCell = m_vecCell.begin();
         itCell != m_vecCell.end(); ++itCell)
    {
        Vector3* pV0 = itCell->GetVertex(0);
        Vector3* pV1 = itCell->GetVertex(1);
        Vector3* pV2 = itCell->GetVertex(2);
        Vector3 v0 = *pV0;
        Vector3 v1 = *pV1;
        Vector3 v2 = *pV2;
        if (!IsGoodTriangle(&v2, &v1, &v0))
            return FALSE;
        NavTriangle tri;
        tri.v[0] = v0;
        tri.v[1] = v1;
        tri.v[2] = v2;
        tri.ComputePlane();
        for (int i = 0; i < nVertexCount; ++i)
        {
            SNavObjVertex& vertex = m_vecVertex.at(i);
            if (pV0 == &vertex.vPos || pV1 == &vertex.vPos || pV2 == &vertex.vPos)
                continue;
            Vector3 vPos = vertex.vPos;
            Vector3 vTop;
            vTop.x = vPos.x;
            vTop.y = 100000.0f;
            vTop.z = vPos.z;
            Vector3 vBottom;
            vBottom.x = vPos.x;
            vBottom.y = -100000.0f;
            vBottom.z = vPos.z;
            Vector3 vHit;
            if (tri.IntersectSegment(&vHit, &vTop, &vBottom))
            {
                float fX = vHit.x - vPos.x;
                float fY = vHit.y - vPos.y;
                float fZ = vHit.z - vPos.z;
                float fDistSq = fY * fY + fX * fX + fZ * fZ;
                if (fDistSq < 25.0)
                    return FALSE;
            }
        }
    }

    for (int nVec = 0; nVec < 2; ++nVec)
    {
        int nIndex = 0;
        for (std::vector<SNavBuildRecord3C>::iterator it = m_avecEdge[nVec].begin();
             it != m_avecEdge[nVec].end(); ++it, ++nIndex)
        {
            if (!IsEdgeUnique(&*it, nVec, nIndex))
                return FALSE;
        }
    }

    int nCellCount = (int)m_vecCell.size();
    for (int i = 0; i < nCellCount; ++i)
    {
        CRTNavCellTri& cell = m_vecCell.at(i);
        for (int nSide = 0; nSide < 3; ++nSide)
        {
            if (!cell.GetSideValue(nSide))
                return FALSE;
        }
    }
    int nEdgeCount = (int)m_avecEdge[0].size() + (int)m_avecEdge[1].size();
    return nCellCount > 0 && nEdgeCount > 0 && (int)m_vecVertex.size() > 0;
}

// sub_9B62C0
int CRTNavMeshObj::Simplify()
{
    if (!Validate())
        return -1;
    int nTotal = 0;
    int nPass = 0;
    for (;;)
    {
        int nCollapsed = CollapseEdges();
        if (nCollapsed <= 0)
        {
            if (nCollapsed)
                return -1;
            break;
        }
        ++nPass;
        nTotal += nCollapsed;
        if (nPass >= 999)
            break;
    }
    if (Validate())
        return nTotal;
    return -1;
}
