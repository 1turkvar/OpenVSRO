#include "SR_GameServer/RgnObject.h"

#include <algorithm>

#include "BSLib/BSDebug.h"
#include "SR_GameServer/GameServerExtern.h"        // g_pMap
#include "SR_GameServer/GameWorldExtern.h"         // g_pRegionManager
#include "SR_GameServer/GObj.h"                    // Map_FindRegion
#include "NavMesh_new/RegionManagerBody.h"

BS_IMPLEMENT_RUNTIME_CLASS(CRgnObject, NULL, NULL, &CRegion::classCRegion)

// ---------------------------------------------------------------------------------------------
// CRgnObject

CRgnObject::CRgnObject(WORD wRegionID)
    : CRegion(wRegionID)
{
    m_pNav = NULL;
    m_dw0C = 1;
    m_nType = 2;
    m_pCellTable = NULL;
}

CRgnObject::~CRgnObject()
{
    m_pCellTable = NULL;
}

BOOL CRgnObject::Initialize(const void* pRef, DWORD dwLayerCount)
{
    if (!CRegion::Initialize(pRef, dwLayerCount))
        return FALSE;
    const WORD* pwRegionID = (const WORD*)pRef;
    if (!(*pwRegionID & 0x8000))
        BSAssertFail();
    m_pNav = g_pRegionManager->GetRegionNav(*pwRegionID);
    if (!m_pNav)
    {
        BSAssertFail();
        return FALSE;
    }
    UINT nCells = NavRegion_GetCellCount(m_pNav);
    if (!nCells)
        BSAssertFail();
    m_vecBlock.resize(nCells);
    for (UINT i = 0; i < nCells; ++i)
    {
        if (!m_vecBlock[i].Initialize(this, i, (WORD)dwLayerCount))
            return FALSE;
    }
    return TRUE;
}

CMsgBlock* CRgnObject::FindBlock(GOBJ_PLACE place)
{
    if (!(place.wRegionID & 0x8000))
        BSAssertFail();
    int nCell = NavCell_GetCellIndex((void*)place.dw00, &place);
    if (nCell < 0 || (UINT)nCell >= m_vecBlock.size())
        return NULL;
    return &m_vecBlock[nCell];
}

int CRgnObject::SendToLayer(WORD wLayerID, CMsg* pMsg)
{
    int nCount = (int)m_vecBlock.size();
    for (int i = 0; i < nCount; ++i)
        m_vecBlock[i].SendToLayerPCs(wLayerID, pMsg);
    // The original returns what the last send leaves in eax (void here; 0).
    return 0;
}

DWORD CRgnObject::CollectBlocks(const DWORD* /*pdwWorldLayer*/, const GOBJ_PLACE* pPlace,
                                float /*fRadius*/, MsgBlockVector* pOut)
{
    if (!pPlace->dw00)
        BSAssertFail();
    if ((short)pPlace->wRegionID >= 0)
        BSAssertFail();
    DWORD dwCell = (DWORD)NavCell_GetCellIndex((void*)pPlace->dw00, pPlace);
    if (dwCell & 0x80000000)
        return dwCell;
    DWORD dwCount = (DWORD)m_vecBlock.size();
    // BUG(GS-931): a cell index equal to the block count passes the test; the checked index
    // below then throws std::out_of_range.
    if (dwCell > dwCount)
        return dwCount;
    CMsgBlockObject* pBlock = &m_vecBlock[dwCell];
    if (!pBlock)
        return BSAssertFail();
    pOut->push_back(pBlock);
    return pBlock->CollectObjectRegionBlocks(pOut);
}

BOOL CRgnObject::CreateNPCs(WORD wWorldLayer)
{
    return CreateRefNPCs(wWorldLayer);
}

CMsgBlock* CRgnObject::GetBlock(UINT nIndex)
{
    if (nIndex >= m_vecBlock.size())
        return NULL;
    return &m_vecBlock[nIndex];
}

void* CRgnObject::GetCellData(UINT nRow, UINT nColumn)
{
    if (!m_pCellTable)
    {
        BSAssertFail();
        return NULL;
    }
    std::vector<RGN_CELL_ROW*>& vecRow = m_pCellTable->vecRow;
    if (nRow < vecRow.size() && vecRow[nRow])
    {
        RGN_CELL_ROW* pRow = vecRow[nRow];
        if (nColumn < pRow->dwCount && pRow->pItems)
            return pRow->pItems + 12 * nColumn;
    }
    BSAssertFail();
    return NULL;
}

