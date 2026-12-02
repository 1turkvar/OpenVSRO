#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LHashMap / LVector / LSet / LMap / LString : the client's pooled (allocator_nonthread) STL

// CRTModPalette (RTTI .?AVCRTModPalette@@, vftable 0xE0E6A4, 1 slot = scalar deleting dtor 0xC7FA20).
// Root class, no base. Source file: FxModManager.cpp (SimpleViewer objengine). The per-resource
// "modifier palette": it builds a family of CRTModSet instances from a palette descriptor and keeps
// them indexed by name, by geometry, and (for runtime-created sets) in a pointer set.
//
// The sets are pooled: they are allocated/freed through a GLOBAL CMemPool<"S00081",CRTModSet,100,1>
// (0x1114D00), NOT a member pool. The palette itself is pooled through CMemPool<"S00021",
// CRTModPalette,1000,1> (0x1114CA8), which CFxModManager drives. The container machinery
// (hash_map insert/rehash/find, tree erase, vector push_back, set insert) is the inlined std/stdext
// template code in the original; here the real pooled container types re-inline it.
//
// Foreign sub-objects it reads (not yet ported; sized typed views with named fields):
//   * CModDataSet    - RTTI .?AVCModDataSet@@ (vftable 0xE0C5F4), 0x3C bytes, the per-set descriptor.
//   * SModPaletteDesc- the palette descriptor reached as *(CResObject+0x1AC); its own RTTI class is
//                      not identified, so only the touched prefix is modelled.

class CRTModSet;       // value type of every container here (ported; CRTModSet.h), used only as a pointer
class CCompoundObj;    // the owning compound object (opaque here; reached by typed extern in the .cpp)

// CModDataSet (0xC0ACE0 ctor, 0xC0A0A0 dtor, 0x3C bytes). Only m_flags/m_dwKey/m_name are read by the
// palette; the modifier map is iterated by CRTModSet::InitializeRuntimeModSet, not here.
struct CModDataSet
{
    void*                    vptr;        // +0x00
    LMap<DWORD, void*>::Type m_mods;      // +0x04  descriptor id -> modifier data (node 0x18, key@+0xC, value@+0x10)
    DWORD                    field10;     // +0x10  unresolved
    DWORD                    field14;     // +0x14  unresolved
    DWORD                    m_flags;     // +0x18  ==2 selects the program set; bit1 (&2) is the context flag
    DWORD                    m_dwKey;     // +0x1C  geometry-cache key (ctor default -1)
    LString                  m_name;      // +0x20  set name (pooled narrow string)
};
C_ASSERT(sizeof(CModDataSet) == 0x3C);
C_ASSERT(offsetof(CModDataSet, m_mods) == 0x04);
C_ASSERT(offsetof(CModDataSet, m_flags) == 0x18);
C_ASSERT(offsetof(CModDataSet, m_dwKey) == 0x1C);
C_ASSERT(offsetof(CModDataSet, m_name) == 0x20);

// SModPaletteDesc (reached as *(CResObject+0x1AC)). Only the two descriptor collections are read.
struct SModPaletteDesc
{
    DWORD                            field00;         // +0x00  unread here
    DWORD                            field04;         // +0x04  unread here
    LMap<LString, CModDataSet*>::Type m_named;         // +0x08  named set descriptors (node 0x30)
    LVector<CModDataSet*>::Type       m_geometrySets;  // +0x14  per-geometry set descriptors
};
C_ASSERT(offsetof(SModPaletteDesc, m_named) == 0x08);
C_ASSERT(offsetof(SModPaletteDesc, m_geometrySets) == 0x14);

class CRTModPalette
{
public:
    // 0xC7F6D0: install vftable, default-construct the five containers (hash_map sentinel + 9 end iters +
    // mask=maxidx=1; vectors zero; set sentinel), null m_pOwner and m_pProgramSet.
    CRTModPalette();

    // 0xC7F780: reinstall vftable, Clear(), then the implicit reverse member teardown. Vftable slot 0 is
    // the scalar deleting destructor 0xC7FA20 (compiler-generated: ~CRTModPalette(); if(flags&1) free).
    // Pooled palettes die through CMemPool::Delete, which calls slot 0 with flag 0, not CRT free.
    virtual ~CRTModPalette();

    // 0xC7FA40: rebuild the whole palette from the descriptor for the given geometry key. Always TRUE.
    BOOL InitializeRuntimeModPalette(CCompoundObj* pOwner, DWORD dwKey, const SModPaletteDesc* pDesc);

    // 0xC7FFD0: make a runtime set from one descriptor, register it by name, keep it in the runtime set,
    // mark it high priority. NULL only when InitializeRuntimeModSet fails (never, in practice).
    CRTModSet* CreateRuntimeModSet(DWORD dwKey, const LString& name, const CModDataSet* pDesc);

    // 0xC7C880: the set registered under `name`, or NULL.
    CRTModSet* FindModSet(const LString& name);

    // 0xC7D9A0: drop `name` from the hash map, from the runtime set if present, then return it to the
    // modifier-set pool. FALSE when `name` is not registered.
    BOOL RemoveModSet(const LString& name);

    // 0xC7F000: release the descriptor/geometry/runtime sets to the pool, drop the program set, empty
    // the name map and the auxiliary vector.
    void Clear();

private:
    // 0xC7BAC0 / 0xC7BC00 / 0xC7BD40: pool-release every set in m_geometrySets / m_descSets /
    // m_runtimeSets, then empty that container.
    void ReleaseGeometrySets();
    void ReleaseDescSets();
    void ReleaseRuntimeSets();

public:
    // Exact byte layout (sizeof 0x70). vptr occupies +0x00; the first declared member is at +0x04.
    CCompoundObj*                         m_pOwner;        // +0x04  owning compound object (borrowed)
    LHashMap<LString, CRTModSet*>::Type   m_namedSets;     // +0x08  name -> set (non-owning, 0x28 bytes)
    LVector<CRTModSet*>::Type             m_geometrySets;  // +0x30  per-geometry sets (owned, pool-deleted)
    LVector<CRTModSet*>::Type             m_descSets;      // +0x40  named-descriptor sets (owned, pool-deleted)
    LSet<CRTModSet*>::Type                m_runtimeSets;   // +0x50  CreateRuntimeModSet results (owned, 0x0C)
    CRTModSet*                            m_pProgramSet;   // +0x5C  the flags==2 set (borrowed from m_descSets)
    LVector<CRTModSet*>::Type             m_auxSets;       // +0x60  auxiliary set list (non-owning; cleared, not released)
};

C_ASSERT(sizeof(CRTModPalette) == 0x70);
C_ASSERT(offsetof(CRTModPalette, m_pOwner)       == 0x04);
C_ASSERT(offsetof(CRTModPalette, m_namedSets)    == 0x08);
C_ASSERT(offsetof(CRTModPalette, m_geometrySets) == 0x30);
C_ASSERT(offsetof(CRTModPalette, m_descSets)     == 0x40);
C_ASSERT(offsetof(CRTModPalette, m_runtimeSets)  == 0x50);
C_ASSERT(offsetof(CRTModPalette, m_pProgramSet)  == 0x5C);
C_ASSERT(offsetof(CRTModPalette, m_auxSets)      == 0x60);
C_ASSERT(sizeof(LHashMap<LString, CRTModSet*>::Type) == 0x28);
C_ASSERT(sizeof(LVector<CRTModSet*>::Type)           == 0x10);
C_ASSERT(sizeof(LSet<CRTModSet*>::Type)              == 0x0C);
