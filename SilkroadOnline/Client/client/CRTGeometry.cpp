#include "CRTGeometry.h"
#include "CCompoundObj.h"    // m_owner->m_lodIndex (GetIndexBufferVariant)
#include "CGlobalObj.h"      // g_GlobalObj (0x01112FB0): the dynamic batching switch
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)
#include "EngineCommon/AllocPool.h"   // CAllocPool: the real engine pools backing the meshes/batches/caches
#include <new>                        // placement new over a pool block (the mapped object ctors)
#include <intrin.h>                   // __debugbreak

// The material-set bounds assert dialog used by the original (0x49E490, AL = continue/stop); declared
// locally as in CGWndBase.cpp rather than via BSDebug.h (whose BSAssertDialog is the 0x411480 variant).

// ==================================================================================================
// Foreign subsystem bindings reached from here. CCompoundObj is ported but these entries are not in
// its header; the resource/primitive/material record classes and the batch CPU-buffer / cache helpers
// are not yet ported. Each is reached through a named __thiscall function pointer (VC2005 forbids a
// free __thiscall declaration, so the ECX receiver is the first pointer parameter) or, for the two
// __cdecl factory/release helpers, a plain extern. They are unresolved externs in the FAST client_lib
// (a .lib with no exe link) and resolve when their owners land.
// ==================================================================================================

// --- the four pooled allocators (CAllocPool globals). Only their addresses are taken; the accessed
//     layout is the real CAllocPool view (EngineCommon/AllocPool.h). -------------------------------
extern char g_meshPool_1114260;         // 0x1114260  CRTMesh pool (0x20 objects)
extern char g_dynamicMeshPool_11142B8;  // 0x11142B8  CRTMeshDynamic pool (0x30 objects)
extern char g_batchPool_1114310;        // 0x1114310  SCRTGeometryBatchElem pool (0x80 objects)
extern char g_geometryCachePool_1114368;// 0x1114368  SCRTGeometryCacheElem pool (0x50 objects)

// --- effect modifier-data factory / release (free __cdecl) and the per-effect / owner thiscalls. ---
extern SCRTGeometryEffectElem* CreateGeometryEffectData_C0B460(int type);     // 0xC0B460
extern int ReleaseGeometryEffectData_C061E0(SCRTGeometryEffectElem* effect);  // 0xC061E0
extern BOOL (__thiscall* GeometryEffect_LoadResource_C5D550)(SCRTGeometryEffectElem* effect, int resourceId); // 0xC5D550
extern BOOL (__thiscall* CCompoundObj_SetResourceModifier)(CCompoundObj* owner, int key, DWORD type, SCRTGeometryEffectElem* effect); // 0xC2B200
extern void (__thiscall* CCompoundObj_SetAlternateFlag)(CCompoundObj* owner, int flag); // 0xC25410

// --- runtime mesh construction (CRTMeshDynamic is unported) / enable / release. --------------------
extern void (__thiscall* CRTMeshDynamic_Construct)(void* self);   // 0xC80590 (chains CRTMesh::CRTMesh)
extern void (__thiscall* CRTMesh_SetEnabled)(CRTMesh* mesh, int enabled); // 0xC33760 (writes mesh+0x10)
extern int  ReleaseRuntimeMesh_C38F20(CRTMesh* mesh);             // 0xC38F20 (dispatches on mesh+0x1C)

// --- material batch lifecycle + CPU-buffer helpers (owner '?', kept opaque on the batch view). ------
extern SCRTGeometryBatchElem* (__thiscall* ConstructMaterialBatch_C3E490)(SCRTGeometryBatchElem* batch); // 0xC3E490
extern void (__thiscall* DestroyGeometryDataStream_C3A5B0)(SCRTGeometryBatchElem* batch);                // 0xC3A5B0
extern int  (__thiscall* AllocateGeometryCpuBuffers_C64860)(SCRTGeometryBatchElem* batch);               // 0xC64860
extern int  (__thiscall* AppendGeometryCpuBuffers_C649A0)(SCRTGeometryBatchElem* batch, CRTMesh* mesh, DWORD* vertexOffset, int* indexOffset); // 0xC649A0

// --- named dual-hash cache record destruction (owner '?', on the cache view). ----------------------
extern void (__thiscall* DestroyGeometryCacheRecord_C3BAE0)(SCRTGeometryCacheElem* cache); // 0xC3BAE0

