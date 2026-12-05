#pragma once

#include <windows.h>
#include <d3d9.h>                        // D3DLIGHT9, D3DLIGHT_DIRECTIONAL
#include <stddef.h>

#include "BSLib/PoolStl.h"               // LVector<T>::Type, LString
#include "ObjGeneralInfo.h"              // embedded m_generalInfo (ported, sizeof 0x2C)
#include "EngineCommon/MemPool.h"        // CMemPool (the CRTDunBlock pool)
#include "NavMesh_new/RTNavMeshDungeon.h"// SNavDungeonGrid (the dungeon cell grid, shared type)
#include "FogParameter.h"                // CRTDunBlock slot 5
#include "SLight.h"                      // CRTDunBlock slot 9

class CJArchiveFm;
class CFrustum;

// CDungeonObj (RTTI .?AVCDungeonObj@@, vftable 0xE0D228, 7 slots; sizeof 0x19C). The loaded dungeon
// object of the object engine: a set of render blocks (CRTDunBlock), a cell grid keyed by packed cell
// coordinate, a directional light and two string lists, deserialized from a ".dof" archive
// ("JMXVDOF 0101"). Source: objengine/DungeonObj.cpp. One class per file.

// -------------------------------------------------------------------------------------------------
// CRTDunBlock (RTTI unrecovered; 0x148 bytes; its own batch). CDungeonObj allocates these from a pool
// and only touches the fields below, so it is modeled here as a sized block with a named vtable for
// the one slot CDungeonObj calls (the scalar deleting destructor) and the name accessor.
// -------------------------------------------------------------------------------------------------
class CRTDunBlock;

struct CRTDunBlockVtbl
{
    void*          (__thiscall* ScalarDeletingDtor)(CRTDunBlock* self, int flags); // slot 0
    // slots 1 / 2 (CICPlayer 0x9D7830 / 0x9D7880): the block's index into the dungeon's string lists
    // A (the dungeon names) / B (the floor labels).
    int            (__thiscall* GetNameIndex)(CRTDunBlock* self);
    int            (__thiscall* GetFloorIndex)(CRTDunBlock* self);
    // slot 3 (+0x0C; SWorld::PrepareRegionArea 0xA2ACD0): the block placed at the dungeon nav mesh's
    // position of the block.
    void           (__thiscall* SetPosition)(CRTDunBlock* self, const Vector3* pPosition);
    // slot 4 (+0x10; SWorld::PrepareRegionArea): the block's resources prepared (the linked blocks of
    // the current one, while the loading screen runs).
    void           (__thiscall* Prepare)(CRTDunBlock* self);
    // slots 5 .. 9 (SWorld::DrawDungeonWorld 0xA255C0; CRTDunBlock 0xC66A50 / 0xC66A60 / 0xC66D70 /
    // 0xC687C0 / 0xC6AC70): the block's fog, its ambient colour, its models queued on the renderer,
    // the per-frame update of its objects in the frustum, the light nearest to a point (*pnIndex its
    // index or -1; pnIndex may be NULL).
    FogParameter*  (__thiscall* GetFogParameters)(CRTDunBlock* self);
    D3DCOLOR       (__thiscall* GetAmbientColor)(CRTDunBlock* self);
    void           (__thiscall* QueueRenderObjects)(CRTDunBlock* self);
    void           (__thiscall* Update)(CRTDunBlock* self, DWORD dwElapsed, CFrustum* pFrustum);
    SLight*        (__thiscall* FindNearestLight)(CRTDunBlock* self, const D3DXVECTOR3* pPosition, int* pnIndex);
    // slot 10 (+0x28; SWorld::IntersectVisibleWorld 0xA142B0, after Prepare): the block's geometry hit
    // by the segment pStart -> pEnd, *pHit the hit point.
    BOOL           (__thiscall* IntersectSegment)(CRTDunBlock* self, const D3DXVECTOR3* pStart,
                                                  const D3DXVECTOR3* pEnd, D3DXVECTOR3* pHit);
    const LString* (__thiscall* GetName)(CRTDunBlock* self);                       // slot 11 (+0x2C)
    // slot 12 (+0x30; SMapDungeon::EnsureResource 0xA39240): the block's bounds (min.xyz, max.xyz).
    const float*   (__thiscall* GetBounds)(CRTDunBlock* self);
    void*           reserved13;                                                    // slot 13
    // slots 14 / 15 (0xC66AB0 / 0xC66AC0; SWorld::DrawPlainWaterSurfaces): the outline of the block's
    // portal (four points) and the portal id.
    LVector<D3DXVECTOR3>::Type* (__thiscall* GetPortalVertices)(CRTDunBlock* self);
    int            (__thiscall* GetPortalId)(CRTDunBlock* self);
};

