#include "CFxModManager.h"
#include "CRTModSet.h"                 // CRTModSet (ported): m_modifiers / RemoveModifierBySourceId / CreateAndAttachModifier
#include "CRTGeometry.h"              // CRTGeometry (ported): m_resource (the palette-descriptor holder)
#include "CRTMod.h"                   // CRTMod (ported): the modifier base whose slot 6/7 virtuals are driven here
#include "EngineCommon/MemPool.h"     // CMemPool<tag,T,count,flag> : the engine's typed object pool
#include <new>                        // placement new over a pool block (inlined by CMemPool::New)

// The palette pool, a GLOBAL (not a member): CMemPool<"S00021",CRTModPalette,1000,1> at 0x1114CA8.
// CRTModPalette is complete, so New()/Delete() re-inline the original's free-list pop/push and the
// ctor/dtor exactly. Unresolved in the FAST client_lib; resolves to the real global when it lands.
extern CMemPool<0x5330303032310000ui64, CRTModPalette, 1000, 1> g_modPalettePool;   // 0x1114CA8

// --------------------------------------------------------------------------------------------------
// Foreign members / descriptors reached from here (typed __thiscall function pointers; VC2005 forbids a
// free __thiscall declaration, so the ECX receiver is the first pointer parameter).
// --------------------------------------------------------------------------------------------------
extern CRTGeometry* (__thiscall* CCompoundObj_FindRuntimeGeometry)(CCompoundObj* pOwner, DWORD dwKey); // 0xC1F720 (DWORD key)
extern int          (__thiscall* CRTModSet_FindRuntimeModByPrimitive)(CRTModSet* pSet, DWORD dwPrimitiveId); // 0xC7B280
extern void         (__thiscall* CModDataSet_Construct)(CModDataSet* pDesc);   // 0xC0ACE0 (fills a raw 0x3C descriptor)
extern void         (__thiscall* CModDataSet_Destruct)(CModDataSet* pDesc);    // 0xC0A0A0

// Name of the implicit "program modifier" set (12 chars; same constant CRTModDriver uses).
static const char PROG_MODSET_NAME[] = "!prog_modset";

// The modifier-palette descriptor lives at +0x1AC of the geometry's resource object
// (CRTGeometry::m_resource). Only that pointer is read here, so just the prefix is modelled.
struct SModPaletteResObject
{
    DWORD                  field00[107];          // +0x000..+0x1AB (unexamined; see SCRTGeometryResourceElem)
    const SModPaletteDesc* m_pModPaletteDesc;     // +0x1AC
};
C_ASSERT(offsetof(SModPaletteResObject, m_pModPaletteDesc) == 0x1AC);

// The program-modifier descriptor passed by the caller (CRTModDriver::ActivateProgramModSet). Only its
// +0x04 primitive id is read here (by CRTModSet::FindRuntimeModByPrimitive).
struct SProgramModifierDesc
{
    DWORD field00;        // +0x00
    DWORD m_primitiveId;  // +0x04
};
C_ASSERT(offsetof(SProgramModifierDesc, m_primitiveId) == 0x04);

// --------------------------------------------------------------------------------------------------
// Lifecycle
// --------------------------------------------------------------------------------------------------

// vptr install + null owner (the palette map default-constructs). Construction of the embedded object
// is inlined into CCompoundObj's constructor in the original.
CFxModManager::CFxModManager()
{
    m_pOwner = NULL;
}

// Vftable slot 0 (scalar deleting destructor) is 0xC7EF10; this is its real-destructor body.
CFxModManager::~CFxModManager()
{
    ReleaseAllPalettes();
    // m_palettes tears itself down here (now empty), matching the original's inlined tree teardown.
}

// 0xC7BEA0
void CFxModManager::ReleaseAllPalettes()
{
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = m_palettes.begin(); it != m_palettes.end(); ++it)
        g_modPalettePool.Delete(it->second);
    m_palettes.clear();
}

// --------------------------------------------------------------------------------------------------
// Queries
// --------------------------------------------------------------------------------------------------