// --- borrowed resource / material-resource lookups (owner '?', member-like on the foreign views). ---
extern SCRTGeometryMaterialResourceElem* (__thiscall* Resource_FindMaterial_BC7FF0)(SCRTGeometryResourceElem* resource, int materialSet, DWORD materialId); // 0xBC7FF0
extern int   (__thiscall* Resource_GetMaterialSlotCount_BC8050)(SCRTGeometryResourceElem* resource, int materialSet); // 0xBC8050
extern DWORD (__thiscall* Material_GetHandle_BF8280)(SCRTGeometryMaterialResourceElem* material); // 0xBF8280

// ResObject.h assert path reproduced from the original material-set bounds check.
static const char s_szResObjectFile[] =
    "d:\\project\\silkroadonline\\tools & plugins\\simpleviewer\\objengine\\ResObject.h";

// --------------------------------------------------------------------------------------------------
// Pooled object helpers (the inlined tails of the original's pool pop / push-free paths).
// --------------------------------------------------------------------------------------------------

static CAllocPool* MeshPool()        { return reinterpret_cast<CAllocPool*>(&g_meshPool_1114260); }
static CAllocPool* DynamicMeshPool() { return reinterpret_cast<CAllocPool*>(&g_dynamicMeshPool_11142B8); }
static CAllocPool* BatchPool()       { return reinterpret_cast<CAllocPool*>(&g_batchPool_1114310); }
static CAllocPool* CachePool()       { return reinterpret_cast<CAllocPool*>(&g_geometryCachePool_1114368); }

// Return a pooled object's block to its pool's FIFO free list (inlined tail of CAllocPool::PushFree),
// releasing the whole pool once the last live object is returned.
static void PoolPushFree(CAllocPool* pool, void* object)
{
    void** block = reinterpret_cast<void**>(object);
    *block = reinterpret_cast<void*>(0xFEEDFEEE);          // free-list poison marker (-17891602)

    int* header = reinterpret_cast<int*>(object) - 2;      // 2-dword allocation header precedes the block
    header[1] = 0;
    ++pool->m_nFree;
    header[0] = 0;
    if (pool->m_pFreeHead)
        *reinterpret_cast<int**>(pool->m_pFreeTail) = header;
    else
        pool->m_pFreeHead = reinterpret_cast<DWORD*>(header);
    pool->m_pFreeTail = reinterpret_cast<DWORD*>(header);

    if (pool->m_nAlloc-- == 1)
        pool->FreeAll(FALSE);
}

// 0xC3A5B0 wrapper: check, destroy the data stream, return the block (used by ClearRuntimeMeshes).
static void ReleaseGeometryBatch(SCRTGeometryBatchElem* batch)
{
    CAllocPool* pool = BatchPool();
    pool->CheckFree(batch);
    DestroyGeometryDataStream_C3A5B0(batch);
    PoolPushFree(pool, batch);
}

// The named-cache release path used by Clear (CheckFree + C3BAE0 + pool push-free).
static void ReleaseDualHashCache(SCRTGeometryCacheElem* cache)
{
    CAllocPool* pool = CachePool();
    pool->CheckFree(cache);
    DestroyGeometryCacheRecord_C3BAE0(cache);
    PoolPushFree(pool, cache);
}

// 0xC401C0: a raw block from the cache pool with the two hash maps constructed over it (0xC40150).
static SCRTGeometryCacheElem* AllocateDualHashCache()
{
    CAllocPool* pool = CachePool();
    void* block = pool->Alloc();
    if (!block)
        return NULL;
    return new (block) SCRTGeometryCacheElem();
}

// --------------------------------------------------------------------------------------------------
// Lifecycle
// --------------------------------------------------------------------------------------------------

// 0xC40620
CRTGeometry::CRTGeometry()
{
    // The vptr and the container members (m_meshes, m_batches, m_namedCaches, m_materialSlots[5],
    // m_materialOverrides) are compiler-constructed here, matching the original's inlined
    // vector / string-tree / hash-map construction. Only the scalars are set explicitly.
    m_owner = NULL;
    m_resource = NULL;
    m_materialSet = 0;
    m_alternateMesh = NULL;
    m_hasGeometryData = 0;
    m_materialCoverageBuilt = 0;
    m_field98 = 1;
    m_effectData = NULL;
}

