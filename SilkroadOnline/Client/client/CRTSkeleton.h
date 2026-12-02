#pragma once

#include <windows.h>
#include <stddef.h>

// CRTSkeleton (RTTI .?AVCRTSkeleton@@; vftable 0xE0DC08, slot 0 = scalar-deleting dtor 0xC507A0).
// Root class. DEFERRED (render-tree manager over foreign branch/socket record types; coupled to
// CRTBranch, which is also deferred).
//
// INVESTIGATION (G910 seed, 2026-12-02). CRTSkeleton is the root of the skeleton render tree: it owns a
// pooled std::map/_Tree of branches (head from 0xC4CD40), a second pooled container (head from 0xC4CAD0)
// and a pooled std::vector, then builds/destroys CRTBranch nodes. Every real method walks those
// containers of FOREIGN branch/socket descriptor records (fields at branch+0x90/+0x6C, socket chains)
// and dispatches through CRTBranch, whose element types are not recoverable from this dump. This is the
// DEFER case (same family as CRTBranch), not guessed container code.
//
// Member layout recovered from ctor 0xC50710 / dtor 0xC50420:
//   +0x00  vftable (0xE0DC08)
//   +0x04  int = 0 (owner, set by SetOwner 0xC47AC0)
//   +0x08  std::map/_Tree  (branch registry; head +0x0C from 0xC4CD40, size +0x10; cleared 0xC4C920)
//   +0x14  second pooled container (head from 0xC4CAD0; stored at +0x18; cleared by 0xC4AC80, freed 12)
//   +0x1C  trailing vector / node (freed 24)
//
// Methods, all DEFERRED (addresses for the resuming wave):
//   0xC50710 CRTSkeleton::CRTSkeleton          0xC50420 destructor
//   0xC507A0 scalar-deleting destructor (vtable slot 0)
//   0xC2C890 FindBranchContainingSocket        0xC47AC0 SetOwner
//   0xC4C240 RefreshBranchRoots                0xC4C920 DestroyBranches
//   0xC4D1A0 InvalidateSocketChain             0xC4FD70 RebuildBranchHierarchy
//   0xC52080 CreateBranch
//
// No .cpp and not in the Makefile until CRTBranch and the branch/socket record element types are ported.
