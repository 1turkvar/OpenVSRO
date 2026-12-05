#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LVector / LMap over the client's pooled allocator (allocator_nonthread)
#include "EngineCommon/MemPool.h"   // CMemPool (g_poolMeshDataBlock)

class CPrimMesh;
class CRTBranch;
struct MtlMeshDataBatch;
struct FaceDataBlock;

// MeshDataBlock (RTTI .?AVMeshDataBlock@@, vftable ??_7MeshDataBlock@@6B@ @0x00E0B508, single slot =
// the virtual destructor). Root class, size 0x58.
//
// A per-object render-data aggregate: it owns four pooled std::vector members and one pooled std::map,
// plus two trailing scalar ints. The decompiler emitted the whole std::vector / std::map template
// surface inline (checked-iterator grow/erase/destroy, the _Tree AllocateTreeNode sentinel and the
// recursive node teardown). Per the port META-RULE those inlined bodies are NOT reproduced as separate
// functions: the members are declared as the real pooled library types (LVector<T>::Type / LMap<K,V>)
// and the compiler re-inlines every accessor / grow / clear / destroy body. Only the genuine lifecycle
// (ctor 0xBE0780, destructor 0xBDFC50, Clear 0xBDEF20) is ported.
//
// EXACT byte layout verified against the ctor (0xBE0780), the destructor (0xBDFC50, which releases the
// five containers in reverse order) and Clear (0xBDEF20 + its tail helper 0xBD5DA0, which clears all
// five without shrinking). Each pooled std::vector control is 0x10 (proxy+first+last+end, _SECURE_SCL=1,
// matches CPrimMesh); each std::map control is 0x0C (proxy+head+size, matches CPMLLayer).
//
// The container ELEMENT / KEY / VALUE types are foreign render records not recoverable from this dump;
// they are modelled as byte-exact opaque structs whose SIZES are load-bearing (they fix the strides the
// inlined accessors divide by: 32 / 40 / 40 for the vectors, a 24-byte _Tree node for the map, 32 for
// the trailing vector). This is the CPrimMesh / ModDataMtrl precedent (opaque ElemN pending the wave
// that ports those record classes). Because the elements are treated as POD here, clear()/dtor do not
// run any per-element record destructor the original ran (sub_BCF6F0 / sub_BD5040 / sub_BD4F50 /
// sub_BDD210 / sub_BD6820 / sub_BDB360); that is deferred with the element record classes.
class MeshDataBlock
{
public:
    enum
    {
        KIND_MESH     = 0,   // m_nKind: XYZ|NORMAL|TEX1 vertices (32 bytes, m_vecA)
        KIND_SKINNED  = 1,   // m_nKind: bone-skinned XYZB2|NORMAL|TEX1 vertices (40 bytes, m_vecB)
        KIND_LIGHTMAP = 2    // m_nKind: XYZ|NORMAL|TEX2 lightmap vertices (40 bytes, m_vecC)
    };

    // ---- byte-exact opaque records (sizes are load-bearing; fields await their wave) ----
    struct Elem32 { unsigned char bytes[32]; };   // 32-byte vector element (vecA / vecD)
    struct Elem40 { unsigned char bytes[40]; };   // 40-byte vector element (vecB / vecC)
    // 32-byte bone palette entry (m_vecD): the skeleton bone index the render range uploads; the rest
    // awaits the MeshDataBlock port.
    struct BonePaletteEntry
    {
        WORD  wBoneIndex;          // +0x00
        BYTE  reserved02[30];      // +0x02
    };

    // 0xBE0780 (runs from the pool New thunk 0xBE08B0): installs the vptr, default-constructs the five
    // empty containers and clears the trailing scalar. m_nKind is left uninitialized by the original;
    // it is zeroed here to avoid reading an indeterminate value.
    MeshDataBlock();