// 0xC40910 (reached from the slot-0 deleting thunk 0xC40F80, which the compiler generates).
CRTGeometry::~CRTGeometry()
{
    Clear();
    // m_materialOverrides, m_materialSlots[5], m_namedCaches, m_batches and m_meshes tear themselves
    // down here (compiler-generated reverse member destruction), matching the original's inlined
    // bucket / string-tree / vector teardown.
}

// 0xC3ACF0
void CRTGeometry::ClearRuntimeMeshes()
{
    // Batches first (they borrow the meshes), then the meshes themselves.
    for (LVector<SCRTGeometryBatchElem*>::Type::iterator it = m_batches.begin(); it != m_batches.end(); ++it)
        ReleaseGeometryBatch(*it);
    m_batches.clear();

    for (LVector<CRTMesh*>::Type::iterator mit = m_meshes.begin(); mit != m_meshes.end(); ++mit)
        ReleaseRuntimeMesh_C38F20(*mit);
    m_meshes.clear();
}

// 0xC405C0
void CRTGeometry::ClearMaterialCoverage()
{
    for (int variant = 0; variant < 5; ++variant)
        m_materialSlots[variant].clear();
    m_materialCoverageBuilt = 0;
}

// 0xC40710
void CRTGeometry::Clear()
{
    ClearRuntimeMeshes();

    // Release each named cache's pooled record in key order, then drop the map entries.
    for (LMap<LString, SCRTGeometryCacheElem*>::Type::iterator it = m_namedCaches.begin();
         it != m_namedCaches.end(); ++it)
        ReleaseDualHashCache(it->second);
    m_namedCaches.clear();

    ClearMaterialCoverage();

    // The override hash map clears its internal list and resets its nine bucket boundaries here.
    m_materialOverrides.clear();

    // BUG: Clear leaves m_alternateMesh dangling at a released mesh and does not reset
    // m_hasGeometryData (that is reset only by RebuildGeometryDataStreams).
    if (m_effectData)
    {
        ReleaseGeometryEffectData_C061E0(m_effectData);
        m_effectData = NULL;
    }
}

// --------------------------------------------------------------------------------------------------
// Runtime geometry build
// --------------------------------------------------------------------------------------------------

// 0xC3FF50
BOOL CRTGeometry::InitializeRuntimeGeometry(CCompoundObj* owner, SCRTGeometryResourceElem* resource, int materialSet)
{
    m_owner = owner;
    m_resource = resource;
    m_materialSet = materialSet;
    return BuildRuntimeGeometry();
}

