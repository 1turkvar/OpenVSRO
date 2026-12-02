#pragma once

#include <windows.h>
#include <stddef.h>
#include "CRTMesh.h"   // base: CRTMesh (already ported, sizeof 0x20)

// CRTMeshDynamic (RTTI .?AVCRTMeshDynamic@@; vftable 0xE0E6AC) : public CRTMesh.
// DEFERRED (small, but blocked on a base-class vtable correction + a foreign primitive record type).
//
// INVESTIGATION (G910 seed, 2026-12-02). Layout is fully recovered: CRTMeshDynamic adds one pooled
// std::vector of 24-byte dynamic-vertex records on top of CRTMesh. sizeof 0x30.
//   +0x00..+0x1F  CRTMesh base
//   +0x20  std::vector (proxy +0x20, first +0x24, last +0x28, end +0x2C; stride 24; element foreign)
//   base m_flag1C (+0x1C) is re-set to 1 by the ctor.
//
// Lifecycle (ctor 0xC80590 chains CRTMesh::CRTMesh 0xC336F0; dtor 0xC804F0 clears the vector via the
// inlined range op 0xC12B50 then chains CRTMesh::~CRTMesh 0xC33720; Initialize 0xC80690 calls
// CRTMesh::Initialize 0xC34DA0 then RefreshDynamicVertices 0xC805F0).
//
// TWO blockers keep this DEFERRED rather than guessed:
//  1. VTABLE: the running binary's CRTMeshDynamic vftable slot 0 (0xE0E6AC -> scalar-deleting dtor
//     0xC80570) is the VIRTUAL DESTRUCTOR. The already-committed CRTMesh.h models base slot 0 as a
//     non-destructor `virtual int VFunc0()` with a NON-virtual ~CRTMesh. A faithful derived override
//     therefore first needs CRTMesh's slot-0 corrected to a virtual destructor; doing that here would
//     rewrite the committed, already-depended-on CRTMesh and is out of this wave's scope.
//  2. FOREIGN RECORD: RefreshDynamicVertices 0xC805F0 resizes the own vector to the primitive's
//     dynamic-vertex count and copies the 24-byte records out of the primitive's vector at
//     primitive+0x244 (helpers 0xC19E60 resize / 0xC80420 copy) - a foreign primitive layout not
//     recoverable from this dump.
//
// Methods, all DEFERRED (addresses for the resuming wave):
//   0xC80590 CRTMeshDynamic::CRTMeshDynamic    0xC804F0 destructor
//   0xC80570 scalar-deleting destructor (vtable slot 0)
//   0xC80690 Initialize (vtable slot 1)        0xC805F0 RefreshDynamicVertices
//
// No .cpp and not in the Makefile until the CRTMesh vtable is corrected and the primitive dynamic-vertex
// record type is ported.