int CRgnObject::LinkRegion(CRegion* pRegion)
{
    if (std::find(m_vecLinked.begin(), m_vecLinked.end(), pRegion) == m_vecLinked.end())
    {
        m_vecLinked.push_back(pRegion);
        // The original returns what push_back leaves in eax (0 here).
        return 0;
    }
    if (pRegion->m_nType == -1)
        BSAssertFail();
    if ((DWORD)pRegion->m_nType >= 2)
        return BSAssertFail();
    return pRegion->m_nType;
}

DWORD CRgnObject::LinkNeighbours(const WORD* pwWorldLayer)
{
    if (!m_pRef || !m_pNav)
        BSAssertFail();
    for (UINT i = 0; i < m_vecBlock.size(); ++i)
    {
        if (!NavRegion_IsCellLinked(m_pNav, i))
            continue;
        const BYTE* pLink = NavRegion_GetCellLink(m_pNav, i);
        if (!pLink)
            continue;
        if (!g_pMap)
            BSAssertFail();
        CRegion* pRegion = (CRegion*)Map_FindRegion((DWORD*)pwWorldLayer, *(const WORD*)pLink);
        if (pRegion)
            LinkRegion(pRegion);
        else if (*pwWorldLayer == 1)
            BSAssertFail();
    }
    return (DWORD)m_vecBlock.size();
}

void CRgnObject::BuildBlocks()
{
    std::vector<UINT> vecLinkedCell;
    for (UINT i = 0; i < m_vecBlock.size(); ++i)
    {
        if (NavRegion_IsCellLinked(m_pNav, i) == 1)
            vecLinkedCell.push_back(i);
        CMsgBlockObject* pBlock = &m_vecBlock[i];
        std::vector<int> vecNeighbour;
        NavRegion_GetNeighbourCells(m_pNav, i, &vecNeighbour);
        for (UINT k = 0; k < vecNeighbour.size(); ++k)
        {
            int nCell = vecNeighbour[k];
            if (nCell < 0 || (UINT)nCell >= m_vecBlock.size())
                BSAssertFail();
            pBlock->Link(&m_vecBlock[nCell]);
        }
    }

    for (std::vector<UINT>::iterator it = vecLinkedCell.begin(); it != vecLinkedCell.end(); ++it)
    {
        const BYTE* pLink = NavRegion_GetCellLink(m_pNav, *it);
        if (!pLink)
            continue;
        DWORD dwWorldLayer = 0x00010001;
        if (!g_pMap)
            BSAssertFail();
        CRegion* pTerrain = (CRegion*)Map_FindRegion(&dwWorldLayer, *(const WORD*)pLink);
        // A missing region is used after the assert like in the original.
        if (!pTerrain || pTerrain->m_nType)
            BSAssertFail();
        GOBJ_PLACE place;
        place.dw00 = 0;
        place.dw04 = 0;
        place.wRegionID = *(const WORD*)pLink;
        place.w0A = 0;          // the original leaves the stack's high WORD here
        place.x = *(const float*)(pLink + 8);
        place.y = *(const float*)(pLink + 12);
        place.z = *(const float*)(pLink + 16);
        CMsgBlockTerrain* pTerrainBlock = static_cast<CMsgBlockTerrain*>(
            pTerrain->FindBlock(place));
        if (!pTerrainBlock)
        {
            BSAssertFail();
            continue;
        }
        CMsgBlockObject* pBlock = &m_vecBlock[*it];
        pTerrainBlock->LinkObjectBlock(pBlock);
        // 0x538270 (the folded vector search IDA names Party::HasMember).
        if (std::find(pBlock->m_vecLinked.begin(), pBlock->m_vecLinked.end(), pTerrainBlock) ==
            pBlock->m_vecLinked.end())
        {
            BSAssertFail();
        }
    }
}

DWORD CRgnObject::BuildBlockDiffs()
{
    for (UINT i = 0; i < m_vecBlock.size(); ++i)
        m_vecBlock[i].BuildDiffs();
    return (DWORD)m_vecBlock.size();
}
