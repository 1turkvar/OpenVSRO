#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LVector / LList / LMap / LHashMap / LString over the pooled allocator
#include "CRTMesh.h"         // CRTMesh (ported, sizeof 0x20) + SMeshPrimitive; CRTMeshDynamic derives from it

// CRTGeometry (RTTI .?AVCRTGeometry@@; primary vftable 0xE0D888, slot 0 = scalar-deleting dtor 0xC40F80).
// Root polymorphic class, no base, sizeof 0xC8. It is the runtime-geometry node of the render tree: it
// owns a pooled vector of CRTMesh* runtime meshes, a pooled vector of material batches, a pooled map of
// named dual-hash caches, five pooled vectors of per-variant material-coverage slots and a pooled hash
// map of material-pair overrides, and it borrows a foreign resource / primitive / material graph.
//
// The foreign graph it walks (CCompoundObj owner, the resource/primitive/branch/material record classes
// and the batch CPU-buffer helpers) is not yet ported, so each foreign record is modelled below as the
// minimal sized typed view the recovered bodies touch, with named fields where derivable and DWORD
// fieldNN elsewhere, every view carrying C_ASSERTs on the accessed offsets and on its model size.
// Methods not reachable through a typed view are reached through the named __thiscall function pointers
// in CRTGeometry.cpp (VC2005 forbids a free __thiscall declaration, so the receiver is the first pointer
// parameter). They are unresolved externs in the FAST client_lib and resolve when their owners land.

class CCompoundObj;   // ported (CCompoundObj.cpp); only a borrowed pointer is stored here
template<class T> class IIndexBuffer;   // IIndexBuffer.h: the resource's per-level index buffers
class CVBStatic;                        // CVBStatic.h: the resource's static vertex buffers

// Pointer-target views whose full definition follows (or stays a borrowed foreign object).
struct SCRTGeometryPrimitiveElem;
struct SCRTGeometryCacheElem;
struct SCRTGeometryBatchElem;
struct SCRTGeometryBranchElem;
struct SCRTGeometryMaterialResourceElem;
struct SCRTGeometryResourceElem;
struct SCRTGeometryEffectElem;
class CResObject;

// --------------------------------------------------------------------------------------------------
// Owned container element value types (stored by value, so they need a complete definition).
// --------------------------------------------------------------------------------------------------

// A 6-byte triangle (three WORD indices) in a primitive's dynamic triangle vector.
struct SCRTGeometryTriangleElem
{
    WORD index0;        // +0x00
    WORD index1;        // +0x02
    WORD index2;        // +0x04
};
C_ASSERT(sizeof(SCRTGeometryTriangleElem) == 6);

// An 8-byte CPU-vertex pair in a primitive's dynamic pair vector.
struct SCRTGeometryPair8Elem { DWORD field00, field04; };
C_ASSERT(sizeof(SCRTGeometryPair8Elem) == 8);

// A 12-byte CPU-vertex triple in a primitive's dynamic triple vector.
struct SCRTGeometryTriple12Elem { DWORD field00, field04, field08; };
C_ASSERT(sizeof(SCRTGeometryTriple12Elem) == 12);

// A 32-byte CPU vertex record (primitive.cpuVertices element).
struct SCRTGeometryCpuVertexElem
{
    DWORD field00, field04, field08, field0C;
    DWORD field10, field14, field18, field1C;
};
C_ASSERT(sizeof(SCRTGeometryCpuVertexElem) == 0x20);