class CRTDunBlock
{
public:
    CRTDunBlockVtbl* vtbl;          // +0x00
    CDungeonObj*     owner;         // +0x04  set to the owning CDungeonObj after allocation
    DWORD            loadedFlag;    // +0x08  lazy-load marker (dead editor path only)
    BYTE             reserved0C[8]; // +0x0C
    DWORD            flags;         // +0x14  bit0 => the block is "flagged"
    BYTE             reserved18[0x148 - 0x18];
};
C_ASSERT(sizeof(CRTDunBlock) == 0x148);
C_ASSERT(offsetof(CRTDunBlock, owner) == 0x04);
C_ASSERT(offsetof(CRTDunBlock, flags) == 0x14);

// The pool CDungeonObj draws its blocks from (global 0x11140A0, tag "S00007"). Defined by the
// CRTDunBlock batch; here only declared so the New thunk and the inlined Delete can reach it.
extern CMemPool<0x5330303030370000ui64, CRTDunBlock, 100, 1> g_dunBlockPool;

// 0xC20BF0: g_dunBlockPool.AllocateConstructed (New). Kept as an extern thunk while CRTDunBlock's
// constructor (0xC6D410) is unported; it collapses to g_dunBlockPool.New() when CRTDunBlock ports.
extern CRTDunBlock* (__thiscall* DunBlockPool_New)(void* pPool);

// 0xC6F1D0: CRTDunBlock::LoadArchive (unported) - read one block from the archive.
extern void (__thiscall* CRTDunBlock_LoadArchive)(CRTDunBlock* pBlock, CJArchiveFm* ar);

// -------------------------------------------------------------------------------------------------
// The ".dof" file header ("JMXVDOF 0101", 0x2C bytes), checked by ReadAndValidateDofHeader (0xC209A0). Only the
// section offsets CDungeonObj::LoadArchive seeks to are named.
// -------------------------------------------------------------------------------------------------
struct SDunFileHeader
{
    char  szSignature[12]; // +0x00  "JMXVDOF 0101"
    DWORD offBlocks;       // +0x0C  block section
    DWORD reserved10;      // +0x10
    DWORD offGrid;         // +0x14  cell-grid section (0 => absent)
    DWORD reserved18;      // +0x18
    DWORD offStrings;      // +0x1C  string-list section (0 => absent)
    DWORD reserved20;      // +0x20
    DWORD reserved24;      // +0x24
    DWORD offBounds;       // +0x28  bounding box + word + field04
};
C_ASSERT(sizeof(SDunFileHeader) == 0x2C);

// 0xC209A0 (CDungeonObj.cpp): read the .dof header and check its size, tag "DOF " and version "0101"
// (asserting on each failure); FALSE when the file is not a dungeon object file. Callers: the
// resource manager's LoadDungeonFile (0xBEBEE0) and two dungeon loaders (0xC213B0, 0xC23C50).
BOOL ReadAndValidateDofHeader(CJArchiveFm& ar, SDunFileHeader& header);

// Axis-aligned bounding box (D3DXVECTOR3 pair in the original).
struct SDunAABB
{
    float vMin[3];
    float vMax[3];
};
C_ASSERT(sizeof(SDunAABB) == 0x18);

// -------------------------------------------------------------------------------------------------
// IDungeonObj (RTTI .?AVIDungeonObj@@, vftable 0xE0D128, 7 slots): the abstract base, vptr only
// (sizeof 4). All data lives in CDungeonObj; every slot is pure except the destructor.
// -------------------------------------------------------------------------------------------------
class IDungeonObj
{
public:
    virtual ~IDungeonObj();                                             // slot 0 (0xC20310 / 0xC20320)
    virtual CRTDunBlock* GetBlock(unsigned idx) = 0;                    // slot 1
    virtual CRTDunBlock* FindBlockByName(const LString& name) = 0;      // slot 2
    virtual LVector<LString>::Type* GetStringListA() = 0;              // slot 3
    virtual LVector<LString>::Type* GetStringListB() = 0;             // slot 4
    virtual D3DLIGHT9* GetLight() = 0;                                 // slot 5
    virtual void SetDirectionalLight(const D3DLIGHT9* pLight) = 0;     // slot 6
};
C_ASSERT(sizeof(IDungeonObj) == 4);

// -------------------------------------------------------------------------------------------------
class CDungeonObj : public IDungeonObj
{
public:
    // 0xC248D0: install the vftable, zero the containers, set the bbox sentinels, the default ambient
    // colour and the default directional light. (The "other" listed function; the real constructor.)
    CDungeonObj();

    // 0xC24730: destroy every block back to the pool, then the members tear down in reverse order.
    virtual ~CDungeonObj();

