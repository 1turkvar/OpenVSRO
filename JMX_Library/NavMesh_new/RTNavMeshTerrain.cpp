#include "NavMesh_new/RTNavMeshTerrain.h"

#include <math.h>

#include "BSLib/BSDebug.h"
#include "NavMesh_new/RegionID.h"
#include "NavMesh_new/RTNavMeshDungeon.h"       // _SDunBlock
#include "NavMesh_new/RTNavMeshObj.h"

// RTNavMeshTerrain.cpp: the members of CRTNavMeshTerrain ported so far (the constructor,
// destructor and slots 2 .. 4 come with chunks 92 / 106 / 123).

static const char s_szRTNavMeshTerrainFile[] =
    "D:\\WORK2005\\Source\\JMX_Library\\NavMesh_new\\RTNavMeshTerrain.cpp";

// The side of a region (dbl_B45AD0) and of a tile (dbl_B45AC8 20.0, dbl_B45AD8 -20.0).
static const double NAVTERRAIN_REGION_SIZE = 1920.0;
static const double NAVTERRAIN_TILE_SIZE = 20.0;

BOOL CRTNavMeshTerrain::FindNearestObjectHit(const Vector3* pTo, const Vector3* pFrom,
                                             NavPlace* pOut, float* pfDist)
{
    BOOL bResult = FALSE;
    for (std::vector<SNavObjInstance*>::iterator it = m_vecObject.begin();
         it != m_vecObject.end(); ++it)
    {
        SNavObjInstance* pInst = *it;
        const Matrix44& matInv = pInst->m_matInvWorld;
        CRTNavMesh* pMesh = pInst->m_pMesh;
        if (pMesh->m_nType == 3)
            pMesh = pInst->m_pBlock->m_pNMO;
        Vector3 vFrom;
        vFrom.x = matInv._21 * pFrom->y + pFrom->x * matInv._11 + matInv._31 * pFrom->z
                + matInv._41;
        vFrom.y = matInv._22 * pFrom->y + matInv._12 * pFrom->x + matInv._32 * pFrom->z
                + matInv._42;
        vFrom.z = matInv._23 * pFrom->y + matInv._13 * pFrom->x + matInv._33 * pFrom->z
                + matInv._43;
        Vector3 vTo;
        vTo.x = matInv._21 * pTo->y + matInv._11 * pTo->x + matInv._31 * pTo->z + matInv._41;
        vTo.y = matInv._22 * pTo->y + matInv._12 * pTo->x + matInv._32 * pTo->z + matInv._42;
        vTo.z = matInv._23 * pTo->y + matInv._13 * pTo->x + matInv._33 * pTo->z + matInv._43;
        Vector3 vHit;
        CRTNavCellTri* pCell =
            static_cast<CRTNavMeshObj*>(pMesh)->FindNearestHit(&vHit, &vFrom, &vTo);
        if (!pCell)
            continue;
        // Back into region coordinates by m_matWorld.
        const Matrix44& mat = pInst->m_matWorld;
        Vector3 vWorld;
        vWorld.x = mat._31 * vHit.z + mat._11 * vHit.x + mat._21 * vHit.y + mat._41;
        vWorld.y = mat._22 * vHit.y + mat._12 * vHit.x + mat._32 * vHit.z + mat._42;
        vWorld.z = vHit.x * mat._13 + vHit.y * mat._23 + vHit.z * mat._33 + mat._43;
        float fDX = pFrom->x - vWorld.x;
        float fDY = pFrom->y - vWorld.y;
        float fDZ = pFrom->z - vWorld.z;
        float fDistSq = fDY * fDY + fDX * fDX + fDZ * fDZ;
        float fDist = (float)sqrt(fDistSq);
        if (fDist < *pfDist)
        {
            *pfDist = fDist;
            pOut->pos = vWorld;
            pOut->dw00 = (DWORD)pCell;
            bResult = TRUE;
        }
    }
    return bResult;
}

