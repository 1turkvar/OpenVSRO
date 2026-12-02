#pragma once

#include <windows.h>
#include <stddef.h>

// CRTMesh (RTTI .?AVCRTMesh@@, primary vftable 0xE0D848 with two slots). Root class, no base, size
// 0x20. It borrows a primitive resource and owns two raw buffers sized from that primitive's vertex
// count (there is no embedded STL container or pool in CRTMesh itself). CRTMeshDynamic derives from it.
//
// Wave status: the lifecycle (constructor 0xC336F0, virtual destructor 0xC33720, Initialize slot 1
// 0xC34DA0) is ported here. Slot 0 of the two-slot vftable is the VIRTUAL DESTRUCTOR: the entry points at
// CRTMesh's compiler-generated scalar-deleting thunk (0xC34D80), which runs the destructor body 0xC33720
// and optionally frees the object. Modelling it as a virtual dtor (rather than a bogus non-destructor
// "VFunc0") lets derived scalar-deleting-dtor overrides such as CRTMeshDynamic bind at slot 0.
// The four geometry/skinning members (TransformVerticesIntoBounds 0xC362C0, MapSkinnedTrianglePoint
// 0xC3AFA0, SkinNavigationVertices 0xC3B320, FindSkinnedNavigationTriangle 0xC3B630) are DEFERRED: their
// bodies iterate the borrowed primitive's vertex/triangle records whose element layout is a foreign
// unported type; they are left for the wave that ports that primitive class. The dead body 0xC36D40 is
// not ported.

// Minimal typed view of the primitive's vertex vector at primitive+0x254 (a checked-vector control
// whose begin/end bound 12-byte vertex records). Only the accessed fields are modelled.
struct SMeshVertexVector
{
    void* allocatorOrFirst;      // +0x00
    char* begin;                 // +0x04
    char* end;                   // +0x08
};

struct SMeshPrimitive
{
    unsigned char gap_00[0x254];
    SMeshVertexVector* vertexVector;  // +0x254 - pointer to the vertex vector control
};
C_ASSERT(offsetof(SMeshPrimitive, vertexVector) == 0x254);

class CRTMesh
{
public:
    CRTMesh();                                   // 0x0C336F0
    virtual ~CRTMesh();                          // vftable slot 0 (dtor body 0x0C33720; scalar-deleting thunk 0x0C34D80)
    virtual int Initialize(SMeshPrimitive* primitive);  // vftable slot 1 (0x0C34DA0)

    // Deferred geometry/skinning members (non-virtual; bodies left for the primitive-layout wave):
    void TransformVerticesIntoBounds();          // 0x0C362C0
    int  MapSkinnedTrianglePoint();              // 0x0C3AFA0
    void SkinNavigationVertices();               // 0x0C3B320
    int  FindSkinnedNavigationTriangle();        // 0x0C3B630

    // vptr occupies +0x00.
    SMeshPrimitive* m_primitive;   // +0x04 - borrowed; not released by the destructor
    int             m_field08;     // +0x08
    int             m_field0C;     // +0x0C
    int             m_field10;     // +0x10 - constructed to 1
    void*           m_bufferA;     // +0x14 - owned, new[8 * vertexCount]
    void*           m_bufferB;     // +0x18 - owned, new[12 * vertexCount]
    unsigned char   m_flag1C;      // +0x1C
    unsigned char   gap_1D[3];     // +0x1D
};

C_ASSERT(offsetof(CRTMesh, m_primitive) == 0x04);
C_ASSERT(offsetof(CRTMesh, m_field10)   == 0x10);
C_ASSERT(offsetof(CRTMesh, m_bufferA)   == 0x14);
C_ASSERT(offsetof(CRTMesh, m_bufferB)   == 0x18);
C_ASSERT(offsetof(CRTMesh, m_flag1C)    == 0x1C);
C_ASSERT(sizeof(CRTMesh) == 0x20);
