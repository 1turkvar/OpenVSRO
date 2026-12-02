#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap : the client's pooled (allocator_nonthread) std::map
#include "CRTModPalette.h"    // CRTModPalette (value type of the palette map; its methods are called here)

// CFxModManager (RTTI .?AVCFxModManager@@, vftable 0xE0E69C, 1 slot = scalar deleting dtor 0xC7EF10).
// Source file: FxModManager.cpp. The per-compound-object registry of CRTModPalette instances: one
// palette per resource id. Embedded in every CCompoundObj at +0xFC. It owns the palettes it creates
// (they come from CMemPool<"S00021",CRTModPalette,1000,1> at 0x1114CA8), and CRTModDriver reaches it
// through m_palettes to look up / activate named modifier sets.
//
// 0x14 bytes: {vptr, CCompoundObj* owner @+0x04, LMap<DWORD,CRTModPalette*> palettes @+0x08}.

class CRTModSet;       // returned by GetActiveSet (ported; CRTModSet.h), used only as a pointer here
class CCompoundObj;    // the owning compound object (opaque here; reached by typed extern in the .cpp)

class CFxModManager
{
public:
    // vptr install + null owner; the palette map default-constructs. (The embedded object is constructed
    // inline by CCompoundObj's constructor; m_pOwner is set by InitializeFxModManager, not the ctor.)
    CFxModManager();

    // Vftable slot 0 is the scalar deleting destructor 0xC7EF10. The destructor releases every palette
    // back to the palette pool (ReleaseAllPalettes) and then the map tears itself down.
    virtual ~CFxModManager();

    // 0xC7C000: the palette registered under `id`, or NULL.
    CRTModPalette* FindPalette(DWORD id);

    // 0xC7C060: the active (program) set of the palette registered under `id`, or NULL.
    CRTModSet* GetActiveSet(DWORD id);

    // 0xC801F0: ensure a palette exists for `id` (creating + initializing one from the geometry's
    // resource descriptor if absent), then create/find the "!prog_modset" set and attach the program
    // modifier described by `param`. Returns the set (NULL only when the geometry is absent).
    CRTModSet* CreateProgramModifier(DWORD id, DWORD param);

    // 0xC7DB00: if the "!prog_modset" set of palette `id` carries more than one modifier, remove just
    // this program's modifier and return nonzero; if it carries the last one, drop the whole set and
    // return 0; 0 also when there is no such palette or set.
    int RemoveProgramModifier(DWORD id, DWORD param);

private:
    // 0xC7BEA0: pool-release every palette in m_palettes, then empty the map. Called by the destructor.
    void ReleaseAllPalettes();

public:
    // Exact byte layout (sizeof 0x14). vptr occupies +0x00; the first declared member is at +0x04.
    CCompoundObj*                           m_pOwner;    // +0x04  owning compound object (borrowed)
    LMap<DWORD, CRTModPalette*>::Type       m_palettes;  // +0x08  resource id -> palette (owned, pool-deleted)
};

C_ASSERT(sizeof(CFxModManager) == 0x14);
C_ASSERT(offsetof(CFxModManager, m_pOwner)   == 0x04);
C_ASSERT(offsetof(CFxModManager, m_palettes) == 0x08);