BOOL CRTNavMeshTerrain::FindHeight(Vector3* pPos)
{
    int nX = (int)(pPos->x / 20.0);
    int nZ = (int)(pPos->z / 20.0);
    int nIndex = nX + HEIGHT_COUNT * nZ;
    float fU = (float)((pPos->x - (double)nX * 20.0) / 20.0);
    float fV = (float)((pPos->z - (double)nZ * 20.0) / 20.0);
    float fH00 = m_afHeight[nIndex];
    float fH01 = m_afHeight[nIndex + HEIGHT_COUNT];
    float fH11 = m_afHeight[nIndex + HEIGHT_COUNT + 1];
    float fH10 = m_afHeight[nIndex + 1];
    double dU = fU;
    double dV = fV;
    double dA;
    double dB;
    if (nX % 2 == nZ % 2)
    {
        if (dV < dU)
        {
            dA = (1.0 - dU) * (fH00 - fH10);
            dB = dV * (fH11 - fH10) + fH10;
        }
        else
        {
            dB = dV * (fH01 - fH00) + fH00;
            dA = dU * (fH11 - fH01);
        }
    }
    else if (1.0 - dV < dU)
    {
        dA = (1.0 - dU) * (fH01 - fH11) + fH10;
        dB = dV * (fH11 - fH10);
    }
    else
    {
        dA = (1.0 - dU) * (fH00 - fH10);
        dB = dV * (fH01 - fH00) + fH10;
    }
    pPos->y = (float)(dA + dB);
    int nBlock = BLOCK_COUNT * (nZ / 16) + nX / 16;
    if ((m_abBlockFlag[nBlock] & 2) == 0)
        return 1;
    float fBlockHeight = m_afBlockHeight[nBlock];
    if (fBlockHeight > (double)pPos->y)
        pPos->y = fBlockHeight;
    return 1;
}

void* CRTNavMeshTerrain::LinkEdges(int nKind)
{
    if (nKind == 1)
    {
        for (std::vector<CRTNavEdgeInternal>::iterator it = m_vecEdgeInternal.begin();
             it != m_vecEdgeInternal.end(); ++it)
        {
            it->LinkCells();
        }
        return &m_vecEdgeInternal;
    }
    if (nKind == 0)
    {
        for (std::vector<CRTNavEdgeGlobal>::iterator it = m_vecEdgeGlobal.begin();
             it != m_vecEdgeGlobal.end(); ++it)
        {
            it->LinkCells();
        }
        return &m_vecEdgeGlobal;
    }
    return this;
}

DWORD CRTNavMeshTerrain::GetTileValue(const Vector3* pPos)
{
    int nIndex = (int)(pPos->x / -20.0) + TILE_COUNT * (int)(pPos->z / -20.0);
    return m_aTile[-nIndex].dwValue;
}

CRTNavCellQuad* CRTNavMeshTerrain::FindCell(Vector3* pPos)
{
    if (!(0.0 <= pPos->x) || !(pPos->x < NAVTERRAIN_REGION_SIZE))
        return NULL;
    if (!(0.0 <= pPos->z) || !(pPos->z < NAVTERRAIN_REGION_SIZE))
        return NULL;
    int nRow = (int)(pPos->z / -NAVTERRAIN_TILE_SIZE) * TILE_COUNT;
    int nIndex = (int)(pPos->x / NAVTERRAIN_TILE_SIZE) - nRow;
    WORD wCell = m_aTile[nIndex].wCell;
    if (FindHeight(pPos) == FALSE
        && !BSAssertDialog(385, s_szRTNavMeshTerrainFile, "if(FindHeight(vPos) == FALSE)"))
    {
        DebugBreak();
    }
    return &m_vecCell.at(wCell);
}

SNavObjInstance* CRTNavMeshTerrain::FindObject(DWORD dwID)
{
    for (std::vector<SNavObjInstance*>::iterator it = m_vecObject.begin();
         it != m_vecObject.end(); ++it)
    {
        SNavObjInstance* pObj = *it;
        if (dwID == (DWORD)(pObj->m_wIDLow | (pObj->m_wIDHigh << 16)))
            return pObj;
    }
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// NavPlace (RegionID.h)

// One index byte of the region (inc / dec byte ptr: no carry into the other index).
static void StepIndex(WORD* pwRegion, int nShift, int nStep)
{
    BYTE byIndex = (BYTE)((*pwRegion >> nShift) + nStep);
    *pwRegion = (WORD)((*pwRegion & ~(0xFF << nShift)) | (byIndex << nShift));
}

BOOL NavPlace::StepRegion()
{
    BOOL bStepped = FALSE;
    if (x >= 0.0)
    {
        if (x >= 1920.0)
        {
            StepIndex(&wRegionID, 0, 1);
            x = (float)(x - 1920.0);
            bStepped = TRUE;
        }
    }
    else
    {
        StepIndex(&wRegionID, 0, -1);
        x = (float)(x + 1920.0);
        bStepped = TRUE;
    }
    if (z >= 0.0)
    {
        if (z < 1920.0)
            return bStepped;
        z = (float)(z - 1920.0);
        StepIndex(&wRegionID, 8, 1);
        return TRUE;
    }
    z = (float)(1920.0 + z);
    StepIndex(&wRegionID, 8, -1);
    return TRUE;
}
