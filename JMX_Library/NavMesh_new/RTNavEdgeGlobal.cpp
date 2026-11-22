#include "NavMesh_new/RTNavEdgeGlobal.h"

// Obj::GetField_0x30
BYTE CRTNavEdge::GetFlag30()
{
    return m_byFlag30;
}

// Obj::FieldPtr_0x14
void* CRTNavEdge::GetMember14()
{
    return m_ab14;
}

// Obj::SetField_0x30
BYTE CRTNavEdge::SetFlag30(BYTE byValue)
{
    m_byFlag30 = byValue;
    return byValue;
}