// One accepted index run inside a material-coverage slot (56 bytes). Produced by BuildMaterialCoverage.
struct SCRTGeometryRangeElem
{
    int    firstIndex;                                         // +0x00
    int    indexCount;                                         // +0x04
    int    baseVertex;                                         // +0x08  copied from source range (the draw's base vertex)
    int    vertexCount;                                        // +0x0C  copied from source range (the draw's vertex count)
    LVector<WORD>::Type indices;                               // +0x10  begin +0x14 the bone palette (stays empty in coverage:
                                                               //        CObjRendererVS uploads sourceRange's then)
    DWORD  field20;                                            // +0x20  temporary, initialized to zero; in a resource's
                                                               //        lightmap ranges the lightmap source (0xBC7F60)
    SCRTGeometryRangeElem* sourceRange;                        // +0x24  borrowed source range
    LVector<SCRTGeometryPrimitiveElem*>::Type primitives;      // +0x28  begin +0x2C (stays empty in coverage)
};
C_ASSERT(offsetof(SCRTGeometryRangeElem, indices) == 0x10);
C_ASSERT(offsetof(SCRTGeometryRangeElem, sourceRange) == 0x24);
C_ASSERT(offsetof(SCRTGeometryRangeElem, primitives) == 0x28);
C_ASSERT(sizeof(SCRTGeometryRangeElem) == 0x38);

// One material-coverage slot (44 bytes). CRTGeometry keeps five pooled vectors of these (one per variant).
struct SCRTGeometryMaterialSlotElem
{
    int    triangleCount;                                      // +0x00  sum(range.indexCount / 3)
    LVector<SCRTGeometryRangeElem>::Type ranges;               // +0x04  begin +0x08
    DWORD  field14;                                            // +0x14  copied from source slot
    DWORD  field18;                                            // +0x18  copied from source slot
    LVector<SCRTGeometryPrimitiveElem*>::Type primitives;      // +0x1C  begin +0x20
};
C_ASSERT(offsetof(SCRTGeometryMaterialSlotElem, ranges) == 0x04);
C_ASSERT(offsetof(SCRTGeometryMaterialSlotElem, primitives) == 0x1C);
C_ASSERT(sizeof(SCRTGeometryMaterialSlotElem) == 0x2C);

// A pooled named cache record (0x50): two DWORD->DWORD hash maps, allocated from pool 0x1114368.
struct SCRTGeometryCacheElem
{
    LHashMap<DWORD, DWORD>::Type valuesA;                      // +0x00
    LHashMap<DWORD, DWORD>::Type valuesB;                      // +0x28
};
C_ASSERT(offsetof(SCRTGeometryCacheElem, valuesB) == 0x28);
C_ASSERT(sizeof(SCRTGeometryCacheElem) == 0x50);

// --------------------------------------------------------------------------------------------------
// One runtime material batch (0x80). Pooled from 0x1114310; the first 0x30 bytes form the non-virtual
// geometry-data-stream portion. Batch meshes are borrowed CRTMesh* pointers.
// --------------------------------------------------------------------------------------------------
struct SCRTGeometryBatchElem
{
    DWORD  vertexBlendParam;                                   // +0x00  ctor sets 0xFFFFFFFF (-1)
    DWORD  field04;                                            // +0x04
    DWORD  vertexCapacity;                                     // +0x08
    DWORD  indexCapacity;                                      // +0x0C  indices, not triangles
    SCRTGeometryCpuVertexElem* vertexBuffer;                   // +0x10  owned raw buffer
    WORD*  indexBuffer;                                        // +0x14  owned raw buffer
    LVector<CRTMesh*>::Type meshes;                            // +0x18  begin +0x1C  (borrowed pointers)
    int    usedVertexCount;                                    // +0x28
    int    usedIndexCount;                                     // +0x2C
    DWORD  materialId;                                         // +0x30  ctor sets 0xFFFFFFFF (-1)
    float  diffuse[4];                                         // +0x34  source material +0x10..0x1C
    float  field44[4];                                         // +0x44  ctor 0.6,0.6,0.6,1
    float  specular[4];                                        // +0x54  source material +0x30..0x3C
    float  field64[4];                                         // +0x64  ctor 0,0,0,1
    float  power;                                              // +0x74  ctor 10, then source material +0x50
    DWORD  materialHandle;                                     // +0x78  BF8280 result: the material's texture
    DWORD  dwMaterialFlags;                                    // +0x7C  source material +0x70 (CObjRenderer MTRL_*)
};
C_ASSERT(offsetof(SCRTGeometryBatchElem, meshes) == 0x18);
C_ASSERT(offsetof(SCRTGeometryBatchElem, usedVertexCount) == 0x28);
C_ASSERT(offsetof(SCRTGeometryBatchElem, materialId) == 0x30);
C_ASSERT(offsetof(SCRTGeometryBatchElem, power) == 0x74);
C_ASSERT(sizeof(SCRTGeometryBatchElem) == 0x80);

