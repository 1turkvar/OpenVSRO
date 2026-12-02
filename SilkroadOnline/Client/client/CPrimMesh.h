#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CPrim.h"    // base: CPrim : public IPrim (sizeof 0x38, LString m_name, LVector<int> m_elements)

// CPrimMesh (RTTI .?AVCPrimMesh@@, vftable 0x00E0C7D4, 5 slots) : public CPrim.
//
// Source compiland: "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\PrimMesh.cpp".
// The renderable mesh primitive: the ".bms" container (magic "JMXVBMS 0110", CPrim::m_formatType = 1,
// selector case 1 of CPrim::CheckFileSignature). It is pooled through
// CMemPool<"S00065", CPrimMesh, 1000, 1> (ResourceMgr.cpp, g_poolPrimMesh @0x1113630); the ctor runs
// from the pool's New() thunk AllocPrimMesh (0xBE8B20).
//
// CPrimMesh carries the full parsed geometry of one mesh: the compiler emitted the entire
// std::vector<T> template surface (ctor/size/operator[]/resize/insert/_Insert_n/_Ucopy/_Umove/destroy
// and the per-element scalar-deleting-destructor thunks) once per distinct element type into
// PrimMesh.obj, so the IDA owner "CPrimMesh" spans ~146 addresses. Per the port META-RULE those inlined
// template instantiations are NOT reproduced as separate functions; the members below are declared as
// the real pooled library types (LString / LVector<T>::Type) and the compiler re-inlines every one of
// those accessor/grow/teardown bodies. Only the genuine logic (lifecycle + the .bms load/save) is ported.
//
// EXACT byte layout (G904, verified against the ctor 0xC1B600, the factored field-init 0xC1B430, the
// factored teardown 0xC1A0A0, the base-region teardown 0xC16940 and the destructor 0xC1A3C0). sizeof 0x258.
//
// Three embedded sub-objects are foreign classes not yet ported; they are modelled here as byte-exact
// typed structs and constructed/destroyed through their real externs (house rule: a local typed struct
// for an UNPORTED foreign subobject is allowed). Their internal fields belong to their own port:
//   - MeshBlock   (RTTI vftable 0x00E0C7CC, 0x40 bytes) @ +0x204  ctor 0xC1ABF0 / dtor 0xC16890
//   - GeoSubBlock (0x3C bytes)                            @ +0x13C  ctor 0xC1AB90 / dtor 0xC16620
// The element record structs (ElemN, sizeof == N) are likewise opaque pending the loader wave; only
// their sizes are load-bearing here (they fix the vector strides the accessors divide by: 44/52/80/6/
// 6/8/12/4 for the geometry vectors, 28 for the pooled sub-vector, 24 for the trailing vector).
class CPrimMesh : public CPrim
{
public:
    // ---- byte-exact records / foreign sub-objects (sizes are load-bearing; fields await their wave) ----
    struct Elem44 { unsigned char bytes[44]; };   // +0x80 vector element
    struct Elem52 { unsigned char bytes[52]; };   // +0x90 vector element
    struct Elem80 { unsigned char bytes[80]; };   // +0xA0 vector element
    struct Elem6  { unsigned char bytes[6];  };   // +0xB0 / +0xC0 vector element
    struct Elem8  { unsigned char bytes[8];  };   // +0xD0 vector element
    struct Elem12 { unsigned char bytes[12]; };   // +0xE0 vector element
    struct Elem28 { unsigned char bytes[28]; };   // +0x178 pooled sub-vector element
    struct Elem24 { unsigned char bytes[24]; };   // +0x248 trailing vector element

    // GeoSubBlock: 0x3C-byte sub-object @ +0x13C (ctor 0xC1AB90, dtor 0xC16620). Opaque pending its port.
    struct GeoSubBlock { unsigned char bytes[0x3C]; };
    // MeshBlock: 0x40-byte polymorphic sub-object @ +0x204 (vftable 0x00E0C7CC, ctor 0xC1ABF0,
    // dtor 0xC16890). Opaque pending its port.
    struct MeshBlock { unsigned char bytes[0x40]; };

