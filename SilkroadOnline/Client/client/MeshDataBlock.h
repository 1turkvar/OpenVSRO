#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LVector / LMap over the client's pooled allocator (allocator_nonthread)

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
    // ---- byte-exact opaque records (sizes are load-bearing; fields await their wave) ----
    struct Elem32 { unsigned char bytes[32]; };   // 32-byte vector element (vecA / vecD)
    struct Elem40 { unsigned char bytes[40]; };   // 40-byte vector element (vecB / vecC)

    // 0xBE0780 (runs from the pool New thunk 0xBE08B0): installs the vptr, default-constructs the five
    // empty containers and clears the trailing scalar. m_field04 is left uninitialized by the original;
    // it is zeroed here to avoid reading an indeterminate value.
    MeshDataBlock();

    // vtable slot 0 (dtor 0xBDFC50; scalar-deleting thunk 0xBE0820, compiler re-emitted): release all
    // five containers (reverse construction order) and reset their controls.
    virtual ~MeshDataBlock();

    // 0xBDEF20: clear every container (map, vecD, vecA, vecC, vecB) without releasing capacity; scalars
    // are untouched.
    void Clear();

public:
    // ---- byte layout (vptr occupies +0x00) ----------------------------------------------------------
    int                     m_field04;   // +0x04 (original ctor leaves this uninitialized)
    LVector<Elem32>::Type   m_vecA;      // +0x08  proxy +0x08, first +0x0C; stride 32
    LVector<Elem40>::Type   m_vecB;      // +0x18  proxy +0x18, first +0x1C; stride 40
    LVector<Elem40>::Type   m_vecC;      // +0x28  proxy +0x28, first +0x2C; stride 40
    LMap<unsigned int, unsigned int>::Type m_map;  // +0x38  pooled std::map (24-byte node); K/V foreign
    LVector<Elem32>::Type   m_vecD;      // +0x44  proxy +0x44, first +0x48; stride 32
    int                     m_field54;   // +0x54  ctor = 0
};

C_ASSERT(offsetof(MeshDataBlock, m_field04) == 0x04);
C_ASSERT(offsetof(MeshDataBlock, m_vecA)    == 0x08);
C_ASSERT(offsetof(MeshDataBlock, m_vecB)    == 0x18);
C_ASSERT(offsetof(MeshDataBlock, m_vecC)    == 0x28);
C_ASSERT(offsetof(MeshDataBlock, m_map)     == 0x38);
C_ASSERT(offsetof(MeshDataBlock, m_vecD)    == 0x44);
C_ASSERT(offsetof(MeshDataBlock, m_field54) == 0x54);
C_ASSERT(sizeof(MeshDataBlock) == 0x58);
C_ASSERT(sizeof(MeshDataBlock::Elem32) == 32 && sizeof(MeshDataBlock::Elem40) == 40);
