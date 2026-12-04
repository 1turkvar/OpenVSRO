#include "CRTModDriver.h"

// --------------------------------------------------------------------------------------------------
// CFxModManager and CRTModPalette are ported (CFxModManager.h / CRTModPalette.h via CRTModDriver.h), so
// the driver calls their real members. CRTAniMixer is still unported and modelled as the minimal typed
// view the driver touches, reached through the typed __thiscall function pointer below (VC2005 forbids a
// free __thiscall declaration, so the ECX receiver is the first pointer parameter). The CRTModSet method
// entries below are reached the same way (CRTModSet is ported but these are not yet in its header). They
// are unresolved externs in the FAST client_lib (a .lib with no exe link) and resolve when their owners
// land.
// --------------------------------------------------------------------------------------------------

// One animation-mixer entry. Only the driven set at +0x44 is read; the rest is unexamined.
struct SAniEntry
{
    DWORD      field00[17];     // +0x00..+0x43  (unexamined)
    CRTModSet* pModSet;         // +0x44  the modifier set this animation entry drives
};
C_ASSERT(offsetof(SAniEntry, pModSet) == 0x44);

// --- CRTModSet methods used here (CRTModSet is ported, but these entries are not yet declared in its
//     header, so they are reached by address with the exact __thiscall signature).
extern void (__thiscall* CRTModSet_RefreshModifiers)(CRTModSet* pSet);                      // 0xC7B140 (index: free; walks the set's modifier list, vtable slot 7)
extern void (__thiscall* CRTModSet_SetModifierSetActive)(CRTModSet* pSet, int bActive);     // 0xC7B300
extern void (__thiscall* CRTModSet_SetModifierSetValue56)(CRTModSet* pSet, DWORD value);    // 0xC7B3A0
// 0xC7B490 (index: SetAllModifiersEnabled): pass the region-change offset to every modifier (slot 13).
extern void (__thiscall* CRTModSet_OnRegionShift)(CRTModSet* pSet, const D3DXVECTOR3* pOffset);
extern void (__thiscall* CRTModSet_SetNameAndType)(CRTModSet* pSet, const LString* pName, DWORD value); // 0xC7CB00 (index: SetModifierNameAndType; +0x18=value, +0x1C=name)
extern int  (__thiscall* CRTModSet_IsHighPriority)(CRTModSet* pSet);                         // 0xC77DA0 (flags&1 at +0x54)
extern void (__thiscall* CRTModSet_sub_C7B350)(CRTModSet* pSet, DWORD mode);                 // 0xC7B350 (index: free; the C472E0 active-set value walk)
// The render-pass forwards (each walks the set's modifier list; the modifier type of CRTModSet's
// LList<void*> list is not modelled yet, so these stay by address).
extern void (__thiscall* CRTModSet_Reset)(CRTModSet* pSet);                                   // 0xC7B3F0 (every modifier's slot 3)
extern void (__thiscall* CRTModSet_SetRange)(CRTModSet* pSet, SCompoundMaterial* pMaterial,
                                             DWORD* pModifierFlags);                          // 0xC7B4E0
extern void (__thiscall* CRTModSet_SetParameters)(CRTModSet* pSet, DWORD dwMaterialId,
                                                  SCompoundMaterial* pMaterial,
                                                  DWORD* pModifierFlags);                     // 0xC7B540 (type-2 modifiers' slot 4)
extern void (__thiscall* CRTModSet_SetModValue)(CRTModSet* pSet, DWORD* pModifierFlags);     // 0xC7B5A0
extern void (__thiscall* CRTModSet_SetModTrackValue)(CRTModSet* pSet, DWORD dwMaterialId,
                                                     DWORD* pModifierFlags);                  // 0xC7B600 (type-2 modifiers' slot 5)

// --- CRTAniMixer (unported) ---  returns the 12-byte std::list<SAniEntry*> control block for nAniType.
extern LList<SAniEntry*>::Type* (__thiscall* CRTAniMixer_GetAniTypeList)(CRTAniMixer* pMixer, int nAniType); // 0xC52A30 (this+36+12*nAniType, nAniType<2)

// Name of the implicit "program modifier" set (12 chars).
static const char PROG_MODSET_NAME[] = "!prog_modset";

// --------------------------------------------------------------------------------------------------

// 0xC47520
CRTModDriver::CRTModDriver()
{
    // The vptr store and the three container allocations (list sentinel, tree head) are the compiler-
    // emitted member construction; only the two source pointers are explicitly nulled.
    m_pModSource = NULL;
    m_pAniMixer = NULL;
}