// --------------------------------------------------------------------------------------------------
// Borrowed foreign-object prefix views (not owners of the foreign storage; only accessed offsets are
// modelled, DWORD arrays preserve the unexamined scalar regions).
// --------------------------------------------------------------------------------------------------

struct SCRTGeometryPrimitiveElem
{
    DWORD field00[14];                                         // +0x000..0x037
    DWORD materialId;                                          // +0x038
    DWORD field3C[29];                                         // +0x03C..0x0AF
    LVector<SCRTGeometryTriangleElem>::Type triangles;         // +0x0B0  begin +0x0B4
    DWORD fieldC0[4];                                          // +0x0C0..0x0CF
    LVector<SCRTGeometryPair8Elem>::Type dynamicPairs;         // +0x0D0  begin +0x0D4
    LVector<SCRTGeometryTriple12Elem>::Type dynamicTriples;    // +0x0E0  begin +0x0E4
    DWORD fieldF0[46];                                         // +0x0F0..0x1A7
    LVector<WORD>::Type materialIndices[5];                    // +0x1A8..0x1F7  first begin +0x1AC
    DWORD field1F8[3];                                         // +0x1F8..0x203
    DWORD field204, field208;                                  // +0x204, +0x208
    DWORD cpuVertexOffset;                                     // +0x20C
    DWORD cpuIndexOffset;                                      // +0x210
    LVector<SCRTGeometryCpuVertexElem>::Type cpuVertices;      // +0x214  begin +0x218
    LVector<WORD>::Type cpuIndices;                            // +0x224  begin +0x228
    DWORD field234[8];                                         // +0x234..0x253
    DWORD alternateFlag;                                       // +0x254
};
C_ASSERT(offsetof(SCRTGeometryPrimitiveElem, materialId) == 0x38);
C_ASSERT(offsetof(SCRTGeometryPrimitiveElem, triangles) == 0xB0);
C_ASSERT(offsetof(SCRTGeometryPrimitiveElem, dynamicPairs) == 0xD0);
C_ASSERT(offsetof(SCRTGeometryPrimitiveElem, dynamicTriples) == 0xE0);
C_ASSERT(offsetof(SCRTGeometryPrimitiveElem, materialIndices) == 0x1A8);
C_ASSERT(offsetof(SCRTGeometryPrimitiveElem, cpuVertices) == 0x214);
C_ASSERT(offsetof(SCRTGeometryPrimitiveElem, cpuIndices) == 0x224);
C_ASSERT(offsetof(SCRTGeometryPrimitiveElem, alternateFlag) == 0x254);
C_ASSERT(sizeof(SCRTGeometryPrimitiveElem) == 0x258);

struct SCRTGeometryBranchElem
{
    DWORD field00[7];                                          // +0x00..0x1B
    LVector<SCRTGeometryPrimitiveElem*>::Type primitives;      // +0x1C  begin +0x20
};
C_ASSERT(offsetof(SCRTGeometryBranchElem, primitives) == 0x1C);
C_ASSERT(sizeof(SCRTGeometryBranchElem) == 0x2C);