// 0xC3F970
BOOL CRTGeometry::BuildRuntimeGeometry()
{
    ClearRuntimeMeshes();

    const int dynamicBatchEnabled = g_GlobalObj.IsDynamicBatchEnabled();   // 0x0111314C (g_GlobalObj + 0x19C)

    for (LVector<SCRTGeometryBranchElem*>::Type::iterator bit = m_resource->branches.begin();
         bit != m_resource->branches.end(); ++bit)
    {
        SCRTGeometryBranchElem* branch = *bit;
        for (LVector<SCRTGeometryPrimitiveElem*>::Type::iterator pit = branch->primitives.begin();
             pit != branch->primitives.end(); ++pit)
        {
            SCRTGeometryPrimitiveElem* primitive = *pit;

            // Eligible for dynamic batching when the global switch is on and the primitive carries both
            // dynamic CPU-vertex vectors.
            bool eligible = dynamicBatchEnabled != 0 &&
                            !primitive->dynamicPairs.empty() &&
                            !primitive->dynamicTriples.empty();

            // Allocate the runtime mesh from the matching pool. BUG: a failed pool Alloc is used
            // unchecked by the original (the vtable call below would then fault).
            CRTMesh* mesh;
            if (eligible)
            {
                void* block = DynamicMeshPool()->Alloc();
                mesh = reinterpret_cast<CRTMesh*>(block);
                if (mesh)
                    CRTMeshDynamic_Construct(mesh);        // 0xC80590
            }
            else
            {
                void* block = MeshPool()->Alloc();
                mesh = reinterpret_cast<CRTMesh*>(block);
                if (mesh)
                    new (mesh) CRTMesh();                   // 0xC336F0
            }

            // Virtual slot 1 = Initialize(primitive); the dynamic override is dispatched for a dynamic
            // mesh. On failure release only this mesh (BUG: earlier appended meshes/batches are kept).
            if (!mesh->Initialize(reinterpret_cast<SMeshPrimitive*>(primitive)))
            {
                ReleaseRuntimeMesh_C38F20(mesh);
                return FALSE;
            }

            if (primitive->alternateFlag && m_resource->alternateFlag)
            {
                m_alternateMesh = mesh;
                CCompoundObj_SetAlternateFlag(m_owner, 1);
            }
            m_meshes.push_back(mesh);

            if (!eligible)
                continue;

            // Group the mesh into the batch sharing its primitive's material id.
            SCRTGeometryPrimitiveElem* meshPrimitive =
                reinterpret_cast<SCRTGeometryPrimitiveElem*>(mesh->m_primitive);
            DWORD materialId = meshPrimitive->materialId;

            SCRTGeometryBatchElem* batch = NULL;
            for (LVector<SCRTGeometryBatchElem*>::Type::iterator batchIt = m_batches.begin();
                 batchIt != m_batches.end(); ++batchIt)
            {
                if ((*batchIt)->materialId == materialId)
                {
                    batch = *batchIt;
                    break;
                }
            }

            if (!batch)
            {
                void* block = BatchPool()->Alloc();
                batch = reinterpret_cast<SCRTGeometryBatchElem*>(block);
                if (batch)
                    ConstructMaterialBatch_C3E490(batch);   // 0xC3E490

                // BUG: the material lookup and handle results are assumed non-null before dereference.
                SCRTGeometryMaterialResourceElem* material =
                    Resource_FindMaterial_BC7FF0(m_resource, m_materialSet, materialId);
                DWORD handle = Material_GetHandle_BF8280(material);

                batch->materialId = materialId;
                batch->dwMaterialFlags = material->dwMaterialFlags;
                batch->materialHandle = handle;
                batch->diffuse[0] = material->diffuse[0];
                batch->diffuse[1] = material->diffuse[1];
                batch->diffuse[2] = material->diffuse[2];
                batch->diffuse[3] = material->diffuse[3];
                batch->specular[0] = material->specular[0];
                batch->specular[1] = material->specular[1];
                batch->specular[2] = material->specular[2];
                batch->specular[3] = material->specular[3];
                batch->power = material->power;

                m_batches.push_back(batch);
            }

            batch->meshes.push_back(mesh);
        }
    }

    return TRUE;
}

// 0xC38F50
void CRTGeometry::RebuildGeometryDataStreams()
{
    m_hasGeometryData = 0;
    for (LVector<SCRTGeometryBatchElem*>::Type::iterator it = m_batches.begin(); it != m_batches.end(); ++it)
    {
        SCRTGeometryBatchElem* batch = *it;
        AllocateGeometryCpuBuffers_C64860(batch);           // capacity sized from all meshes

        DWORD cpuVertexOffset = 0;
        int   cpuIndexOffset = 0;
        for (LVector<CRTMesh*>::Type::iterator mit = batch->meshes.begin(); mit != batch->meshes.end(); ++mit)
        {
            CRTMesh* mesh = *mit;
            if (mesh->m_field10)                            // mesh enabled (+0x10)
                AppendGeometryCpuBuffers_C649A0(batch, mesh, &cpuVertexOffset, &cpuIndexOffset);
        }
        if (batch->usedIndexCount > 0)
            m_hasGeometryData = 1;
    }
}

// --------------------------------------------------------------------------------------------------
// Queries
// --------------------------------------------------------------------------------------------------

// 0xC39050
int CRTGeometry::CountGeometryTriangles() const
{
    int total = 0;
    for (LVector<SCRTGeometryBatchElem*>::Type::const_iterator it = m_batches.begin();
         it != m_batches.end(); ++it)
        total += (*it)->usedIndexCount / 3;   // signed division, per batch
    return total;
}

// 0xC390C0
int CRTGeometry::CountGeometryVertices() const
{
    int total = 0;
    for (LVector<SCRTGeometryBatchElem*>::Type::const_iterator it = m_batches.begin();
         it != m_batches.end(); ++it)
        total += (*it)->usedVertexCount;
    return total;
}

// 0xC392A0
void CRTGeometry::ApplyMeshState(int enabled)
{
    for (LVector<CRTMesh*>::Type::iterator it = m_meshes.begin(); it != m_meshes.end(); ++it)
        CRTMesh_SetEnabled(*it, enabled);     // writes mesh+0x10; no rebuild
}