// 0xC47110
CRTModDriver::~CRTModDriver()
{
    Clear();
    // m_namedValues, m_aniSets and m_activeSets tear themselves down here (compiler-generated reverse
    // member destruction), matching the original's inlined tree/vector/list teardown.
}

// 0xC437B0
BOOL CRTModDriver::SetModDriverSources(CFxModManager* pModSource, CRTAniMixer* pAniMixer)
{
    m_pModSource = pModSource;
    m_pAniMixer = pAniMixer;
    return TRUE;
}

// 0xC475E0
BOOL CRTModDriver::ActivateModSet(const LString& name, DWORD value)
{
    m_namedValues[name] = value;

    LMap<DWORD, CRTModPalette*>::Type& palettes = m_pModSource->m_palettes;
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
    {
        CRTModSet* pSet = it->second->FindModSet(name);
        if (!pSet)
            continue;

        CRTModSet_SetNameAndType(pSet, &name, value);

        // If this set is already active the original returns here, so later palettes are not visited.
        bool bAlreadyActive = false;
        for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        {
            if (*active == pSet)
            {
                bAlreadyActive = true;
                break;
            }
        }
        if (bAlreadyActive)
            return TRUE;

        CRTModSet_RefreshModifiers(pSet);
        CRTModSet_SetModifierSetActive(pSet, 1);
        if (CRTModSet_IsHighPriority(pSet))
            m_activeSets.push_front(pSet);
        else
            m_activeSets.push_back(pSet);
    }
    return TRUE;
}

// 0xC47810
BOOL CRTModDriver::ActivateProgramModSet(DWORD id, DWORD param)
{
    m_pModSource->CreateProgramModifier(id, param);
    LString name(PROG_MODSET_NAME, 12);
    return ActivateModSet(name, 0);
}

// 0xC465D0
BOOL CRTModDriver::DeactivateProgramModSet(DWORD id, DWORD param)
{
    CRTModPalette* pPalette = m_pModSource->FindPalette(id);
    if (!pPalette)
        return FALSE;

    LString name(PROG_MODSET_NAME, 12);
    CRTModSet* pSet = pPalette->FindModSet(name);

    // If the FX manager owned it as a program modifier and removed it, we are done.
    if (m_pModSource->RemoveProgramModifier(id, param))
        return TRUE;

    // Otherwise unlink the set from m_activeSets and deactivate it by name.
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if (*active == pSet)
        {
            m_activeSets.erase(active);
            break;
        }
    }
    return DeactivateModSet(name);
}

// 0xC46130
BOOL CRTModDriver::DeactivateModSet(const LString& name)
{
    LMap<LString, DWORD>::Type::iterator found = m_namedValues.find(name);
    if (found == m_namedValues.end())
        return FALSE;
    m_namedValues.erase(found);

    LMap<DWORD, CRTModPalette*>::Type& palettes = m_pModSource->m_palettes;
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
    {
        CRTModSet* pSet = it->second->FindModSet(name);
        if (!pSet)
            continue;
        CRTModSet_RefreshModifiers(pSet);
        for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        {
            if (*active == pSet)
            {
                m_activeSets.erase(active);
                break;
            }
        }
    }
    return TRUE;
}

// 0xC46580
void CRTModDriver::Clear()
{
    m_activeSets.clear();
    m_aniSets.clear();
    ClearNamedModSets();
}

// 0xC45FA0
void CRTModDriver::ClearNamedModSets()
{
    LMap<DWORD, CRTModPalette*>::Type& palettes = m_pModSource->m_palettes;
    for (LMap<LString, DWORD>::Type::iterator named = m_namedValues.begin(); named != m_namedValues.end(); ++named)
    {
        const LString& name = named->first;
        for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
        {
            CRTModSet* pSet = it->second->FindModSet(name);
            if (!pSet)
                continue;
            CRTModSet_RefreshModifiers(pSet);
            for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
            {
                if (*active == pSet)
                {
                    m_activeSets.erase(active);
                    break;
                }
            }
        }
    }
    m_namedValues.clear();
}