struct SCRTGeometryResourceElem
{
    enum
    {
        INDEX_BUFFER_COUNT = 5,          // one per level of detail (GetIndexBufferVariant)
        FLAG_TWO_SIDED     = 0x02,       // dwFlags: CObjRendererVS::RenderObjects draws it two-sided
        PASS_SKINNED       = 0x01,       // dwRenderPasses: the skinned / static mesh pass
        PASS_LIGHTMAP      = 0x02        // dwRenderPasses: the lightmap pass
    };
    void** vftable;                                            // +0x000  slot 1 returns 16-bit classification
    DWORD dwFlags;                                             // +0x004  FLAG_*
    DWORD field08[2];                                          // +0x008..0x00F
    WORD  wClassification;                                     // +0x010  0/1/5: the index buffer follows the LOD
    WORD  field12;                                             // +0x012
    DWORD field14[9];                                          // +0x014..0x037
    DWORD dwRenderPasses;                                      // +0x038  PASS_*
    DWORD field3C;                                             // +0x03C
    CVBStatic* pVertexBuffer;                                  // +0x040  the mesh vertices (CResObject::BuildSimpleVertexBuffer 0xBD37D0)
    IIndexBuffer<unsigned short>* apIndexBuffer[INDEX_BUFFER_COUNT]; // +0x044 by level of detail (NULL: use 0)
    IIndexBuffer<unsigned short>* pLightmapIndexBuffer;        // +0x058  the lightmap pass's own (NULL: apIndexBuffer)
    LVector<SCRTGeometryMaterialSlotElem>::Type materialSlots[5]; // +0x05C..0x0AB  per-variant source slots
    CVBStatic* pLightmapVertexBuffer;                          // +0x0AC  XYZ|NORMAL|TEX2 vertices of the lightmap pass
    LVector<SCRTGeometryMaterialSlotElem>::Type lightmapMaterialSlots[5]; // +0x0B0..0x0FF  the lightmap pass's slots
    DWORD field100[14];                                        // +0x100..0x137
    LVector<SCRTGeometryBranchElem*>::Type branches;           // +0x138  begin +0x13C
    DWORD field148[11];                                        // +0x148..0x173
    LVector<DWORD>::Type field174;                             // +0x174  only tested nonempty, stride 4
    DWORD field184[46];                                        // +0x184..0x23B
    void* materialSets[5];                                     // +0x23C..0x24F  borrowed foreign set pointers
    DWORD alternateFlag;                                       // +0x250
    DWORD field254[25];                                        // +0x254..0x2B7
    DWORD dwSkinned;                                           // +0x2B8  1: the static pass is skinned (bone palette)
};
C_ASSERT(offsetof(SCRTGeometryResourceElem, dwFlags) == 0x04);
C_ASSERT(offsetof(SCRTGeometryResourceElem, wClassification) == 0x10);
C_ASSERT(offsetof(SCRTGeometryResourceElem, dwRenderPasses) == 0x38);
C_ASSERT(offsetof(SCRTGeometryResourceElem, pVertexBuffer) == 0x40);
C_ASSERT(offsetof(SCRTGeometryResourceElem, apIndexBuffer) == 0x44);
C_ASSERT(offsetof(SCRTGeometryResourceElem, pLightmapIndexBuffer) == 0x58);
C_ASSERT(offsetof(SCRTGeometryResourceElem, materialSlots) == 0x5C);
C_ASSERT(offsetof(SCRTGeometryResourceElem, pLightmapVertexBuffer) == 0xAC);
C_ASSERT(offsetof(SCRTGeometryResourceElem, lightmapMaterialSlots) == 0xB0);
C_ASSERT(offsetof(SCRTGeometryResourceElem, branches) == 0x138);
C_ASSERT(offsetof(SCRTGeometryResourceElem, field174) == 0x174);
C_ASSERT(offsetof(SCRTGeometryResourceElem, materialSets) == 0x23C);
C_ASSERT(offsetof(SCRTGeometryResourceElem, alternateFlag) == 0x250);
C_ASSERT(offsetof(SCRTGeometryResourceElem, dwSkinned) == 0x2B8);
C_ASSERT(sizeof(SCRTGeometryResourceElem) == 0x2BC);   // the view ends at the last field read; CResObject is larger

