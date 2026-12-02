#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LVector over the pooled allocator
#include "CRTMesh.h"         // base: CRTMesh (ported, sizeof 0x20) + SMeshPrimitive

// CRTMeshDynamic (RTTI .?AVCRTMeshDynamic@@; vftable 0xE0E6AC) : public CRTMesh.
//
// A runtime mesh that keeps its own editable copy of the primitive's dynamic (morph/soft-body) vertices.
// On top of CRTMesh it owns one pooled std::vector of 24-byte dynamic-vertex records. sizeof 0x30.
//   +0x00..+0x1F  CRTMesh base
//   +0x20  m_dynVertices  (pooled std::vector<SCRTDynVertex>: proxy +0x20, first +0x24, last +0x28, end +0x2C)
//   base m_flag1C (+0x1C) is re-set to 1 by the derived ctor.
//
// Vftable: slot 0 is the virtual destructor (scalar-deleting thunk 0xC80570 -> dtor body 0xC804F0),
// slot 1 overrides CRTMesh::Initialize (0xC80690). The base CRTMesh now models slot 0 as a virtual
// destructor, so these overrides bind correctly.

// One dynamic-vertex record (24 bytes). RefreshDynamicVertices copies these verbatim out of the
// primitive's dynamic-vertex vector; none of its fields are read here, so they are modelled as a sized
// typed record (DWORD fieldNN) pending the wave that ports the primitive vertex producer.
struct SCRTDynVertex
{
    DWORD field00;      // +0x00
    DWORD field04;      // +0x04
    DWORD field08;      // +0x08
    DWORD field0C;      // +0x0C
    DWORD field10;      // +0x10
    DWORD field14;      // +0x14
};
C_ASSERT(sizeof(SCRTDynVertex) == 24);

// Minimal typed view of the foreign primitive (CPrimBranch/CPrimMesh variant) that RefreshDynamicVertices
// reads: it exposes a pooled std::vector of 24-byte dynamic-vertex records at offset 0x244. Only that
// vector is accessed. The base m_primitive pointer (SMeshPrimitive*) is reinterpreted as this richer view.
struct SDynMeshPrimitive
{
    unsigned char                gap_00[0x244];   // primitive fields before the dynamic-vertex vector
    LVector<SCRTDynVertex>::Type m_dynVertices;   // +0x244 (proxy/first/last/end; 24B stride)
};
C_ASSERT(offsetof(SDynMeshPrimitive, m_dynVertices) == 0x244);

class CRTMeshDynamic : public CRTMesh
{
public:
    CRTMeshDynamic();                                           // 0x0C80590
    virtual ~CRTMeshDynamic();                                  // slot 0 (dtor body 0x0C804F0; scalar-del thunk 0x0C80570)
    virtual int Initialize(SMeshPrimitive* primitive);          // slot 1 (0x0C80690) - overrides CRTMesh::Initialize

    void RefreshDynamicVertices();                              // 0x0C805F0

    // CRTMesh base occupies +0x00..+0x1F.
    LVector<SCRTDynVertex>::Type m_dynVertices;   // +0x20 - editable copy of the primitive's dynamic vertices
};

C_ASSERT(offsetof(CRTMeshDynamic, m_dynVertices) == 0x20);
C_ASSERT(sizeof(CRTMeshDynamic) == 0x30);
