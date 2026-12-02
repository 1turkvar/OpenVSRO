#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LMap / LString over the pooled allocator

// CEEGlobalData (RTTI .?AVCEEGlobalData@@, primary vftable 0xE0F52C with one slot - the scalar
// deleting destructor). Root class, no base. Extent 0x18. It owns one pooled std::map at +0x0C that
// maps an effect-parameter name to the parameter object; the constructor/destructor only build and
// tear that map down. A second map, the creator registry, is referenced through a pointer at +0x08
// (filled by RegisterEffectType 0xCA8080) and is used by GetOrCreate to lazily build missing values.
//
// The decompiler inlined the whole VC8 _Tree surface (head-sentinel alloc 0xCA3D00, node alloc
// 0xCA2F20, lower_bound/insert/find 0xCA3800/0xCA7720/0xCA4010, recursive erase 0xCA59D0). Per the
// META-RULE those inlined template bodies are NOT reproduced; the member is declared as the real
// LMap and the compiler re-inlines them. Only the genuine logic survives as methods: FreeAllValues
// (0xCA5620, which free()s the mapped values - a plain clear() would not) and GetOrCreate (0xCA82F0).

// RTTI base of the SEEParameter<T> effect-parameter objects (classes.tsv). Not yet ported; only ever
// held and passed as a pointer here, so a forward declaration is enough.
struct IEEParameter;

// A creator registered per type name by RegisterEffectType 0xCA8080 (e.g. CreateVectorParameter
// 0xC91F50 = new SEEParameter<Vector>); GetOrCreate calls it with 0 to build a missing value.
typedef IEEParameter* (__cdecl* PFN_CreateEEParameter)(void*);
typedef LMap<LString, PFN_CreateEEParameter>::Type CEEParameterRegistry;   // the creator registry

class CEEGlobalData
{
public:
    // 0x0CA8280: install the vptr, store the registry pointer, default-construct the (empty) map and
    // zero m_field04. Allocating the map's head sentinel collapses into the LMap default ctor.
    CEEGlobalData(CEEParameterRegistry* pRegistry);
    // 0x0CA7A60 (vftable slot 0 via the thunk): FreeAllValues, then the map member dtor.
    virtual ~CEEGlobalData();

    // 0x0CA5620: release every mapped value with free() (NOT delete - preserved), then empty the map.
    void FreeAllValues();

    // 0x0CA82F0: look up name in m_mapParam; on a miss consult the creator registry, build the value,
    // insert it, and return it; return 0 if the name is not registered either.
    IEEParameter* GetOrCreate(const LString& name);

public:
    // vptr occupies +0x00.
    int                   m_field04;    // +0x04 - zeroed by the constructor; meaning not established
    CEEParameterRegistry* m_pRegistry;  // +0x08 - the creator registry (was m_contextValue)
    LMap<LString, IEEParameter*>::Type m_mapParam;   // +0x0C - name -> effect parameter
};

C_ASSERT(sizeof(LMap<LString, IEEParameter*>::Type) == 0x0C);
C_ASSERT(offsetof(CEEGlobalData, m_field04)   == 0x04);
C_ASSERT(offsetof(CEEGlobalData, m_pRegistry) == 0x08);
C_ASSERT(offsetof(CEEGlobalData, m_mapParam)  == 0x0C);
C_ASSERT(sizeof(CEEGlobalData) == 0x18);
