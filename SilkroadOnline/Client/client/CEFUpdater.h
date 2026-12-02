#pragma once

#include <windows.h>
#include <stddef.h>

// CEFUpdater (RTTI .?AVCEFUpdater@@; vftable 0xE0EBCC). Root class. DEFERRED (effect-element registry
// over the foreign, unported CEELinkedList container and the ~0x1D0-byte foreign CEFElement record).
//
// INVESTIGATION (G911 seed, 2026-12-02). CEFUpdater is the per-frame updater that owns the live effect
// hierarchy: several embedded CEELinkedList<T> intrusive-list sub-objects, each with its own vftable,
// threading CEFUpdater / CEFGroup / CEFElement nodes. The constructor-tail 0xC85E50 proves the embedded
// list vftables; Update 0xC85F20 walks those lists and concatenates per-element transforms. Both the
// list container (CEELinkedList<T>, unported) and the element record (CEFElement, foreign, read at ~50
// unnamed offsets up to +0x1C4/+452) are unrecoverable from this dump, so per the brief this is the
// DEFER case, not guessed container/record code.
//
// Object layout recovered from the ctor-tail 0xC85E50 (each listed offset is the vftable of an embedded
// CEELinkedList sub-object; the intervening control words are the list head/next-offset/count/tail):
//   +0x00  vftable (0xE0EBCC)
//   +0x04  CCompoundObj* owner (the +0x04 object; Update reads its flag record at +0x154..+0x16C, +0x1AC)
//   +0x14  CEELinkedList<CEFUpdater> vftable          +0x2C  CEELinkedList<CEFGroup>   vftable
//   +0x48  CEELinkedList<CEFElement> vftable          +0x78  CEELinkedList<CEFElement> vftable
//   +0xB0  CEELinkedList<CEFElement> vftable
//   +0x90/+0x9C/+0xA0/+0xA4/+0xA8/+0xAC  live control block cleared/filled by Update (next-off/head/count/tail)
//   +0xC8  group-list next-offset   +0xD8  group-list head   +0x130  trailing element-list head
//
// Methods, all DEFERRED (addresses for the resuming wave):
//   0xC85E50 CEFUpdater::~CEFUpdater (non-deleting dtor / ctor-tail vftable install)
//   0xC85EA0 CEFUpdater::ReleaseHierarchy (release the three embedded element/group lists)
//   0xC85F20 CEFUpdater::Update          (per-frame transform concatenation over the element lists)
//   0xC869A0 CEFUpdater::ScalarDeletingDestructor (vftable slot 0 thunk)
//
// No .cpp and not in the Makefile until CEELinkedList<T> and the CEFElement record type are ported.