    // vtable slot 0 (dtor 0xBDFC50; scalar-deleting thunk 0xBE0820, compiler re-emitted): release all
    // five containers (reverse construction order) and reset their controls.
    virtual ~MeshDataBlock();

    // 0xBDEF20: clear every container (map, vecD, vecA, vecC, vecB) without releasing capacity; scalars
    // are untouched.
    void Clear();

    // 0xBCB520: the vertex count of the block's kind (m_vecA / m_vecB / m_vecC).
    int GetVertexCount() const
    {
        switch (m_nKind)
        {
        case KIND_MESH:     return static_cast<int>(m_vecA.size());
        case KIND_SKINNED:  return static_cast<int>(m_vecB.size());
        case KIND_LIGHTMAP: return static_cast<int>(m_vecC.size());
        }
        return 0;
    }

    // --- declared for the render-buffer builders of CResObject; bodies follow with the MeshDataBlock
    //     port (unported, analysis in the index under owner MeshDataBlock) --------------------------------
    // 0xBD3350 (original __stdcall(block, &mesh->geometry, &nNewBones)): the mesh's bones fit next to the
    // block's (g_GlobalObj.m_nMaxSkinBones); *pnNewBones counts the bones the block does not hold yet.
    BOOL CanAddMeshBones(const CPrimMesh* pMesh, int* pnNewBones);
    // 0xBE3540: convert pMesh's vertices into the block and build its face data and level-of-detail
    // index lists into pFace (pBranch: the skeleton the bones bind to).
    BOOL BuildFaceDataAndLods(MtlMeshDataBatch* pBatch, CRTBranch* pBranch, CPrimMesh* pMesh,
                              FaceDataBlock* pFace, BOOL bLod);

public:
    // ---- byte layout (vptr occupies +0x00) ----------------------------------------------------------
    int                     m_nKind;     // +0x04 KIND_* (MtlMeshDataBatch::AddMesh; the ctor leaves it unset)
    LVector<Elem32>::Type   m_vecA;      // +0x08  KIND_MESH vertices; stride 32
    LVector<Elem40>::Type   m_vecB;      // +0x18  KIND_SKINNED vertices; stride 40
    LVector<Elem40>::Type   m_vecC;      // +0x28  KIND_LIGHTMAP vertices; stride 40
    LMap<unsigned int, unsigned int>::Type m_map;  // +0x38  pooled std::map (24-byte node); K/V foreign
    LVector<BonePaletteEntry>::Type m_vecD; // +0x44  the bone palette (stride 32; the first WORD of an entry is the
                                         //        skeleton bone index the render range uploads)
    int                     m_nBaseVertex; // +0x54 ctor = 0: the block's first vertex in the resource's
                                         //        vertex buffer (CResObject's Create*VertexBuffer)
};

C_ASSERT(offsetof(MeshDataBlock, m_nKind) == 0x04);
C_ASSERT(offsetof(MeshDataBlock, m_vecA)    == 0x08);
C_ASSERT(offsetof(MeshDataBlock, m_vecB)    == 0x18);
C_ASSERT(offsetof(MeshDataBlock, m_vecC)    == 0x28);
C_ASSERT(offsetof(MeshDataBlock, m_map)     == 0x38);
C_ASSERT(offsetof(MeshDataBlock, m_vecD)    == 0x44);
C_ASSERT(offsetof(MeshDataBlock, m_nBaseVertex) == 0x54);
C_ASSERT(sizeof(MeshDataBlock) == 0x58);
C_ASSERT(sizeof(MeshDataBlock::Elem32) == 32 && sizeof(MeshDataBlock::Elem40) == 40);
C_ASSERT(sizeof(MeshDataBlock::BonePaletteEntry) == 32);

// 0x01113528: the MeshDataBlock pool ("S00062"; static initialiser 0xD793D0).
extern CMemPool<0x5330303036320000ui64, MeshDataBlock, 1000, 1> g_poolMeshDataBlock;
