#include "NavMesh_new/RTNavEdgeGlobal.h"
#include "NavMesh_new/RTNavEdge.h"             // CRTNavCellQuad

#include <math.h>

// Obj::GetField_0x30
BYTE CRTNavEdge::GetFlag30()
{
    return m_byFlag30;
}

// Obj::FieldPtr_0x14
NavEdgeLine* CRTNavEdge::GetMember14()
{
    return &m_NavEdge.m_Line;
}

// Obj::SetField_0x30
BYTE CRTNavEdge::SetFlag30(BYTE byValue)
{
    m_byFlag30 = byValue;
    return byValue;
}

// sub_9A76D0. The x87 compares: fEpsilon < fDist gives 2; otherwise -fEpsilon > fDist gives 1
// (an unordered compare gives 0).
int NavEdgeLine::Classify(const Point2D* pPoint, float fEpsilon)
{
    if (!bNormal)
        ComputeNormal();
    float fDX = pPoint->x - line.p0.x;
    float fDZ = pPoint->z - line.p0.z;
    float fDist = normal.z * fDZ + normal.x * fDX;
    if (fEpsilon < fDist)
        return 2;
    return (-fEpsilon > fDist) ? 1 : 0;
}

// sub_9A7750
void NavEdgeLine::ComputeNormal()
{
    normal.x = line.p1.x - line.p0.x;
    normal.z = line.p1.z - line.p0.z;
    Normalize(&normal);
    float fX = normal.z;
    normal.z = -normal.x;
    normal.x = fX;
    bNormal = true;
}

// sub_9A77A0
void NavEdgeLine::Normalize(Point2D* pv)
{
    float fLenSq = pv->z * pv->z + pv->x * pv->x;
    float fLen = (float)sqrt(fLenSq);
    double dInv = 0.0;
    if (fLen > 0.0)
        dInv = 1.0 / fLen;
    float fInv = (float)dInv;
    pv->x = pv->x * fInv;
    pv->z = fInv * pv->z;
}

// sub_9A7870
int CRTNavEdge::Classify(const Point2D* pPoint, float fEpsilon)
{
    return m_NavEdge.m_Line.Classify(pPoint, fEpsilon);
}

// sub_9A7810
BOOL CRTNavEdge::IsBorder()
{
    return (m_byFlag30 & 3) != 0;
}

// sub_9A7820: through the vftable of the edge part (a NavEdgeGlobal in CRTNavEdgeGlobal).
int CRTNavEdge::IsGlobal()
{
    NavEdge* pEdge = &m_NavEdge;
    return pEdge->IsGlobal();
}

// sub_9A7890
int CRTNavEdge::IsInternal()
{
    NavEdge* pEdge = &m_NavEdge;
    return pEdge->IsInternal();
}

// 0x9A7320 (ReturnConst_2_2)
BYTE CRTNavCellQuad::Slot07()
{
    return 2;
}
