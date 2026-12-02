#pragma once

#include "CRTMod.h"

// CRTModParticle (RTTI .?AVCRTModParticle@@; vftable 0xE0E524) : public CRTMod - DEFERRED.
//
// INVESTIGATION (G909 seed, 2026-12-02). Unlike the straightforward CRTMod* modifiers, CRTModParticle is
// the front of a whole particle subsystem: it owns a vector of per-source "particle entry" objects, each
// of which wraps a foreign particle-effect runtime and a large private state block, and it drives them
// through the engine's shared render context. Porting it completely and faithfully means also porting
// the entry class, the effect-descriptor copy/init helpers and the foreign runtime interface - none of
// whose element/record types are reliably recoverable from this dump. Per the brief ("no half
// bodies/guesses; better a correct partial"), the clean part (ModDataParticle) is delivered and this
// class is deferred with a full address inventory rather than guessed.
//
// Recovered layout (CRTModParticle, on top of the 0x40-byte CRTMod base):
//   +0x00..+0x3F  CRTMod base (ctor 0xC77A20 calls CRTMod::Initialize 0xC43750 first)
//   +0x40  LVector<ParticleEntry*>  (proxy +0x40, first +0x44, last +0x48, end +0x4C; this+16..19).
//          Every virtual slot below walks this vector and forwards to a ParticleEntry method; the dtor
//          clears it and pool-frees first as 4*((end-first)>>2) bytes (0xC77140).
//
// CRTModParticle virtual slots (overrides of CRTMod's reserved slots; each iterates the entry vector):
//   0xE0E524 slot0   0xC771D0  scalar-deleting dtor -> 0xC77140 dtor -> 0xC76F40 member teardown
//   0xE0E528 slot1   0xC77A20  Initialize (637): build one ParticleEntry per source keyframe
//   0xE0E52C         0xC76B70  forward C81410(a2) over entries (fade/timer)
//   0xE0E530         0xC76BE0  forward C81450 over entries (render)
//   0xE0E53C         0xC76C40  forward C81510 over entries (enable/disable)
//   0xE0E540         0xC76A90  forward C80FE0 over entries (start)
//   0xE0E54C         0xC76AF0  forward C80F60 over entries (restart, gated by C81060)
//   0xE0E554         0xC76CB0  forward C80FA0 over entries (stop, gated by C81040)
//   0xE0E558         0xC76D80  forward C81150(a2) over entries
//   0xE0E55C         0xC76D20  forward C80ED0(a2) over entries
//   0xC76470 (59)    bounds-checked per-index slot (returns C81350 notify)
//
// CRTModParticle non-virtual helpers (DEFERRED):
//   0xC76F40 (331) member teardown     0xC77800 (137)          0xC778A0 (149)
//   0xC77950 (105) push_back an entry  0xC779C0 (93)           0xC77CA0 (125) CreateParticleRuntimeEffect
//   0xC77740       entry-vector reserve/grow (called by Initialize)
//   Inlined STL that collapses into the vector / an LString member (NOT real methods):
//   0xC76E20 vector clear, 0xC76EE0 LString ctor, 0xC77890 vector reset.
//
// ParticleEntry (its own ~200-byte class; the index files its methods under CRTModParticle). Allocated
// by 0xC764B0, freed by 0xC76860. Observed fields: +0x04 back-ptr to the owning CRTModParticle, +0x08
// byte flag, +0x54 pointer to the foreign particle-effect runtime (vtable; slots at +0x04/+0x08/+0x14/
// +0x18/+0x30 are called), +0x90/+0x91 render flags, +0xB0/+0xB4 live/visible state, +0xC4 fade
// counter, +0xC8 last value. DEFERRED methods:
//   0xC80ED0 set-value+slot48   0xC80FA0 stop+slot8     0xC80FE0 start (C80F60)   0xC80F60 (effect begin)
//   0xC80FF0 (65) visibility test via render context     0xC81040 slot20 query    0xC81060 state test
//   0xC81150 slot24(a2)         0xC81190 (effect update) 0xC81350 (dirty/notify)  0xC81410 fade tick
//   0xC81450 (191) render (uses render context 0x1112FB0 slots + effect vtable)
//   0xC81510 enable/disable     0xC7C000/0xC7C060 source lookup (entry+0x5C)
//   0xC81670 (77)  copy a 56-byte effect descriptor (string at +4 + words)   0xC816C0 effect init
//   0xC81820 (158) / 0xC818C0 (167) build + init a particle effect from a descriptor
//
// Foreign dependencies to resolve before porting: the particle-effect runtime class at ParticleEntry
// +0x54 (its vtable), the effect-descriptor record copied by 0xC81670, and the engine render context at
// 0x1112FB0 (sub_BC0FD0/BC1030/BC1070/BC1100 accessors). Until those are typed, CRTModParticle is not
// built (absent from the Makefile and the address map) so no guessed layout enters the tree.
