#include "SR_GameServer/RgnTerrain.h"

#include <algorithm>

#include "BSLib/BSDebug.h"
#include "ServerFramework/ServerDataExtern.h"   // LogPrintf
#include "ServerCommon/ReferenceData.h"         // RefRegionRow
#include "EngineCommon/EngineMath.h"                // Region_GetNeighborIndex
#include "SR_GameServer/GameServerExtern.h"        // g_pMap
#include "SR_GameServer/GObj.h"                    // Map_FindRegion

BS_IMPLEMENT_RUNTIME_CLASS(CRgnTerrain, NULL, NULL, &CRegion::classCRegion)

const int g_aRegionNeighborStep[8][2] =
{
    { -1, -1 }, { 0, -1 }, { 1, -1 },
    { -1,  0 },            { 1,  0 },
    { -1,  1 }, { 0,  1 }, { 1,  1 },
};

namespace
{

const int TERRAIN_BLOCKS = 6;

} // namespace

// ---------------------------------------------------------------------------------------------
// CRgnTerrain

CRgnTerrain::CRgnTerrain(WORD wServerIndex)
    : CRegion(wServerIndex)
{
    m_dw0C = 1;
    m_nType = 0;
    m_vecLinked.resize(8);
    std::fill(m_vecLinked.begin(), m_vecLinked.end(), (CRegion*)NULL);
}

BOOL CRgnTerrain::Initialize(const void* pRef, DWORD dwLayerCount)
{
    BOOL bResult = CRegion::Initialize(pRef, dwLayerCount);
    if (!bResult)
        return bResult;
    InitializeBlocks(dwLayerCount);
    return TRUE;
}

BOOL CRgnTerrain::InitializeBlocks(DWORD dwLayerCount)
{
    BOOL bResult = FALSE;
    for (int nZ = 0; nZ < TERRAIN_BLOCKS; ++nZ)
    {
        for (int nX = 0; nX < TERRAIN_BLOCKS; ++nX)
        {
            bResult = m_aBlock[nZ][nX].Initialize(this, MAKELONG(nZ, nX), (WORD)dwLayerCount);
        }
    }
    return bResult;
}

CMsgBlock* CRgnTerrain::FindBlock(GOBJ_PLACE place)
{
    double dX = place.x;
    double dZ = place.z;
    if (dX < 0.0 || dX >= 1920.0 || dZ < 0.0 || dZ >= 1920.0)
        BSAssertFail();
    UINT nX = (UINT)(int)(dX / 320.0);
    UINT nZ = (UINT)(int)(dZ / 320.0);
    if (nX > 5 || nZ >= 6)
        BSAssertFail();
    return &m_aBlock[0][0] + nZ * TERRAIN_BLOCKS + nX;
}

int CRgnTerrain::SendToLayer(WORD wLayerID, CMsg* pMsg)
{
    for (int nZ = 0; nZ < TERRAIN_BLOCKS; ++nZ)
    {
        for (int nX = 0; nX < TERRAIN_BLOCKS; ++nX)
            m_aBlock[nZ][nX].SendToLayerPCs(wLayerID, pMsg);
    }
    // The original returns what the last send leaves in eax (void here; 0).
    return 0;
}

DWORD CRgnTerrain::CollectBlocks(const DWORD* pdwWorldLayer, const GOBJ_PLACE* pPlace,
                                 float fRadius, MsgBlockVector* pOut)
{
    if (fRadius < 1.0f)
        fRadius = 1.0f;
    else if (fRadius >= 310.0f)
        fRadius = 310.0f;

    // The region of each point: x in the low byte, z in the high byte, one step over the edge.
    WORD wRegionID = pPlace->wRegionID;
    float fX0 = pPlace->x + -fRadius;
    float fZ0 = pPlace->z + -fRadius;
    int nLastZ = -100000000;
    for (int nRow = 0; nRow < 3; ++nRow)
    {
        int nLastX = -100000000;
        float fZ = (float)((double)nRow * fRadius + fZ0);
        BYTE byRegionZ;
        int nCellZ;
        if (fZ < 0.0f)
        {
            byRegionZ = (BYTE)(((const BYTE*)&pPlace->wRegionID)[1] - 1);
            nCellZ = 5;
        }
        else if (fZ >= 1920.0)
        {
            byRegionZ = (BYTE)(((const BYTE*)&pPlace->wRegionID)[1] + 1);
            nCellZ = 0;
        }
        else
        {
            byRegionZ = ((const BYTE*)&pPlace->wRegionID)[1];
            nCellZ = (int)(fZ / 320.0);
        }
        wRegionID = (WORD)((wRegionID & 0xFF) | (byRegionZ << 8));
        if (nCellZ == nLastZ)
            continue;

        for (int nCol = 0; nCol < 3; ++nCol)
        {
            float fX = (float)((double)nCol * fRadius + fX0);
            BYTE byRegionX;
            int nCellX;
            if (fX < 0.0f)
            {
                byRegionX = (BYTE)(((const BYTE*)&pPlace->wRegionID)[0] - 1);
                nCellX = 5;
            }
            else if (fX >= 1920.0)
            {
                byRegionX = (BYTE)(((const BYTE*)&pPlace->wRegionID)[0] + 1);
                nCellX = 0;
            }
            else
            {
                byRegionX = ((const BYTE*)&pPlace->wRegionID)[0];
                nCellX = (int)(fX / 320.0);
            }
            wRegionID = (WORD)((wRegionID & 0xFF00) | byRegionX);
            if (nCellX == nLastX)
                continue;

            if (!g_pMap)
                BSAssertFail();
            CRegion* pRegion = (CRegion*)Map_FindRegion((DWORD*)pdwWorldLayer, wRegionID);
            if (!pRegion || !pRegion->m_dw0C || !pRegion->IsActive())
                continue;
            if ((UINT)nCellX > 5 || (UINT)nCellZ > 5)
                continue;
            CMsgBlock* pBlock = pRegion->GetBlock(MAKELONG(nCellZ, nCellX));
            if (!pBlock)
                continue;
            pOut->push_back(pBlock);
            nLastX = nCellX;
        }
        nLastZ = nCellZ;
    }
    return 3;
}