// 0xC35050
void CRTGeometry::SetMeshState(int nIndex, int enabled)
{
    if (nIndex >= 0 && nIndex < (int)m_meshes.size())
        CRTMesh_SetEnabled(m_meshes[nIndex], enabled);
}

// 0xC39300
CRTMesh* CRTGeometry::FindMeshByPrimitive(SCRTGeometryPrimitiveElem* primitive) const
{
    for (LVector<CRTMesh*>::Type::const_iterator it = m_meshes.begin(); it != m_meshes.end(); ++it)
    {
        CRTMesh* mesh = *it;
        if (reinterpret_cast<void*>(mesh->m_primitive) == reinterpret_cast<void*>(primitive))
            return mesh;
    }
    return NULL;
}

// 0xC337C0
int CRTGeometry::GetIndexBufferVariant() const
{
    WORD wClassification = m_resource->wClassification;
    if (wClassification < 2 || wClassification == 5)
        return m_owner->m_lodIndex;
    return 0;
}

// 0xC35030
IIndexBuffer<unsigned short>* CRTGeometry::GetLightmapIndexBuffer() const
{
    if (m_resource->pLightmapIndexBuffer)
        return m_resource->pLightmapIndexBuffer;
    int nVariant = GetIndexBufferVariant();
    if (!m_resource->apIndexBuffer[nVariant])
        nVariant = 0;
    return m_resource->apIndexBuffer[nVariant];
}

// --------------------------------------------------------------------------------------------------
// Named dual-hash cache access
// --------------------------------------------------------------------------------------------------

// 0xC3A970
DWORD CRTGeometry::FindNamedGeometryValueA(const LString& name, DWORD key)
{
    LMap<LString, SCRTGeometryCacheElem*>::Type::iterator it = m_namedCaches.find(name);
    if (it == m_namedCaches.end())
        return 0;
    SCRTGeometryCacheElem* cache = it->second;
    LHashMap<DWORD, DWORD>::Type::iterator found = cache->valuesA.find(key);
    return (found != cache->valuesA.end()) ? found->second : 0;
}

// 0xC3A9E0
DWORD CRTGeometry::FindNamedGeometryValueB(const LString& name, DWORD key)
{
    LMap<LString, SCRTGeometryCacheElem*>::Type::iterator it = m_namedCaches.find(name);
    if (it == m_namedCaches.end())
        return 0;
    SCRTGeometryCacheElem* cache = it->second;
    LHashMap<DWORD, DWORD>::Type::iterator found = cache->valuesB.find(key);
    return (found != cache->valuesB.end()) ? found->second : 0;
}

// 0xC40230
DWORD* CRTGeometry::SetNamedGeometryCacheValueA(const LString& name, DWORD key, DWORD value)
{
    LMap<LString, SCRTGeometryCacheElem*>::Type::iterator it = m_namedCaches.find(name);
    SCRTGeometryCacheElem* cache;
    if (it == m_namedCaches.end())
    {
        cache = AllocateDualHashCache();
        m_namedCaches.insert(std::make_pair(name, cache));
    }
    else
    {
        cache = it->second;
    }
    DWORD& slot = cache->valuesA[key];    // hash_map::operator[] inserts the key if absent
    slot = value;
    return &slot;
}

// 0xC40340
DWORD* CRTGeometry::SetNamedGeometryCacheValueB(const LString& name, DWORD key, DWORD value)
{
    LMap<LString, SCRTGeometryCacheElem*>::Type::iterator it = m_namedCaches.find(name);
    SCRTGeometryCacheElem* cache;
    if (it == m_namedCaches.end())
    {
        cache = AllocateDualHashCache();
        m_namedCaches.insert(std::make_pair(name, cache));
    }
    else
    {
        cache = it->second;
    }
    DWORD& slot = cache->valuesB[key];
    slot = value;
    return &slot;
}

// --------------------------------------------------------------------------------------------------
// Material-pair overrides and effect modifier data
// --------------------------------------------------------------------------------------------------