    // 0xC1B600 (runs from AllocPrimMesh/New): base CPrim::CPrim already set the name/elements empty and
    // m_formatType = 0xFFFF; this installs the CPrimMesh vftable, re-selects m_formatType = 1 (.bms),
    // seeds the geometry scalar/float defaults (gravity 9.8, friction 0.95, inverted ±1e37 bounds) and
    // constructs the two foreign sub-objects. All string/vector members default-construct empty.
    CPrimMesh();

    // vtable slot 0 (dtor 0xC1A3C0; scalar-deleting thunk 0xC1AF40, compiler re-emitted). NOT YET PORTED.
    virtual ~CPrimMesh();

    // vtable slot 1 (0xC1C170) overrides CPrim::OnQueryName: open the .bms named by the argument and load
    // the whole mesh (header, sub-meshes, vertices, bones, bounding, navigation...). NOT YET PORTED.
    virtual int OnQueryName(void* pNamePath, int nContext);

    // vtable slot 2 (0xC16940) overrides CPrim::ClearElements: release the mesh's owned resources (the
    // base child handles, the pooled nodes, and the own vectors/strings). NOT YET PORTED.
    virtual void ClearElements();

    // vtable slot 3 (0xC124C0) overrides CPrim::WriteNameToArchive: write the name (base), then, when
    // nContext is set, append the serialized scalar m_serializedFlag (+0x1F8). PORTED.
    virtual int WriteNameToArchive(void* pArchive, int nContext);

    // vtable slot 4 (0xC12510) overrides CPrim::OnValidate: run the base validate, then, when nUserData
    // is set, read the serialized scalar m_serializedFlag (+0x1F8) back from the archive. PORTED.
    virtual int OnValidate(int nContext, int nUserData);

public:
    // ---- CPrimMesh-added members (CPrim occupies +0x00..+0x37) ------------------------------------
    int         m_field38;        // +0x38  ctor = -1 (cached index / handle, -1 == unset)
    int         m_field3C;        // +0x3C  ctor = 0
    int         m_field40;        // +0x40  ctor = 0
    LString     m_str1;           // +0x44  pooled narrow string (0x1C)
    LString     m_str2;           // +0x60  pooled narrow string (0x1C)
    int         m_field7C;        // +0x7C  ctor = 0
    LVector<Elem44>::Type m_vec44;  // +0x80  (proxy +0x80, first +0x84; stride 44)
    LVector<Elem52>::Type m_vec52;  // +0x90  stride 52
    LVector<Elem80>::Type m_vec80;  // +0xA0  stride 80
    LVector<Elem6>::Type  m_vec6a;  // +0xB0  stride 6
    LVector<Elem6>::Type  m_vec6b;  // +0xC0  stride 6
    LVector<Elem8>::Type  m_vec8;   // +0xD0  stride 8
    LVector<Elem12>::Type m_vec12;  // +0xE0  stride 12
    LVector<int>::Type    m_vec4;   // +0xF0  stride 4
    int         m_field100;       // +0x100 ctor = 0
    float       m_f104;           // +0x104 ctor = 0.0
    float       m_f108;           // +0x108 ctor = 0.0
    float       m_f10C;           // +0x10C ctor = 1.0
    float       m_gravity;        // +0x110 ctor = 9.8
    float       m_f114;           // +0x114 ctor = 1.0
    float       m_f118;           // +0x118 ctor = 0.0
    float       m_friction;       // +0x11C ctor = 0.95
    int         m_field120;       // +0x120 ctor = 2
    float       m_boundMinX;      // +0x124 ctor = +1e37
    float       m_boundMinY;      // +0x128 ctor = +1e37
    float       m_boundMinZ;      // +0x12C ctor = +1e37
    float       m_boundMaxX;      // +0x130 ctor = -1e37
    float       m_boundMaxY;      // +0x134 ctor = -1e37
    float       m_boundMaxZ;      // +0x138 ctor = -1e37
    GeoSubBlock m_geoSub;         // +0x13C foreign sub-object (ctor 0xC1AB90 / dtor 0xC16620)
    LVector<Elem28>::Type m_vec28;  // +0x178 pooled sub-vector (per-element dtor 0x65B220; stride 28)
    LString     m_str3;           // +0x188 pooled narrow string (0x1C)
    int         m_field1A4;       // +0x1A4 ctor = 0
    LVector<unsigned short>::Type m_wideVec[5]; // +0x1A8 five vectors of 16-bit (0x50 total)
    int         m_serializedFlag; // +0x1F8 ctor = 1; written by WriteNameToArchive, read by OnValidate
    void*       m_node1FC;        // +0x1FC ctor = 0 (pooled node, released via 0xBEBB20)
    int         m_field200;       // +0x200 ctor = 0
    MeshBlock   m_meshBlock;      // +0x204 foreign polymorphic sub-object (ctor 0xC1ABF0 / dtor 0xC16890)
    LVector<Elem24>::Type m_vec24;  // +0x244 (proxy +0x244, first +0x248; stride 24)
    void*       m_node254;        // +0x254 ctor = 0 (pooled node, released via a global CAllocPool)
};

