#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3 / D3DXMATRIX
#include "BSLib/PoolStl.h"        // LString / LVector / LHashMap
#include "IResObject.h"           // the five-slot abstract root
#include "ObjGeneralInfo.h"       // m_generalInfo (+0x0C)
#include "CRTGeometry.h"          // SCRTGeometryMaterialSlotElem: the render-batch slots (+0x5C / +0xB0)

class CJArchiveFm;
class CPrim;
class CPrimMesh;
class CPrimBranch;
class CPrimMtrlSet;
class CModPalette;
class CVBStatic;
template <class T> class CIBStatic;
struct PrimGroup;
struct PrimAniGroup;
struct SResFileHeader;

// CResObject (RTTI .?AVCResObject@@, vftable 0x00E0B5D0, 10 slots; objengine\ResObject.cpp). The
// loaded resource-object file (.bsr): the material sets, meshes, skeleton, animations, the named mesh
// and animation groups, the modifier palette and the render buffers built from them. sizeof 0x314.
// Never created on its own: CResObjSimple (0x314), CResAttachable (0x330) and CResChar (0x330) are the
// pooled kinds (CreateResObjectByType). Constructor 0xBE6210, destructor 0xBE5D70.
class CResObject : public IResObject
{
public:
    enum
    {
        MATERIALSET_MAXCOUNT = 5,
        PRIMLIST_MESH        = 0,     // m_avecPrimitives[0]: kind 1 (CPrimMesh)
        PRIMLIST_ANIMATION   = 1,     // m_avecPrimitives[1]: every other kind (the animations)
        KIND_MESH            = 1,
        MESHKIND_STATIC      = 0x01,  // m_dwMeshKinds: a mesh without the 0x400 skinned format
        MESHKIND_SKINNED     = 0x02   // m_dwMeshKinds: a 0x400-format (skinned) mesh
    };

    typedef LVector<CPrim*>::Type                       PrimitiveVector;
    typedef LVector<PrimGroup*>::Type                   MeshGroupVector;
    typedef LHashMap<LString, PrimGroup*>::Type         MeshGroupMap;
    typedef LVector<PrimAniGroup*>::Type                AnimGroupVector;
    typedef LHashMap<LString, PrimAniGroup*>::Type      AnimGroupMap;
    typedef LVector<SCRTGeometryMaterialSlotElem>::Type BatchVector;

    // 0xBE6210
    CResObject();
    // 0xBE5D70 (slot 0 scalar deleting destructor 0xBE6600)
    virtual ~CResObject();

    // slot 1 (0xBE6000): the packed resource type (m_generalInfo.packedType).
    virtual int          GetPackedType();
    // slot 2 (0xBE6010): the general info block.
    virtual const void*  GetGeneralInfo();
    // slot 3 (0xBE6020): no attachment block (CResAttachable overrides).
    virtual const SAttachmentInfo* GetAttachmentInfo();
    // slot 4 (0xBD3BF0): prepare every animation for playback.
    virtual void         ResetAnimations();
    // slot 5 (0xBD8C20): copy the packed type, the name and both trailing fields; returns 1.
    virtual int          SetGeneralInfo(const ObjGeneralInfo* pInfo);
    // slot 6 (0xBE3F20): release everything loaded.
    virtual void         Clear();
    // slot 7 (0xBE41D0): read the sections of a .bsr file; pnMaterialSet selects the material set
    // (NULL: 0). On failure the object is cleared and 0 returned.
    virtual int          ReadFromArchive(CJArchiveFm* pAr, const SResFileHeader* pHeader, const int* pnMaterialSet);
    // slot 8 (0xBD9040): write the sections of a .bsr file.
    virtual int          WriteToArchive(CJArchiveFm* pAr);
    // slot 9 (0xBD2DA0): drop one primitive (nKind 1: a mesh) from the object and release it.
    virtual void         RemovePrimitive(short nKind, int nKey, CPrim* pPrimitive);

    // --- material sets ------------------------------------------------------------------------------
    // 0xBC7F90: the index of a material name in material set nSet (-1: no such set / name).
    int  FindMaterialIndex(int nSet, const char* pszMaterial);
    // 0xBD04E0: acquire material set nSet by its name (bReload: release it first). Makes it current.
    BOOL LoadMaterialSet(unsigned int nSet, BOOL bReload);
    // 0xBCB2D0: release material set nSet (tool programs only).
    void ReleaseMaterialSet(unsigned int nSet);
    // 0xBCB370: release all material sets.
    void ReleaseMaterialSets();