// 0xC3F880
BOOL CRTGeometry::SetMaterialPairOverride(unsigned first, unsigned second, DWORD value)
{
    // Override material indices run 0..17; anything larger is rejected.
    if (first > 0x11 || second > 0x11)
        return FALSE;

    DWORD packedPair = ((first & 0xFFFF) << 16) | (second & 0xFFFF);   // first high WORD, second low WORD
    LHashMap<DWORD, DWORD>::Type::iterator it = m_materialOverrides.find(packedPair);
    if (it == m_materialOverrides.end())
    {
        // Not present: a nonzero payload inserts; a zero payload is a no-op but still succeeds.
        if (value)
            m_materialOverrides.insert(std::make_pair(packedPair, value));
    }
    else
    {
        // Present: a nonzero payload updates in place; a zero payload erases the override.
        if (value)
            it->second = value;
        else
            m_materialOverrides.erase(it);
    }
    return TRUE;
}

// 0xC350A0
BOOL CRTGeometry::ConfigureGeometryEffectData(int modifierKey, const DWORD* pair24, int resourceId,
                                              DWORD field30, DWORD field34, const DWORD* triple38,
                                              const DWORD* triple44, DWORD field50, DWORD field54)
{
    // BUG: the old effect is released before the replacement is known to load/install successfully.
    if (m_effectData)
    {
        ReleaseGeometryEffectData_C061E0(m_effectData);
        m_effectData = NULL;
    }

    // BUG: the factory result is dereferenced without a null check.
    SCRTGeometryEffectElem* effect = CreateGeometryEffectData_C0B460(0x70000);
    effect->type = 0x70000;
    effect->pair24[0] = pair24[0];
    effect->pair24[1] = pair24[1];

    if (!GeometryEffect_LoadResource_C5D550(effect, resourceId))
    {
        ReleaseGeometryEffectData_C061E0(effect);
        return FALSE;
    }

    effect->field30 = field30;
    effect->field34 = field34;
    effect->triple38[0] = triple38[0];
    effect->triple38[1] = triple38[1];
    effect->triple38[2] = triple38[2];
    effect->triple44[0] = triple44[0];
    effect->triple44[1] = triple44[1];
    effect->triple44[2] = triple44[2];
    effect->field50 = field50;
    effect->field54 = field54;

    if (!CCompoundObj_SetResourceModifier(m_owner, modifierKey, 0x70000, effect))
    {
        ReleaseGeometryEffectData_C061E0(effect);
        return FALSE;
    }

    m_effectData = effect;
    return TRUE;
}

// --------------------------------------------------------------------------------------------------
// Material coverage
// --------------------------------------------------------------------------------------------------

