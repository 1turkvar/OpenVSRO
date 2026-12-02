#include "CPrimMesh.h"
#include "GFXFileManager/JArchiveFm.h"   // real CJArchiveFm reader (ReadValue/WriteValue); pulls IFileManager

// Foreign callees resolved through the sro_client coverage index (house style: named typed externs at
// their original address; the real symbols resolve at the final client link; this TU compiles into the
// client lib only). The two embedded sub-objects are foreign classes not yet ported, so their ctors are
// externed at their addresses and the real CPrimMesh::CPrimMesh constructs them in place. The archive
// reader is the ported CJArchiveFm; base behaviour reuses the real CPrim:: methods.
extern void* CPrimMesh_MeshBlock_Construct(void* self);    // 0xC1ABF0 MeshBlock::MeshBlock
extern void* CPrimMesh_GeoSubBlock_Construct(void* self);  // 0xC1AB90 GeoSubBlock::GeoSubBlock

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC1B600 (runs from AllocPrimMesh / g_poolPrimMesh.New())
CPrimMesh::CPrimMesh()
{
    // Base CPrim::CPrim() has installed the IPrim/CPrim chain and left m_name / m_elements empty with
    // m_formatType = 0xFFFF. The CPrimMesh vftable is installed by the compiler. All LString / LVector
    // members below default-construct empty (their proxy words untouched, as the original). Re-select the
    // format selector and seed the geometry defaults the original writes in-line (field-init 0xC1B430).
    m_formatType = 1;             // .bms selector ("JMXVBMS 0110")
    m_field38    = -1;

    m_field3C  = 0;
    m_field40  = 0;
    m_field7C  = 0;

    m_field100 = 0;
    m_f104     = 0.0f;
    m_f108     = 0.0f;
    m_f10C     = 1.0f;
    m_gravity  = 9.8000002f;
    m_f114     = 1.0f;
    m_f118     = 0.0f;
    m_friction = 0.94999999f;
    m_field120 = 2;

    // Inverted bounding box so the first vertex expands it in every axis.
    m_boundMinX = m_boundMinY = m_boundMinZ =  9.9999997e37f;
    m_boundMaxX = m_boundMaxY = m_boundMaxZ = -9.9999997e37f;

    // Construct the two foreign sub-objects in place (the original ctor runs their ctors at +0x13C /
    // +0x204; the eh-vector-constructor over the single GeoSubBlock collapses to one call).
    CPrimMesh_GeoSubBlock_Construct(&m_geoSub);
    CPrimMesh_MeshBlock_Construct(&m_meshBlock);

    m_field1A4      = 0;
    m_serializedFlag = 1;
    m_node1FC       = 0;
    m_field200      = 0;
    m_node254       = 0;
}

// ------------------------------------------------------------------------------------------------
// Virtuals
// ------------------------------------------------------------------------------------------------

// 0xC124C0 (vtable slot 3) — overrides CPrim::WriteNameToArchive
int CPrimMesh::WriteNameToArchive(void* pArchive, int nContext)
{
    // Write the name through the base (always with context 0), then append the serialized scalar when a
    // context flag is given. The original's in-line "Flush when the 4-byte write would overrun the
    // buffer, then store and advance the cursor" is exactly CJArchiveFm::WriteValue<int>.
    if (!CPrim::WriteNameToArchive(pArchive, 0))
        return 0;
    if (nContext)
        ((CJArchiveFm*)pArchive)->WriteValue(m_serializedFlag);
    return 1;
}

// 0xC12510 (vtable slot 4) — overrides CPrim::OnValidate
int CPrimMesh::OnValidate(int nContext, int nUserData)
{
    // Run the base validate; on success, and when a user-data flag is given, read the serialized scalar
    // back from the archive (nContext is the archive pointer here). The original's in-line "Refill when
    // the 4-byte read would overrun, then load the cursor dword and advance" is CJArchiveFm::ReadValue<int>.
    if (!CPrim::OnValidate(nContext, nUserData))
        return 0;
    if (nUserData)
        ((CJArchiveFm*)nContext)->ReadValue(m_serializedFlag);
    return 1;
}