C_ASSERT(sizeof(CPrimMesh)                      == 0x258);
C_ASSERT(offsetof(CPrimMesh, m_field38)         == 0x38);
C_ASSERT(offsetof(CPrimMesh, m_str1)            == 0x44);
C_ASSERT(offsetof(CPrimMesh, m_str2)            == 0x60);
C_ASSERT(offsetof(CPrimMesh, m_field7C)         == 0x7C);
C_ASSERT(offsetof(CPrimMesh, m_vec44)           == 0x80);
C_ASSERT(offsetof(CPrimMesh, m_vec52)           == 0x90);
C_ASSERT(offsetof(CPrimMesh, m_vec80)           == 0xA0);
C_ASSERT(offsetof(CPrimMesh, m_vec6a)           == 0xB0);
C_ASSERT(offsetof(CPrimMesh, m_vec6b)           == 0xC0);
C_ASSERT(offsetof(CPrimMesh, m_vec8)            == 0xD0);
C_ASSERT(offsetof(CPrimMesh, m_vec12)           == 0xE0);
C_ASSERT(offsetof(CPrimMesh, m_vec4)            == 0xF0);
C_ASSERT(offsetof(CPrimMesh, m_field100)        == 0x100);
C_ASSERT(offsetof(CPrimMesh, m_gravity)         == 0x110);
C_ASSERT(offsetof(CPrimMesh, m_field120)        == 0x120);
C_ASSERT(offsetof(CPrimMesh, m_boundMinX)       == 0x124);
C_ASSERT(offsetof(CPrimMesh, m_boundMaxX)       == 0x130);
C_ASSERT(offsetof(CPrimMesh, m_geoSub)          == 0x13C);
C_ASSERT(offsetof(CPrimMesh, m_vec28)           == 0x178);
C_ASSERT(offsetof(CPrimMesh, m_str3)            == 0x188);
C_ASSERT(offsetof(CPrimMesh, m_field1A4)        == 0x1A4);
C_ASSERT(offsetof(CPrimMesh, m_wideVec)         == 0x1A8);
C_ASSERT(offsetof(CPrimMesh, m_serializedFlag)  == 0x1F8);
C_ASSERT(offsetof(CPrimMesh, m_node1FC)         == 0x1FC);
C_ASSERT(offsetof(CPrimMesh, m_field200)        == 0x200);
C_ASSERT(offsetof(CPrimMesh, m_meshBlock)       == 0x204);
C_ASSERT(offsetof(CPrimMesh, m_vec24)           == 0x244);
C_ASSERT(offsetof(CPrimMesh, m_node254)         == 0x254);
C_ASSERT(sizeof(CPrimMesh::Elem44) == 44 && sizeof(CPrimMesh::Elem52) == 52);
C_ASSERT(sizeof(CPrimMesh::Elem80) == 80 && sizeof(CPrimMesh::Elem6)  == 6);
C_ASSERT(sizeof(CPrimMesh::Elem8)  == 8  && sizeof(CPrimMesh::Elem12) == 12);
C_ASSERT(sizeof(CPrimMesh::Elem28) == 28 && sizeof(CPrimMesh::Elem24) == 24);
C_ASSERT(sizeof(CPrimMesh::GeoSubBlock) == 0x3C && sizeof(CPrimMesh::MeshBlock) == 0x40);