// 0xC7C000
CRTModPalette* CFxModManager::FindPalette(DWORD id)
{
    LMap<DWORD, CRTModPalette*>::Type::iterator it = m_palettes.find(id);
    if (it == m_palettes.end())
        return NULL;
    return it->second;
}

// 0xC7C060
CRTModSet* CFxModManager::GetActiveSet(DWORD id)
{
    CRTModPalette* pPalette = FindPalette(id);
    if (!pPalette)
        return NULL;
    return pPalette->m_pProgramSet;
}

// --------------------------------------------------------------------------------------------------
// Program-modifier management
// --------------------------------------------------------------------------------------------------

// 0xC801F0
CRTModSet* CFxModManager::CreateProgramModifier(DWORD id, DWORD param)
{
    CRTGeometry* pGeom = CCompoundObj_FindRuntimeGeometry(m_pOwner, id);
    if (!pGeom)
        return NULL;

    LString name(PROG_MODSET_NAME, 12);

    CRTModPalette* pPalette = FindPalette(id);
    CRTModSet* pSet;
    if (!pPalette)
    {
        pPalette = g_modPalettePool.New();          // BUG: the pool New is not null-checked
        const SModPaletteDesc* pDesc =
            reinterpret_cast<const SModPaletteResObject*>(pGeom->m_resource)->m_pModPaletteDesc;
        if (!pPalette->InitializeRuntimeModPalette(m_pOwner, id, pDesc))
        {
            g_modPalettePool.Delete(pPalette);
            return NULL;
        }
        m_palettes[id] = pPalette;
        pSet = NULL;                                 // take the create path below
    }
    else
    {
        pSet = pPalette->FindModSet(name);
        if (pSet)
        {
            // The program set already exists: if it already carries a modifier for this primitive keep
            // it as is; otherwise fall through and attach a new modifier to it.
            const SProgramModifierDesc* pModDesc = reinterpret_cast<const SProgramModifierDesc*>(param);
            if (CRTModSet_FindRuntimeModByPrimitive(pSet, pModDesc->m_primitiveId))
                return pSet;
        }
    }

    if (!pSet)
    {
        // Build the program set from a temporary descriptor. The 0x3C buffer is raw storage: its real
        // ctor/dtor (0xC0ACE0/0xC0A0A0) construct and destroy the descriptor's map/string members, so it
        // must not be a C++ auto-constructed local.
        DWORD descStorage[sizeof(CModDataSet) / sizeof(DWORD)];   // 4-byte-aligned raw 0x3C buffer
        CModDataSet* pTmpDesc = reinterpret_cast<CModDataSet*>(descStorage);
        CModDataSet_Construct(pTmpDesc);
        pSet = pPalette->CreateRuntimeModSet(id, name, pTmpDesc);
        CModDataSet_Destruct(pTmpDesc);
    }

    CRTMod* pModifier = static_cast<CRTMod*>(
        pSet->CreateAndAttachModifier(reinterpret_cast<int>(m_pOwner),
                                      static_cast<int>(id), static_cast<int>(param)));
    if (pModifier)
    {
        // The original dispatches these two modifier virtuals (slots 7 and 6); slot 7 is called with no
        // argument, so the reserved int is undefined in the original (a no-op in the CRTMod base).
        pModifier->Reserved07(0);
        pModifier->Reserved06(1);
    }
    return pSet;
}

// 0xC7DB00
int CFxModManager::RemoveProgramModifier(DWORD id, DWORD param)
{
    LString name(PROG_MODSET_NAME, 12);

    CRTModPalette* pPalette = FindPalette(id);
    if (!pPalette)
        return 0;

    CRTModSet* pSet = pPalette->FindModSet(name);
    if (!pSet)
        return 0;

    if (pSet->m_modifiers.size() > 1)
    {
        // More than one modifier on the program set: remove only this program's modifier.
        pSet->RemoveModifierBySourceId(static_cast<int>(param));
        return 1;   // the original returns the set pointer (nonzero)
    }

    // The program modifier is the last one: drop the whole set.
    pPalette->RemoveModSet(name);
    return 0;
}