// 0xC40A50
void CRTGeometry::BuildMaterialCoverage()
{
    // The resource's classification (virtual slot 1, 16-bit) gates coverage: nonzero means "skip".
    typedef unsigned short (__thiscall* FnResourceClassify)(SCRTGeometryResourceElem*);
    FnResourceClassify classify = reinterpret_cast<FnResourceClassify>(m_resource->vftable[1]);
    if (classify(m_resource))
        return;

    m_materialCoverageBuilt = 0;

    if (m_materialSet > 4 &&
        !BSAssertDialog(495, s_szResObjectFile, "(iMtrlID >= 0) && (iMtrlID < MATERIALSET_MAXCOUNTMAX)"))
        __debugbreak();

    // Require the selected material-set pointer and a nonempty resource descriptor vector.
    if (!m_resource->materialSets[m_materialSet])
        return;
    if (m_resource->field174.empty())
        return;

    int slotCount = Resource_GetMaterialSlotCount_BC8050(m_resource, m_materialSet);
    if (slotCount <= 0)
        return;

    // Detection: scan source variant 0; only slots with a nonzero triangle count participate. The run
    // is rebuilt only if at least one of their primitives maps to a disabled runtime mesh.
    bool disabledFound = false;
    LVector<SCRTGeometryMaterialSlotElem>::Type& sourceSlots0 = m_resource->materialSlots[0];
    for (int slotIndex = 0; slotIndex < slotCount && !disabledFound; ++slotIndex)
    {
        SCRTGeometryMaterialSlotElem& sourceSlot = sourceSlots0[slotIndex];
        if (!sourceSlot.triangleCount)
            continue;
        for (LVector<SCRTGeometryPrimitiveElem*>::Type::iterator pit = sourceSlot.primitives.begin();
             pit != sourceSlot.primitives.end(); ++pit)
        {
            // BUG: FindMeshByPrimitive result is dereferenced (+0x10) without a null check.
            CRTMesh* mesh = FindMeshByPrimitive(*pit);
            if (!mesh->m_field10)                 // a disabled mesh forces a rebuild
            {
                disabledFound = true;
                break;
            }
        }
    }

    if (!disabledFound)
        return;

    // Rebuild the accepted index runs for all five material variants.
    for (int variant = 0; variant < 5; ++variant)
    {
        LVector<SCRTGeometryMaterialSlotElem>::Type& outputSlots = m_materialSlots[variant];
        // BUG: resized only when empty; a stale nonempty vector shorter than slotCount faults below.
        if (outputSlots.empty())
            outputSlots.resize(slotCount);

        LVector<SCRTGeometryMaterialSlotElem>::Type& sourceSlots = m_resource->materialSlots[variant];

        // The 56-byte range accumulator is shared across all output slots of this variant; its nested
        // vectors stay empty in this path. firstIndex/indexCount and runningIndex carry across slots.
        SCRTGeometryRangeElem tempRange;
        tempRange.firstIndex = 0;
        tempRange.indexCount = 0;
        tempRange.baseVertex = 0;
        tempRange.vertexCount = 0;
        tempRange.field20 = 0;
        tempRange.sourceRange = NULL;
        int runningIndex = 0;

        for (int slotIndex = 0; slotIndex < slotCount; ++slotIndex)
        {
            SCRTGeometryMaterialSlotElem& outputSlot = outputSlots[slotIndex];
            // ClearMaterialSlot (0xBE1DC0): reset the triangle count and both nested vectors.
            outputSlot.triangleCount = 0;
            outputSlot.ranges.clear();
            outputSlot.primitives.clear();

            SCRTGeometryMaterialSlotElem& sourceSlot = sourceSlots[slotIndex];
            outputSlot.field18 = sourceSlot.field18;
            outputSlot.field14 = sourceSlot.field14;
            if (!sourceSlot.triangleCount)
                continue;

            for (LVector<SCRTGeometryRangeElem>::Type::iterator rit = sourceSlot.ranges.begin();
                 rit != sourceSlot.ranges.end(); ++rit)
            {
                SCRTGeometryRangeElem& sourceRange = *rit;
                tempRange.baseVertex = sourceRange.baseVertex;
                tempRange.vertexCount = sourceRange.vertexCount;
                tempRange.sourceRange = &sourceRange;

                for (LVector<SCRTGeometryPrimitiveElem*>::Type::iterator ppit = sourceRange.primitives.begin();
                     ppit != sourceRange.primitives.end(); ++ppit)
                {
                    SCRTGeometryPrimitiveElem* primitive = *ppit;
                    // BUG: result dereferenced (+0x10) without a null check.
                    CRTMesh* mesh = FindMeshByPrimitive(primitive);

                    int nIndices;
                    if (!primitive->dynamicPairs.empty() && !primitive->dynamicTriples.empty())
                        nIndices = 3 * static_cast<int>(primitive->triangles.size());   // dynamic: 6-byte triangles
                    else
                        nIndices = static_cast<int>(primitive->materialIndices[variant].size()); // WORD indices

                    if (mesh->m_field10)          // enabled: extend the current run
                    {
                        tempRange.indexCount += nIndices;
                    }
                    else                          // disabled: flush any pending run and skip this span
                    {
                        if (tempRange.indexCount > 0)
                            outputSlot.ranges.push_back(tempRange);
                        tempRange.firstIndex = runningIndex + nIndices;
                        tempRange.indexCount = 0;
                    }
                    runningIndex += nIndices;
                }

                // Flush any run reaching the end of this source range; runs never merge across ranges.
                if (tempRange.indexCount > 0)
                {
                    outputSlot.ranges.push_back(tempRange);
                    tempRange.firstIndex = runningIndex;
                    tempRange.indexCount = 0;
                }
            }

            // RecountMaterialTriangles (0xBCB100): triangleCount = sum(range.indexCount / 3).
            int triangleCount = 0;
            for (LVector<SCRTGeometryRangeElem>::Type::iterator rit2 = outputSlot.ranges.begin();
                 rit2 != outputSlot.ranges.end(); ++rit2)
                triangleCount += rit2->indexCount / 3;
            outputSlot.triangleCount = triangleCount;
        }
    }

    m_materialCoverageBuilt = 1;
}
