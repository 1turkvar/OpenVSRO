#pragma once

#include <windows.h>
#include <stddef.h>

// CRTBranch (RTTI .?AVCRTBranch@@; vftable 0xE0DC30, slot 0 = scalar-deleting dtor 0xC51C10).
// Root class. DEFERRED (render-tree node over foreign bone/socket/material record types).
//
// INVESTIGATION (G910 seed, 2026-12-02). CRTBranch is one branch of the skeleton render tree (created by
// CRTSkeleton::CreateBranch 0xC52080 / CreateSockets 0xC51EF0). The ctor 0xC513C0 and destructor 0xC514A0
// show it owns a pooled std::map/_Tree, ~six pooled std::vector members and an embedded 40-byte
// sub-object, all of FOREIGN element types (bone transforms, socket descriptors, material handles)
// whose layout is not recoverable from this dump. CreateSockets 0xC51EF0 and ResolveAttachment 0xC4FC70
// dispatch through foreign object vtables (skeleton / primitive records). Per the brief this is the
// DEFER case, not guessed container code.
//
// Member layout recovered from ctor 0xC513C0 / dtor 0xC514A0 (every teardown is an inlined container op):
//   +0x00  vftable (0xE0DC30)
//   +0x04  int a2 (owner, set by ctor arg)
//   +0x10  std::map/_Tree         (head from 0xC4CAD0; cleared by 0xC4AC80; head freed 12)
//   +0x24  std::vector<DWORD>     (stride 4)         +0x44  std::vector (stride 8)
//   +0x5C  std::vector (stride 8) +0x6C  std::vector (stride 12)
//   +0x7C  std::vector<DWORD>     (stride 4)         +0x8C  std::vector<DWORD> (stride 4)
//   +0x34  embedded sub-object    (0x28 bytes; dtor 0xC4D220; pool-freed 40)
//   +0x9C  int = a3 (slot id)     +0xA4 float = 1.0  +0x98 int = 1  +0x9C int = -1  +0xA0 int = 0
//
// Methods, all DEFERRED (addresses for the resuming wave):
//   0xC513C0 CRTBranch::CRTBranch              0xC514A0 destructor
//   0xC51C10 scalar-deleting destructor (vtable slot 0)
//   0xC4C1E0 ResetResolvedAttachment          0xC4FC70 ResolveAttachment
//   0xC51EF0 CreateSockets
//
// No .cpp and not in the Makefile until the bone/socket/material record element types are ported.
