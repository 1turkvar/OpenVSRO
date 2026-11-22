#include "NavMesh_new/RTNavEdge.h"

#include <vector>

#include "NavMesh_new/RTNavEdgeGlobal.h"
#include "NavMesh_new/RTNavMeshTerrain.h"

// CRTNavCell::vf05 (0x9C1450): slots 5 and 6 share the body.
DWORD CRTNavCell::GetPlaceCell(const NavPlace* /*pPlace*/)
{
    return (DWORD)-1;
}

DWORD CRTNavCell::GetDungeonCellIndex(const NavPlace* /*pPlace*/)
{
    return (DWORD)-1;
}

// CRTNavEdgeInternal::vf07 (0x9C0A40). A cell index out of the vector throws (the checked index,
// STL_vector_Xran_312: at()); the NULL tests of the cell pointers are the binary's.
void CRTNavEdgeInternal::LinkCells()
{
    m_pCellA = &m_pMesh->m_vecCell.at(m_wCellA);
    if (m_pCellA)
    {
        m_pCellA->m_avecEdge[m_bySideA].push_back(this);
        ++m_pCellA->m_dwEdgeCount;
    }
    if ((m_byFlag30 & 3) == 0)
    {
        m_pCellB = &m_pMesh->m_vecCell.at(m_wCellB);
        if (m_pCellB)
        {
            m_pCellB->m_avecEdge[m_bySideB].push_back(this);
            ++m_pCellB->m_dwEdgeCount;
        }
    }
}

// sub_9C0BD0: a jump to slot 3 of the edge part +0x10 (the argument passes through).
int CRTNavEdge::CallNavEdgeSlot03(int nArg)
{
    NavEdge* pEdge = &m_NavEdge;
    return pEdge->Slot03(nArg);
}