    // ---- IDungeonObj overrides ----
    virtual CRTDunBlock* GetBlock(unsigned idx);                       // slot 1 (0xC20390 / thunk 0xC203E0)
    virtual CRTDunBlock* FindBlockByName(const LString& name);         // slot 2 (0xC21260 / thunk 0xC21EC0)
    virtual LVector<LString>::Type* GetStringListA();                 // slot 3 (0xC1FCB0)
    virtual LVector<LString>::Type* GetStringListB();                 // slot 4 (0xC1FCC0)
    virtual D3DLIGHT9* GetLight();                                     // slot 5 (0xC1FCD0)
    virtual void SetDirectionalLight(const D3DLIGHT9* pLight);         // slot 6 (0xC1FCE0)

    // 0xC24B90: deserialize the object from an opened ".dof" archive (bounds, blocks, cell grid and
    // the two string lists). Always returns 1 (no error handling in the original).
    int LoadArchive(CJArchiveFm& ar, const SDunFileHeader* header);

    // 0xC236A0: clear the blocks, then copy the packed type, name and two trailing dwords from src.
    int InitializeGeneralInfo(const ObjGeneralInfo* src);

    // 0xC22370: destroy every block back to the pool and empty the block / active-block lists.
    void ClearBlocks();

public:
    DWORD                           m_field04;             // +0x04  file-read value
    LVector<CRTDunBlock*>::Type     m_blocks;              // +0x08  all blocks
    LVector<DWORD>::Type            m_flaggedBlockIndices; // +0x18  indices of blocks with flags&1
    LVector<CRTDunBlock*>::Type     m_activeBlocks;        // +0x28  active-block slots (rebuilt at run time)
    DWORD                           m_activeCount;         // +0x38  write index into m_activeBlocks
    SDunAABB                        m_bounds;              // +0x3C  bounding box
    BYTE                            m_unk54[0x10];         // +0x54  untouched (uninitialised in original)
    float                           m_ambient[4];          // +0x64  ambient colour (ctor 0.6,0.6,0.6,1.0)
    BYTE                            m_unk74[0x10];         // +0x74  untouched
    float                           m_vec84[4];            // +0x84  ctor 0,0,0,0
    DWORD                           m_unk94;               // +0x94  untouched
    float                           m_vec98[3];            // +0x98  ctor 0,0,-1
    ObjGeneralInfo                  m_generalInfo;         // +0xA4  embedded general info (0x2C)
    int                             m_curBlockIndex;       // +0xD0  ctor -1
    CRTDunBlock*                    m_curBlock;            // +0xD4  ctor 0
    D3DLIGHT9                       m_light;               // +0xD8  directional light (0x68)
    SNavDungeonGrid                 m_cellGrid;            // +0x140 cell grid (shared navmesh type, 0x38)
    WORD                            m_word178;             // +0x178 file-read word
    WORD                            m_pad17A;              // +0x17A
    LVector<LString>::Type          m_stringListA;         // +0x17C string list A
    LVector<LString>::Type          m_stringListB;         // +0x18C string list B
};

C_ASSERT(sizeof(CDungeonObj)                              == 0x19C);
C_ASSERT(offsetof(CDungeonObj, m_field04)                == 0x04);
C_ASSERT(offsetof(CDungeonObj, m_blocks)                 == 0x08);
C_ASSERT(offsetof(CDungeonObj, m_flaggedBlockIndices)    == 0x18);
C_ASSERT(offsetof(CDungeonObj, m_activeBlocks)           == 0x28);
C_ASSERT(offsetof(CDungeonObj, m_activeCount)            == 0x38);
C_ASSERT(offsetof(CDungeonObj, m_bounds)                 == 0x3C);
C_ASSERT(offsetof(CDungeonObj, m_ambient)                == 0x64);
C_ASSERT(offsetof(CDungeonObj, m_vec84)                  == 0x84);
C_ASSERT(offsetof(CDungeonObj, m_vec98)                  == 0x98);
C_ASSERT(offsetof(CDungeonObj, m_generalInfo)            == 0xA4);
C_ASSERT(offsetof(CDungeonObj, m_curBlockIndex)          == 0xD0);
C_ASSERT(offsetof(CDungeonObj, m_curBlock)               == 0xD4);
C_ASSERT(offsetof(CDungeonObj, m_light)                  == 0xD8);
C_ASSERT(offsetof(CDungeonObj, m_cellGrid)               == 0x140);
C_ASSERT(offsetof(CDungeonObj, m_word178)                == 0x178);
C_ASSERT(offsetof(CDungeonObj, m_stringListA)            == 0x17C);
C_ASSERT(offsetof(CDungeonObj, m_stringListB)            == 0x18C);
C_ASSERT(sizeof(D3DLIGHT9)                               == 0x68);
