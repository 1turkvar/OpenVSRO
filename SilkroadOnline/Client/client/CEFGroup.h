#pragma once

#include <windows.h>
#include <stddef.h>

// CEFGroup (RTTI .?AVCEFGroup@@; vftable 0xE0EC4C, slots at 0xE0EC4C..). DEFERRED (effect group node
// over the foreign, unported CEELinkedList<CEFElement> container and the foreign CEFElement record).
//
// INVESTIGATION (G911 seed, 2026-12-02). CEFGroup is one group in a CEFUpdater's effect hierarchy. Its
// primary base is the ported CEERefObject (the ctor-tail 0xC88390 and scalar-deleting dtor 0xC883A0
// store the CEERefObject vftable at +0x00), and it carries an embedded CEELinkedList<CEFElement>
// sub-object at +0x30 (its vftable is stored by the same ctor-tail). The ported bodies (release, cursor
// advance, node unlink) thread CEFElement nodes through that list and reach back into the owning
// CEFUpdater's lists at +0x24/+0x28. Both the list container (CEELinkedList<CEFElement>, unported) and
// the CEFElement record (foreign) are unrecoverable from this dump, so per the brief this is the DEFER
// case, not guessed container code.
//
// Object layout recovered from the seed bodies:
//   +0x00  CEERefObject base vptr (reset to 0xE0EBAC during teardown)
//   +0x0C  a vtable-bearing sub-object whose slot 0 is tail-called by the release path (0xC879F0)
//   +0x10  flag byte (SetFlag16 0xC88380 writes it; cursor-advance clears it)
//   +0x24  owner CEFUpdater* (its flag record at +0x04 drives the cursor counts +0x158..+0x168)
//   +0x28  owner CEFGroup*/node*   +0x30  CEELinkedList<CEFElement> vftable (embedded list)
//   +0x60  float (cursor-advance writes 0.0)   +0x64/+0x68/+0x6C/+0x70  element-list cursors
//   +0x74  flag byte (negative-count marker)
//
// Methods, all DEFERRED (addresses for the resuming wave):
//   0xC86DB0 CEFGroup::AdvanceCursors        (seek +0x64..+0x70 to the Nth node per owner counts)
//   0xC87410 CEFGroup::UnlinkNode            (CEELinkedList<CEFElement> intrusive node unlink)
//   0xC879B0 CEFGroup::ReleaseFromOwnerLists (unlink self from two owner lists, then retire)
//   0xC879F0 CEFGroup::Release               (ref-count decrement + tail-call the embedded list dtor)
//   0xC88380 CEFGroup::SetFlag16             (store the +0x10 flag byte)
//   0xC88390 CEFGroup::Constructor-tail      (install the CEERefObject + CEELinkedList<CEFElement> vftables)
//   0xC883A0 CEFGroup::ScalarDeletingDestructor (vftable + optional CRT free)
//
// No .cpp and not in the Makefile until CEELinkedList<CEFElement> and the CEFElement record are ported.
