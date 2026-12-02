#include "CRTMeshDynamic.h"
#include <algorithm>

// CRTMeshDynamic : public CRTMesh. Adds a pooled std::vector of 24-byte dynamic-vertex records and keeps
// it in sync with the bound primitive. The vector's construction/teardown/resize/copy are the compiler's
// inlined std::vector operations (the originals call the shared out-of-line pool-vector helpers 0xC19E60
// resize, 0xC80420 assign-copy, 0xC12B50 erase-range, 0xC10300 element copy, 0x402AE0 deallocate); the
// real LVector<SCRTDynVertex>::Type member regenerates them, so none is hand-reconstructed here.

// 0x0C80590: the base CRTMesh ctor runs first (installing the vptr and seeding the base members); the
// m_dynVertices member then default-constructs empty; finally the derived ctor re-flags base m_flag1C to 1.
CRTMeshDynamic::CRTMeshDynamic()
{
    m_flag1C = 1;
}

// 0x0C804F0 (dtor body; slot-0 scalar-deleting thunk 0x0C80570). m_dynVertices clears and frees its storage
// here (compiler-generated member destruction), then ~CRTMesh runs and frees the base's owned buffers.
CRTMeshDynamic::~CRTMeshDynamic()
{
}

// 0x0C80690 (vftable slot 1): bind the primitive through the base, then refresh the dynamic-vertex copy.
// Returns 1 on success, 0 when no primitive was supplied (base Initialize returned 0).
int CRTMeshDynamic::Initialize(SMeshPrimitive* primitive)
{
    if ( !CRTMesh::Initialize(primitive) )
        return 0;

    RefreshDynamicVertices();
    return 1;
}

// 0x0C805F0: resize m_dynVertices to the primitive's current dynamic-vertex count and copy those records
// out of the primitive's dynamic-vertex vector (foreign primitive offset 0x244).
void CRTMeshDynamic::RefreshDynamicVertices()
{
    const SDynMeshPrimitive* primitive = reinterpret_cast<const SDynMeshPrimitive*>(m_primitive);
    const LVector<SCRTDynVertex>::Type& source = primitive->m_dynVertices;

    m_dynVertices.resize(source.size());
    std::copy(source.begin(), source.end(), m_dynVertices.begin());
}