// 0xC46AB0
void CRTModDriver::ReactivateAllModSets()
{
    m_activeSets.clear();

    LMap<DWORD, CRTModPalette*>::Type& palettes = m_pModSource->m_palettes;

    // 1. Re-add each palette's current active (program) set.
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
    {
        CRTModSet* pSet = m_pModSource->GetActiveSet(it->first);
        if (pSet)
        {
            CRTModSet_RefreshModifiers(pSet);
            m_activeSets.push_back(pSet);
        }
    }

    // 2. Re-apply every named value across every palette.
    for (LMap<LString, DWORD>::Type::iterator named = m_namedValues.begin(); named != m_namedValues.end(); ++named)
    {
        const LString& name = named->first;
        DWORD value = named->second;
        for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
        {
            CRTModSet* pSet = it->second->FindModSet(name);
            if (!pSet)
                continue;
            CRTModSet_SetNameAndType(pSet, &name, value);
            CRTModSet_RefreshModifiers(pSet);
            if (CRTModSet_IsHighPriority(pSet))
                m_activeSets.push_front(pSet);
            else
                m_activeSets.push_back(pSet);
        }
    }
}

// 0xC44F40
void CRTModDriver::SetNamedModsValue(DWORD id, DWORD value)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        CRTModSet* pSet = *active;
        if (pSet->m_dw04 == id)                 // CRTModSet+0x04 = the set id
            CRTModSet_SetModifierSetValue56(pSet, value);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        CRTModSet* pSet = *ani;
        if (pSet->m_dw04 == id)
            CRTModSet_SetModifierSetValue56(pSet, value);
    }
}

// 0xC47380
void CRTModDriver::OnRegionShift(const D3DXVECTOR3* pOffset)
{
    RebuildAniSets();
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        CRTModSet_OnRegionShift(*active, pOffset);
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
        CRTModSet_OnRegionShift(*ani, pOffset);
}

// 0xC472E0
void CRTModDriver::RefreshActiveMods(DWORD mode)
{
    RebuildAniSets();
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        CRTModSet_sub_C7B350(*active, mode);
}

// 0xC471E0
void CRTModDriver::RebuildAniSets()
{
    m_aniSets.clear();
    if (!m_pAniMixer)
        return;

    for (int nAniType = 0; nAniType < 2; ++nAniType)
    {
        LList<SAniEntry*>::Type& entries = *CRTAniMixer_GetAniTypeList(m_pAniMixer, nAniType);
        for (LList<SAniEntry*>::Type::iterator entry = entries.begin(); entry != entries.end(); ++entry)
        {
            CRTModSet* pSet = (*entry)->pModSet;
            if (pSet)
                m_aniSets.push_back(pSet);
        }
    }
}

// ---- the render-pass hooks (CObjRendererVS) ------------------------------------------------------

// 0xC44FF0
void CRTModDriver::ResetModifiers()
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        CRTModSet_Reset(*active);
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
        CRTModSet_Reset(*ani);
}

// 0xC45110
void CRTModDriver::SetModifierRange(DWORD dwSetId, SCompoundMaterial* pMaterial, DWORD* pModifierFlags)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if ((*active)->m_dw04 == dwSetId)
            CRTModSet_SetRange(*active, pMaterial, pModifierFlags);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        if ((*ani)->m_dw04 == dwSetId)
            CRTModSet_SetRange(*ani, pMaterial, pModifierFlags);
    }
}

// 0xC452B0
void CRTModDriver::SetModifierValue(DWORD dwSetId, DWORD* pModifierFlags)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if ((*active)->m_dw04 == dwSetId)
            CRTModSet_SetModValue(*active, pModifierFlags);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        if ((*ani)->m_dw04 == dwSetId)
            CRTModSet_SetModValue(*ani, pModifierFlags);
    }
}

// 0xC451E0
void CRTModDriver::SetModifierParameters(DWORD dwSetId, DWORD dwMaterialId, SCompoundMaterial* pMaterial,
                                         DWORD* pModifierFlags)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if ((*active)->m_dw04 == dwSetId)
            CRTModSet_SetParameters(*active, dwMaterialId, pMaterial, pModifierFlags);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        if ((*ani)->m_dw04 == dwSetId)
            CRTModSet_SetParameters(*ani, dwMaterialId, pMaterial, pModifierFlags);
    }
}

// 0xC45360
void CRTModDriver::SetModifierValues(DWORD dwSetId, DWORD dwMaterialId, DWORD* pModifierFlags)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if ((*active)->m_dw04 == dwSetId)
            CRTModSet_SetModTrackValue(*active, dwMaterialId, pModifierFlags);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        if ((*ani)->m_dw04 == dwSetId)
            CRTModSet_SetModTrackValue(*ani, dwMaterialId, pModifierFlags);
    }
}
