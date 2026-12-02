#pragma once

#include <windows.h>
#include <stddef.h>

// CRTModDriver (RTTI .?AVCRTModDriver@@; vftable 0xE0DAD4) - DEFERRED (container/manager, not a modifier).
//
// INVESTIGATION (G909 seed, 2026-12-02). Despite the "CRTMod" prefix, CRTModDriver is NOT a per-mesh
// render modifier like its CRTMod* siblings: it does not derive from CRTMod and has none of CRTMod's
// Initialize/Render/threshold behaviour. Its destructor (0xC47110) and ctor/activation bodies prove it
// is a REGISTRY/MANAGER built almost entirely out of inlined STL containers whose element types are
// foreign and not recoverable from this dump alone - the same situation prior forks hit with
// CRTModPalette (which turned out to be FxModManager), and which this brief explicitly says to DEFER
// rather than force into guessed container code.
//
// Member layout recovered from the destructor 0xC47110 (every teardown is an inlined container op):
//   +0x00  vftable (CRTModDriver::`vftable`, 0xE0DAD4)
//   +0x04  std::list head         (12-byte nodes {next,prev,data}; sentinel node at +0x08, cleared by
//                                   0xC44B20 then the sentinel pool-freed as 12 bytes)
//   +0x14  std::vector<DWORD>     (first +0x14, last +0x18, end +0x1C; pool-freed as
//                                   4*((end-first)>>2) bytes)
//   +0x20  std::_Tree (map/set)   (red-black, 48-byte nodes with the colour byte at node+45 and
//                                   left/parent/right at node+0/+4/+8; head at +0x20, _Myhead +0x24,
//                                   _Mysize +0x28; destroyed by 0xC45E70, head node pool-freed as 48)
//   +0x2C  source pointer A       (SetModDriverSources 0xC437B0 stores here)
//   +0x30  source pointer B       (SetModDriverSources 0xC437B0 stores here)
//   (0xC46580 clears a further sub-container before the tree teardown)
//
// Inlined STL template machinery (collapses into the three containers above, NOT real methods):
//   0xC437E0/0xC43CA0        tree checked-iterator compare / _Next-_Max traversal
//   0xC44AC0/0xC44B20        list node erase / list clear
//   0xC449E0/0xC44A00        vector std::fill / std::copy(memmove) growth helpers
//   0xC45580/0xC45740        vector std::copy / uninitialized_fill
//   0xC45720/0xC457E0        tree + list node allocation (0xC44D20/0xC44DC0 node allocators)
//   0xC46580                 sub-container clear (dtor helper)
//   0xC470D0/0xC45E70        tree erase helpers
//
// Real-logic methods, all DEFERRED (each walks the map/set, list and vector of UNKNOWN foreign element
// types; porting faithfully needs element-type reverse-engineering that cannot be done reliably from
// this dump):
//   0xC437B0  SetModDriverSources    (trivial: stores the two +0x2C/+0x30 source pointers)
//   0xC46130  (339)  insert/update into the registry
//   0xC46310  (450)  vector reserve/reallocate path
//   0xC465D0  (331)  list/map element move
//   0xC46580  (76)   clear
//   0xC467E0  (137)  lookup
//   0xC46A70  (54)
//   0xC46AB0  (542)  activation helper (calls 0xC7C060 -> returns a runtime object +0x5C)
//   0xC46CD0  (105)
//   0xC46D70  (303)  iterate + dispatch
//   0xC46EA0  (508)  iterate + dispatch
//   0xC47110  (198)  destructor (container teardown)
//   0xC47380  (158)
//   0xC47420  (253)
//   0xC47520  (148)
//   0xC475C0  (30)   scalar-deleting destructor (vftable slot 0)
//   0xC475E0  ActivateModSet         (555) the main registry walk
//   0xC47810  ActivateProgramModSet  (186)
//   0xC7C060  (23)   source lookup thunk (returns element+0x5C)
//
// When the map key/value, list element and vector element types are identified (e.g. by reversing the
// producers that call SetModDriverSources at 0xC2A083 and the activation callers), model each container
// as LMap/LList/LVector<typed-element> and port the methods above as idiomatic container walks. Until
// then this class is intentionally not built (absent from the Makefile and the address map) so no
// guessed container layout enters the tree.