    // --- primitives / meshes ------------------------------------------------------------------------
    // 0xBCB1A0: the index of pPrimitive in primitive list nList (-1: absent).
    int  FindPrimitiveIndex(int nList, CPrim* pPrimitive);
    // 0xBE3FB0: acquire a mesh, bind its material, append it (bAddToGroup: also to strGroup).
    CPrimMesh* LoadMesh(const LString& strGroup, const LString& strMesh, BOOL bAddToGroup);
    // 0xBE04B0: release every mesh and destroy every mesh group.
    BOOL ClearMeshes();
    // 0xBD0460: acquire the skeleton (the slot must be empty).
    BOOL LoadSkeleton(const LString& strSkeleton);
    // 0xBCB290: release the skeleton.
    void ReleaseSkeleton();

    // --- mesh groups --------------------------------------------------------------------------------
    // 0xBD2AD0: the group holding pMesh (NULL: none).
    PrimGroup* FindMeshGroupByMesh(CPrimMesh* pMesh);
    // 0xBE2430: the group named strName (bCreate: created when absent).
    PrimGroup* FindOrCreateMeshGroup(const LString& strName, BOOL bCreate);
    // 0xBE3F60: move pMesh into the group named strGroup (dropping it from its old group).
    PrimGroup* AssignMeshToGroup(int nKind, const LString& strGroup, CPrimMesh* pMesh);
    // 0xBD8C60: drop the group named strName (bReleaseMeshes 1: its meshes leave the object too).
    void RemoveMeshGroup(const LString& strName, BOOL bReleaseMeshes);
    // 0xBD3130: bit0 of the file flags: set while any mesh has no serialized data.
    void UpdateMeshFlags();
    // 0xBD2E70: nWhich 0: a mesh carries cloth data; 1: the skeleton carries its cloth records.
    BOOL HasWeightedGeometry(int nWhich);

    // --- animations ---------------------------------------------------------------------------------
    // 0xBDEB50: acquire the animation strName and append it (bReuse: an animation already in the list
    // is not added again); its index, -1 when it cannot be acquired.
    int  FindOrAddAnimation(const LString& strName, BOOL bReuse);
    // 0xBDECF0: section 3 (the animation type version, the user-defined count, the animations).
    BOOL ReadAnimations(CJArchiveFm* pAr);
    // 0xBCE2E0
    BOOL WriteAnimations(CJArchiveFm* pAr);
    // 0xBE2700: section 5 (the animation groups).
    BOOL ReadAnimationGroups(CJArchiveFm* pAr);
    // 0xBD2F80
    BOOL WriteAnimationGroups(CJArchiveFm* pAr);
    // 0xBE1E40: release every animation, return every animation group to its pool.
    BOOL ClearAnimations();