struct SCRTGeometryMaterialResourceElem
{
    DWORD field00, field04, field08;                          // +0x00..0x0B
    void* rendererMaterial;                                   // +0x0C  BF8280 dispatches at pointee+0x50
    float diffuse[4];                                         // +0x10
    DWORD field20[4];                                         // +0x20..0x2F
    float specular[4];                                        // +0x30
    DWORD field40[4];                                         // +0x40..0x4F
    float power;                                              // +0x50
    DWORD field54[7];                                         // +0x54..0x6F
    DWORD dwMaterialFlags;                                    // +0x70  CObjRenderer / CObjRendererVS MTRL_*
};
C_ASSERT(offsetof(SCRTGeometryMaterialResourceElem, diffuse) == 0x10);
C_ASSERT(offsetof(SCRTGeometryMaterialResourceElem, specular) == 0x30);
C_ASSERT(offsetof(SCRTGeometryMaterialResourceElem, power) == 0x50);
C_ASSERT(sizeof(SCRTGeometryMaterialResourceElem) == 0x74);

// Owned modifier-data object (0x58) installed on the owner; built by the 0x70000 factory (C0B460),
// filled by C5D550, released by C061E0.
struct SCRTGeometryEffectElem
{
    void** vftable;                                           // +0x00  factory creates ModDataProgEquipPow
    DWORD type;                                               // +0x04  = 0x00070000
    DWORD field08, field0C, field10, field14, field18, field1C, field20;  // +0x08..0x23
    DWORD pair24[2];                                          // +0x24..0x2B
    void* resource;                                           // +0x2C  filled by C5D550
    DWORD field30, field34;                                  // +0x30, +0x34
    DWORD triple38[3];                                        // +0x38..0x43
    DWORD triple44[3];                                        // +0x44..0x4F
    DWORD field50, field54;                                  // +0x50, +0x54
};
C_ASSERT(offsetof(SCRTGeometryEffectElem, pair24) == 0x24);
C_ASSERT(offsetof(SCRTGeometryEffectElem, resource) == 0x2C);
C_ASSERT(offsetof(SCRTGeometryEffectElem, triple38) == 0x38);
C_ASSERT(offsetof(SCRTGeometryEffectElem, triple44) == 0x44);
C_ASSERT(sizeof(SCRTGeometryEffectElem) == 0x58);

// --------------------------------------------------------------------------------------------------

class CRTGeometry
{
public:
    CRTGeometry();                                             // 0xC40620
    virtual ~CRTGeometry();                                    // 0xC40910 (slot 0 -> deleting thunk 0xC40F80)

    // Runtime geometry lifecycle.
    BOOL InitializeRuntimeGeometry(CCompoundObj* owner, SCRTGeometryResourceElem* resource, int materialSet); // 0xC3FF50
    BOOL BuildRuntimeGeometry();                              // 0xC3F970
    void RebuildGeometryDataStreams();                        // 0xC38F50
    void BuildMaterialCoverage();                             // 0xC40A50
    void Clear();                                             // 0xC40710

    // Queries.
    int  CountGeometryTriangles() const;                     // 0xC39050
    int  CountGeometryVertices() const;                      // 0xC390C0
    void ApplyMeshState(int enabled);                        // 0xC392A0
    // 0xC35050 (index owner CRTGeometry): enable / disable mesh nIndex (out of range: nothing).
    void SetMeshState(int nIndex, int enabled);
    // The resource object m_resource views (SCRTGeometryResourceElem is the CResObject layout; the
    // view retires when CRTGeometry / CObjRendererVS switch to CResObject).
    CResObject* GetResourceObject() const    { return reinterpret_cast<CResObject*>(m_resource); }
    CRTMesh* FindMeshByPrimitive(SCRTGeometryPrimitiveElem* primitive) const; // 0xC39300
    // 0xC337C0 (index owner CRTMesh, but the body reads CRTGeometry's +0x04 / +0x28): the owner's level
    // of detail when the resource's classification is 0, 1 or 5, else 0 (the slot of apIndexBuffer).
    int  GetIndexBufferVariant() const;
    // 0xC35030 (index owner CRTMesh, but the body reads CRTGeometry's +0x28): the lightmap pass's index
    // buffer - the resource's own, else the level of detail's (as CObjRendererVS::SelectIndexBuffer).
    IIndexBuffer<unsigned short>* GetLightmapIndexBuffer() const;