BOOL CRgnTerrain::CreateNPCs(WORD wWorldLayer)
{
    return CreateRefNPCs(wWorldLayer);
}

CMsgBlock* CRgnTerrain::GetBlock(UINT nIndex)
{
    return &m_aBlock[0][0] + LOWORD(nIndex) * TERRAIN_BLOCKS + HIWORD(nIndex);
}

int CRgnTerrain::LinkRegion(CRegion* pRegion)
{
    if (pRegion->m_nType == -1)
        BSAssertFail();
    if (pRegion->m_nType != 0 && pRegion->m_nType != 1)
        return BSAssertFail();
    if (!pRegion->m_pRef)
        BSAssertFail();
    WORD wOther = *(const WORD*)pRegion->m_pRef;
    if (!m_pRef)
        BSAssertFail();
    WORD wThis = *(const WORD*)m_pRef;
    int nDX = (int)(wOther & 0xFF) - (int)(wThis & 0xFF);
    int nDZ = (int)(wOther >> 8) - (int)(wThis >> 8);
    UINT nDir = 0;
    while (nDX != g_aRegionNeighborStep[nDir][0] || nDZ != g_aRegionNeighborStep[nDir][1])
    {
        if ((int)++nDir >= 8)
            return BSAssertFail();
    }
    if (m_vecLinked[nDir])
        BSAssertFail();
    m_vecLinked[nDir] = pRegion;
    return (int)m_vecLinked.size();
}

DWORD CRgnTerrain::LinkNeighbours(const WORD* pwWorldLayer)
{
    // The result is what the last entry leaves in eax: the reference region for an empty one,
    // else the link's, the log's or the missing region's (NULL) value.
    DWORD dwResult = 0;
    for (int i = 0; i < 10; ++i)
    {
        const RefRegionRow* pRef = (const RefRegionRow*)m_pRef;
        dwResult = (DWORD)(DWORD_PTR)pRef;
        const RefRegionRow* pLinked = pRef->apLinkedRegion[i];
        if (!pLinked)
            continue;
        if (!g_pMap)
            BSAssertFail();
        CRegion* pRegion = (CRegion*)Map_FindRegion((DWORD*)pwWorldLayer, pLinked->wRegionID);
        dwResult = (DWORD)(DWORD_PTR)pRegion;
        if (pRegion)
        {
            dwResult = (DWORD)LinkRegion(pRegion);
        }
        else if (*pwWorldLayer == 1)
        {
            const BYTE* pbyThis = (const BYTE*)m_pRef;
            const BYTE* pbyLinked = (const BYTE*)pLinked;
            dwResult = (DWORD)LogPrintf(0x2000001, "LINK_REGION ERROR [(%d,%d) -> (%d,%d)]",
                                        pbyThis[0], pbyThis[1], pbyLinked[0], pbyLinked[1]);
        }
    }
    return dwResult;
}

CRegion* CRgnTerrain::GetNeighbourRegion(int nDir)
{
    if (nDir < 0 || nDir >= 9)
        BSAssertFail();
    if (nDir == 8)
        return this;
    return m_vecLinked[nDir];
}

CMsgBlock* CRgnTerrain::GetNeighbourBlock(int nZ, int nX)
{
    int nCellZ = (nZ + 6) % 6;
    int nCellX = (nX + 6) % 6;
    int nDir = Region_GetNeighborIndex((nX + 6) / 6 - 1, (nZ + 6) / 6 - 1);
    CRegion* pRegion = GetNeighbourRegion(nDir);
    if (!pRegion || !pRegion->m_dw0C)
        return NULL;
    if (pRegion->m_nType == -1)
        BSAssertFail();
    if (pRegion->m_nType != 0 && pRegion->m_nType != 1)
        return NULL;
    return pRegion->GetBlock(MAKELONG(nCellZ, nCellX));
}

void CRgnTerrain::BuildBlocks()
{
    for (int nZ = 0; nZ < TERRAIN_BLOCKS; ++nZ)
    {
        for (int nX = 0; nX < TERRAIN_BLOCKS; ++nX)
        {
            CMsgBlockTerrain* pBlock = &m_aBlock[nZ][nX];
            DWORD dwID = pBlock->m_dwID;
            for (int nDir = 0; nDir < 8; ++nDir)
            {
                CMsgBlock* pNeighbour = GetNeighbourBlock(
                    LOWORD(dwID) + g_aRegionNeighborStep[nDir][1],
                    HIWORD(dwID) + g_aRegionNeighborStep[nDir][0]);
                if (pNeighbour)
                    pBlock->Link(pNeighbour);
            }
        }
    }
}

DWORD CRgnTerrain::BuildBlockDiffs()
{
    for (int nZ = 0; nZ < TERRAIN_BLOCKS; ++nZ)
    {
        for (int nX = 0; nX < TERRAIN_BLOCKS; ++nX)
            m_aBlock[nZ][nX].BuildDiffs();
    }
    // The original returns what the last BuildDiffs leaves in eax (void here; 0).
    return 0;
}