    // --- render data --------------------------------------------------------------------------------
    // 0xBCB4F0: the palette holds any modifier data set.
    BOOL HasResourceRenderEntries() const;
    // 0xBD2900: free the render buffers (nWhich 0: all, 1: the mesh pass, 2: the lightmap pass; the
    // index buffers go in every case).
    void ReleaseRenderBuffers(unsigned int nWhich);

public:
    DWORD                     m_dwFileFlags;             // +0x000 .bsr header field 8: bit0 keep the mesh data in
                                                         //        memory; FLAG_TWO_SIDED 0x02 (CObjRendererVS);
                                                         //        the destructor sets -1
    DWORD                     m_dwFileVersion;           // +0x008 .bsr header field 9 (the palette's stream tag)
    ObjGeneralInfo            m_generalInfo;             // +0x00C
    DWORD                     m_dwRenderPasses;          // +0x038 SCRTGeometryResourceElem::PASS_*
    DWORD                     m_dwMeshKinds;             // +0x03C MESHKIND_*
    CVBStatic*                m_pVertexBuffer;           // +0x040 the mesh pass vertices
    CIBStatic<unsigned short>* m_apIndexBuffer[MATERIALSET_MAXCOUNT]; // +0x044 per level of detail
    CIBStatic<unsigned short>* m_pLightmapIndexBuffer;   // +0x058
    BatchVector               m_avecBatches[MATERIALSET_MAXCOUNT];          // +0x05C
    CVBStatic*                m_pLightmapVertexBuffer;   // +0x0AC
    BatchVector               m_avecLightmapBatches[MATERIALSET_MAXCOUNT];  // +0x0B0
    AnimGroupVector           m_vecAnimGroups;           // +0x100 ("m_PrimAniGroups")
    AnimGroupMap              m_hashAnimGroups;          // +0x110
    MeshGroupVector           m_vecMeshGroups;           // +0x138 ("m_PrimMeshGroups")
    MeshGroupMap              m_hashMeshGroups;          // +0x148
    PrimitiveVector           m_avecPrimitives[2];       // +0x170 PRIMLIST_*
    LString                   m_strPath;                 // +0x190 section 7: the source path
    CModPalette*              m_pPalette;                // +0x1AC owned (g_poolModPalette); its context is this
    LString                   m_astrMaterialSetNames[MATERIALSET_MAXCOUNT]; // +0x1B0 section 0
    CPrimMtrlSet*             m_apMaterialSets[MATERIALSET_MAXCOUNT];       // +0x23C acquired by name
    CPrimBranch*              m_pSkeleton;               // +0x250 section 2
    int                       m_nCacheRefCount;          // +0x254 CResourceMgr's cache references
    LString                   m_strCacheKey;             // +0x258 the file the object was read from (the cache key)
    LVector<LString>::Type    m_vecNames;                // +0x274
    D3DXVECTOR3               m_vBoundMin;               // +0x284 section 7 (+1e38 when empty)
    D3DXVECTOR3               m_vBoundMax;               // +0x290 (-1e38)
    D3DXVECTOR3               m_vBoundMin2;              // +0x29C section 7
    D3DXVECTOR3               m_vBoundMax2;              // +0x2A8
    BOOL                      m_bSectionsRead;           // +0x2B4 ReadFromArchive sets it, Clear resets it
    BOOL                      m_bSkinnedPass;            // +0x2B8 SCRTGeometryResourceElem::dwSkinned
    BOOL                      m_bHasLocalMatrix;         // +0x2BC section 7
    D3DXMATRIX                m_matLocal;                // +0x2C0 identity unless read
    DWORD                     m_dw300;                   // +0x300
    BOOL                      m_bHasClothMesh;           // +0x304 a mesh carries cloth data
    BOOL                      m_bHasSkinnedMesh;         // +0x308 a mesh carries skin weights
    unsigned int              m_nCurMaterialSet;         // +0x30C the last acquired material set
    BOOL                      m_bHasSerializedMesh;      // +0x310 a mesh's CPrimMesh::m_serializedFlag is set
                                                         //        (the constructor sets 1)
};
C_ASSERT(offsetof(CResObject, m_dwFileFlags)         == 0x004);
C_ASSERT(offsetof(CResObject, m_generalInfo)         == 0x00C);
C_ASSERT(offsetof(CResObject, m_dwRenderPasses)      == 0x038);
C_ASSERT(offsetof(CResObject, m_pVertexBuffer)       == 0x040);
C_ASSERT(offsetof(CResObject, m_apIndexBuffer)       == 0x044);
C_ASSERT(offsetof(CResObject, m_avecBatches)         == 0x05C);
C_ASSERT(offsetof(CResObject, m_pLightmapVertexBuffer) == 0x0AC);
C_ASSERT(offsetof(CResObject, m_avecLightmapBatches) == 0x0B0);
C_ASSERT(offsetof(CResObject, m_vecAnimGroups)       == 0x100);
C_ASSERT(offsetof(CResObject, m_hashAnimGroups)      == 0x110);
C_ASSERT(offsetof(CResObject, m_vecMeshGroups)       == 0x138);
C_ASSERT(offsetof(CResObject, m_hashMeshGroups)      == 0x148);
C_ASSERT(offsetof(CResObject, m_avecPrimitives)      == 0x170);
C_ASSERT(offsetof(CResObject, m_strPath)             == 0x190);
C_ASSERT(offsetof(CResObject, m_pPalette)            == 0x1AC);
C_ASSERT(offsetof(CResObject, m_astrMaterialSetNames) == 0x1B0);
C_ASSERT(offsetof(CResObject, m_apMaterialSets)      == 0x23C);
C_ASSERT(offsetof(CResObject, m_pSkeleton)           == 0x250);
C_ASSERT(offsetof(CResObject, m_nCacheRefCount)      == 0x254);
C_ASSERT(offsetof(CResObject, m_strCacheKey)         == 0x258);
C_ASSERT(offsetof(CResObject, m_vecNames)            == 0x274);
C_ASSERT(offsetof(CResObject, m_vBoundMin)           == 0x284);
C_ASSERT(offsetof(CResObject, m_vBoundMin2)          == 0x29C);
C_ASSERT(offsetof(CResObject, m_bSectionsRead)       == 0x2B4);
C_ASSERT(offsetof(CResObject, m_bSkinnedPass)        == 0x2B8);
C_ASSERT(offsetof(CResObject, m_matLocal)            == 0x2C0);
C_ASSERT(offsetof(CResObject, m_nCurMaterialSet)     == 0x30C);
C_ASSERT(sizeof(CResObject) == 0x314);

// 0x0111314C: a cloth mesh counts as a skinned one (LoadMesh / the render builders); never set by the
// client.
extern DWORD g_dwClothMeshAsSkinned;
// 0x01113310: the animation type version written to / required in section 3 (CGame sets 4096; the
// setter 0xBBDB70 is inlined).
extern DWORD g_dwAnimationTypeVersion;
