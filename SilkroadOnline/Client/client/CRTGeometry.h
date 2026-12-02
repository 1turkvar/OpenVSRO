#pragma once

#include <windows.h>
#include <stddef.h>

// CRTGeometry (RTTI .?AVCRTGeometry@@; vftable 0xE0D888, slot 0 = scalar-deleting dtor 0xC40F80).
// Root class. DEFERRED (per-object render registry over foreign mesh/material record types).
//
// INVESTIGATION (G910 seed, 2026-12-02). CRTGeometry is the runtime-geometry node of the render tree:
// it owns several pooled std::vector members plus a pooled std::map/_Tree and an eh-array of 5 inline
// sub-objects (ctor 0xC40620: `eh vector constructor iterator`(this+0x48, 0x10, 5, ...)). Its real-logic
// methods iterate those containers of FOREIGN mesh / material-set / effect records whose element layout
// (fields like v12[53]/v12[57]/v12[149], the 44-byte material slots, the 24-byte mesh handles) is not
// recoverable from this dump - exactly the CRTModDriver / FxModManager situation the brief says to DEFER
// rather than force into guessed container code. Porting faithfully needs the mesh/material record
// classes reversed first.
//
// Member layout recovered from ctor 0xC40620 and the two teardown paths (0xC40710 inner, 0xC40910
// dtor); every teardown line is an inlined container op (collapses to LVector / LMap members):
//   +0x00  vftable (0xE0D888)
//   +0x0C  std::vector<DWORD>    (first +0x0C, last +0x10, end +0x14; stride 4)
//   +0x1C  std::vector<DWORD>    (first +0x1C, last +0x20, end +0x24; stride 4)
//   +0x30  std::map/_Tree        (head node from 0xC3A3D0; 48-byte nodes; freed via 0xC3C870)
//   +0x48  eh-array of 5 inline sub-objects, each 0x10 (ctor 0xBE5D50 / dtor 0xBE5D60)
//   +0xA0  std::vector (foreign, stride 8; freed 8*((end-first)>>3))
//   +0xA4  pooled single node (freed as 16 bytes; list/tree helper at +0xA0 via 0xC383B0)
//   +0xB4  std::list (12-byte nodes; head from 0xC3A3D0; sentinel freed 24; cleared by 0xC40710)
//   +0xC4  more scalars; +0x68 byte flag; +0x98 int = 1; +0xC4 pointer effect-data (0xC350A0 stores)
//
// Methods, all DEFERRED (addresses for the resuming wave):
//   0xC40620 CRTGeometry::CRTGeometry          0xC40910 destructor (vftable path)
//   0xC40710 inner teardown                    0xC40F80 scalar-deleting destructor (vtable slot 0)
//   0xC3F970 BuildRuntimeGeometry (1496)       0xC3FF50 InitializeRuntimeGeometry
//   0xC40A50 validate material coverage (1324) 0xC38F50 RebuildGeometryDataStreams
//   0xC39050 CountGeometryTriangles            0xC390C0 CountGeometryVertices
//   0xC392A0 ApplyMeshState                    0xC39300 FindMeshByPrimitive
//   0xC3A970/0xC3A9E0 FindNamedGeometryValue   0xC3F880 SetMaterialPairOverride
//   0xC40230/0xC40340 SetNamedGeometryCacheValue  0xC350A0 ConfigureGeometryEffectData
//   0xC3A270/0xC3A3D0/0xC3A410 inlined container node helpers
//
// No .cpp and not in the Makefile until the mesh/material record element types are ported.