    // Named dual-hash cache access.
    DWORD  FindNamedGeometryValueA(const LString& name, DWORD key);              // 0xC3A970
    DWORD  FindNamedGeometryValueB(const LString& name, DWORD key);              // 0xC3A9E0
    DWORD* SetNamedGeometryCacheValueA(const LString& name, DWORD key, DWORD value); // 0xC40230
    DWORD* SetNamedGeometryCacheValueB(const LString& name, DWORD key, DWORD value); // 0xC40340

    // Material-pair overrides and effect modifier data.
    BOOL SetMaterialPairOverride(unsigned first, unsigned second, DWORD value);  // 0xC3F880
    BOOL ConfigureGeometryEffectData(int modifierKey, const DWORD* pair24, int resourceId,
                                     DWORD field30, DWORD field34, const DWORD* triple38,
                                     const DWORD* triple44, DWORD field50, DWORD field54); // 0xC350A0

private:
    void ClearRuntimeMeshes();                               // 0xC3ACF0
    void ClearMaterialCoverage();                            // 0xC405C0

public:
    // vptr occupies +0x00.
    CCompoundObj*                                   m_owner;                  // +0x04  borrowed
    LVector<CRTMesh*>::Type                         m_meshes;                 // +0x08  owns pooled meshes
    LVector<SCRTGeometryBatchElem*>::Type           m_batches;                // +0x18  owns pooled batches
    SCRTGeometryResourceElem*                       m_resource;               // +0x28  borrowed
    int                                             m_materialSet;            // +0x2C  0..4
    LMap<LString, SCRTGeometryCacheElem*>::Type     m_namedCaches;            // +0x30  owns pooled caches
    CRTMesh*                                        m_alternateMesh;          // +0x3C  borrowed snapshot
    int                                             m_hasGeometryData;        // +0x40
    BYTE                                            m_materialCoverageBuilt;  // +0x44
    BYTE                                            m_padding45[3];           // +0x45
    LVector<SCRTGeometryMaterialSlotElem>::Type     m_materialSlots[5];       // +0x48  per-variant coverage
    DWORD                                           m_field98;                // +0x98  ctor writes 1
    LHashMap<DWORD, DWORD>::Type                    m_materialOverrides;      // +0x9C  packed-pair -> payload
    SCRTGeometryEffectElem*                         m_effectData;             // +0xC4  owned modifier data
};

C_ASSERT(sizeof(void*) == 4);
C_ASSERT(sizeof(LString) == 0x1C);
C_ASSERT(sizeof(LVector<CRTMesh*>::Type) == 0x10);
C_ASSERT(sizeof(LList<DWORD>::Type) == 0x0C);
C_ASSERT(sizeof(LMap<LString, SCRTGeometryCacheElem*>::Type) == 0x0C);
C_ASSERT(sizeof(LHashMap<DWORD, DWORD>::Type) == 0x28);
C_ASSERT(offsetof(CRTGeometry, m_owner) == 0x04);
C_ASSERT(offsetof(CRTGeometry, m_meshes) == 0x08);
C_ASSERT(offsetof(CRTGeometry, m_batches) == 0x18);
C_ASSERT(offsetof(CRTGeometry, m_resource) == 0x28);
C_ASSERT(offsetof(CRTGeometry, m_materialSet) == 0x2C);
C_ASSERT(offsetof(CRTGeometry, m_namedCaches) == 0x30);
C_ASSERT(offsetof(CRTGeometry, m_alternateMesh) == 0x3C);
C_ASSERT(offsetof(CRTGeometry, m_hasGeometryData) == 0x40);
C_ASSERT(offsetof(CRTGeometry, m_materialCoverageBuilt) == 0x44);
C_ASSERT(offsetof(CRTGeometry, m_materialSlots) == 0x48);
C_ASSERT(offsetof(CRTGeometry, m_field98) == 0x98);
C_ASSERT(offsetof(CRTGeometry, m_materialOverrides) == 0x9C);
C_ASSERT(offsetof(CRTGeometry, m_effectData) == 0xC4);
C_ASSERT(sizeof(CRTGeometry) == 0xC8);
