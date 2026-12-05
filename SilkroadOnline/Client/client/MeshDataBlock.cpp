#include "MeshDataBlock.h"

// 0x01113528 "S00062" (static initialiser 0xD793D0).
CMemPool<0x5330303036320000ui64, MeshDataBlock, 1000, 1> g_poolMeshDataBlock;

// 0xBE0780: the vptr is installed by the compiler; the four vectors and the map default-construct empty
// (each inlined control set to its empty state, the map allocating its _Tree sentinel head). The
// original also zeroes the trailing scalar; m_nKind is left indeterminate by the original and zeroed
// here for safety.
MeshDataBlock::MeshDataBlock()
    : m_nKind(0)
    , m_nBaseVertex(0)
{
}

// 0xBDFC50: the compiler destroys the members in reverse declaration order (m_vecD, m_map, m_vecC,
// m_vecB, m_vecA), matching the original's reverse-construction teardown; each release is the inlined
// std::vector / std::map destructor the META-RULE lets the library regenerate.
MeshDataBlock::~MeshDataBlock()
{
}

// 0xBDEF20 (+ tail 0xBD5DA0): empty every container without releasing capacity. The original clears in
// the order map, vecD, then (in the tail helper) vecA, vecC, vecB.
void MeshDataBlock::Clear()
{
    m_map.clear();
    m_vecD.clear();
    m_vecA.clear();
    m_vecC.clear();
    m_vecB.clear();
}
