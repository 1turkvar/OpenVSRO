#pragma once

#include <windows.h>
#include <stddef.h>

// CRTAnimation (RTTI .?AVCRTAnimation@@; primary vftable near 0xE0E4C0). DEFERRED (animation node whose
// methods drive foreign animation-target objects through their vtables).
//
// INVESTIGATION (G910 seed, 2026-12-02). CRTAnimation owns a pooled std::vector of 8-byte records, a
// pooled std::map/_Tree of animation targets and an SSO string, plus a block of animation-state scalars.
// Its vtable has GetStatus referenced from two .rdata slots (0xE0E4CC and 0xE0E4E4), i.e. the class
// exposes a second (interface) vtable, so it is NOT a clean single-vtable root and modelling the bases
// needs the interface identified first. Every real method (Reset, BindTargets, ResetRegisteredTargets)
// iterates the target map/list and dispatches through the FOREIGN target objects' vtables (slots +28/
// +36/+40) whose classes are not recoverable from this dump. This is the DEFER case.
//
// Member layout recovered from ctor 0xC75BC0 / dtor 0xC75AC0 (every container teardown is inlined):
//   +0x00  vftable (~0xE0E4C0)
//   +0x04  int=0  +0x08 int=0  +0x0C int=-1  +0x28 int=-1
//   +0x1C  std::vector (proxy +0x18, first +0x1C, last +0x20, end +0x24; stride 8; element foreign)
//   +0x44  std::map/_Tree (target registry; head from 0xC74DC0; 28-byte nodes; _Isnil at node+25;
//          cleared by 0xC75620, head freed 28)
//   +0x64  LString/LWString SSO (proxy +0x64, buffer +0x68, size +0x78, capacity +0x7C = 15 empty)
//   +0x40  int=3 (state, set by Reset)  +0x50 float=0  +0x54 float=1  +0x58 float=0  +0x60 float=0
//   +0x80 int=-1  +0x68-region flags; byte +0x68/+0x84 cleared
//
// Methods, all DEFERRED (addresses for the resuming wave):
//   0xC75BC0 CRTAnimation::CRTAnimation        0xC75AC0 destructor
//   0xC75BB0 GetStatus                         0xC72FE0 InitializeUnbound
//   0xC74F10 InitializeBound                   0xC74170 Reset
//   0xC741F0 BindTargets                       0xC743C0 ResetRegisteredTargets
//
// No .cpp and not in the Makefile until the animation-target object classes and the interface vtable are
// identified.
