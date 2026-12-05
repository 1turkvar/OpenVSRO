#include "CResObject.h"
#include "PrimGroup.h"
#include "CGlobalObj.h"                    // g_GlobalObj (0x01112FB0): the resource manager, the program type
#include "ResourceMgr.h"                   // CResourceMgr::AcquirePrimitive / ReleasePrimitiveRef
#include "SResFileHeader.h"                // the .bsr section offsets
#include "CPrimMesh.h"
#include "CPrimBranch.h"
#include "CPrimMtrlSet.h"
#include "CPrimAnimation.h"
#include "CModPalette.h"
#include "BSLib/BSDebug.h"                 // BSAssertDialog (0x49E490)
#include "EngineCommon/MemPool.h"          // CMemPool<tag,T,count,flag>
#include "GFXFileManager/FileManager.h"    // IFileManager (Seek slot 38, GetFileName slot 34)
#include "GFXFileManager/JArchiveFm.h"     // CJArchiveFm
#include <string.h>                        // strlen

// The pools of the resource object's owned parts (static initialisers 0xD79290 / 0xD79390).
CMemPool<0x5330303035370000ui64, PrimGroup,   1000, 1> g_poolPrimGroup;    // 0x1113370 "S00057"
CMemPool<0x5330303036310000ui64, CModPalette, 1000, 1> g_poolModPalette;   // 0x11134D0 "S00061"

// The opaque-mesh gate of LoadMesh (a cloth mesh counts as static only while it is 0).
extern DWORD g_dwClothMeshAsSkinned;   // 0x0111314C

// CPrimAnimation (ported class, this member not yet): prepare the loaded animation for playback.
extern void (__thiscall* CPrimAnimation_IsResourceReady)(CPrimAnimation* pAnimation);   // 0xC02050

// The name at the head of CPrimAnimation's Animation sub-object (AnimationData +0x04; the sub-object is
// still built by the foreign Animation constructor, so only this view names it).
struct SAnimationNameView
{
    void*   vftable;   // +0x00 Animation vftable
    LString strName;   // +0x04 the animation name: the key of its palette data set
};
C_ASSERT(offsetof(SAnimationNameView, strName) == 0x04);

namespace
{
    const char* const kResObjectCpp =
        "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ResObject.cpp";

    // Seek the archive to a section of the .bsr file (the flush-and-seek every section read starts with).
    void SeekSection(CJArchiveFm& ar, DWORD dwOffset)
    {
        ar.Flush();
        ar.m_pFileManager->Seek(ar.m_hFile, (LONG)dwOffset, FILE_BEGIN);
    }

    // The .bsr header's section indices (SResFileHeader::adwSectionOffset).
    enum
    {
        SECTION_MATERIALS   = 0,
        SECTION_MESHES      = 1,
        SECTION_SKELETON    = 2,
        SECTION_ANIMATIONS  = 3,
        SECTION_MESHGROUPS  = 4,
        SECTION_ANIMGROUPS  = 5,
        SECTION_PALETTE     = 6,
        SECTION_GENERAL     = 7,
        FIELD_FILEFLAGS     = 8,
        FIELD_FILEVERSION   = 9
    };
}

// ==================================================================================================
// Lifecycle
// ==================================================================================================

// 0xBE6210. The containers, strings and the general info construct themselves; this body sets the
// empty bounds, the identity matrix, the defaults and creates the palette (its context is this object).
CResObject::CResObject()
    : m_dwFileFlags(0), m_dwFileVersion(0),
      m_dwRenderPasses(0), m_dwMeshKinds(0), m_pVertexBuffer(0), m_pLightmapIndexBuffer(0),
      m_pLightmapVertexBuffer(0), m_pSkeleton(0), m_nCacheRefCount(0),
      m_bSkinnedPass(0), m_bHasLocalMatrix(0), m_dw300(0), m_bHasClothMesh(0), m_bHasSkinnedMesh(0),
      m_nCurMaterialSet(0), m_bHasSerializedMesh(1)
{
    for (int i = 0; i < MATERIALSET_MAXCOUNT; ++i)
    {
        m_apIndexBuffer[i]  = 0;
        m_apMaterialSets[i] = 0;
    }
    m_vBoundMin  = D3DXVECTOR3( 9.9999997e37f,  9.9999997e37f,  9.9999997e37f);
    m_vBoundMax  = D3DXVECTOR3(-9.9999997e37f, -9.9999997e37f, -9.9999997e37f);
    m_vBoundMin2 = m_vBoundMin;
    m_vBoundMax2 = m_vBoundMax;
    D3DXMatrixIdentity(&m_matLocal);

    m_pPalette = g_poolModPalette.New();
    // The palette's context is the owning resource object (it reads m_dwFileVersion at +0x08).
    m_pPalette->m_pContext = reinterpret_cast<SModPaletteContext*>(this);
    m_generalInfo.packedType = 0x2FFFF;
}

// 0xBE5D70. Clear, return the palette to its pool; the members destroy themselves.
CResObject::~CResObject()
{
    CResObject::Clear();
    g_poolModPalette.Delete(m_pPalette);
    m_pPalette = 0;
    m_dwFileFlags = (DWORD)-1;
}

// ==================================================================================================
// Virtual slots
// ==================================================================================================

// slot 1 (0xBE6000)
int CResObject::GetPackedType()
{
    return (int)m_generalInfo.packedType;
}

// slot 2 (0xBE6010)
const void* CResObject::GetGeneralInfo()
{
    return &m_generalInfo;
}

// slot 3 (0xBE6020)
const void* CResObject::GetAttachmentInfo()
{
    return 0;
}

// slot 4 (0xBD3BF0)
void CResObject::ResetAnimations()
{
    PrimitiveVector& vecAnimations = m_avecPrimitives[PRIMLIST_ANIMATION];
    for (PrimitiveVector::iterator it = vecAnimations.begin(); it != vecAnimations.end(); ++it)
        CPrimAnimation_IsResourceReady(static_cast<CPrimAnimation*>(*it));
}

// slot 5 (0xBD8C20)
int CResObject::SetGeneralInfo(const ObjGeneralInfo* pInfo)
{
    m_generalInfo.packedType = pInfo->packedType;
    m_generalInfo.name.assign(pInfo->name, 0, LString::npos);
    m_generalInfo.fieldA = pInfo->fieldA;
    m_generalInfo.fieldB = pInfo->fieldB;
    return 1;
}

// slot 6 (0xBE3F20)
void CResObject::Clear()
{
    m_bSectionsRead = 0;
    ReleaseSkeleton();
    ReleaseMaterialSets();
    ClearMeshes();
    ClearAnimations();
    ReleaseRenderBuffers(0);
}

// slot 7 (0xBE41D0). Section order: general (path, bounds, matrix), materials, meshes, animations,
// skeleton, mesh groups, animation groups, palette; finally the file name becomes the cache key.
int CResObject::ReadFromArchive(CJArchiveFm* pAr, const SResFileHeader* pHeader, const int* pnMaterialSet)
{
    CJArchiveFm& ar = *pAr;
    const DWORD* adwSection = pHeader->adwSectionOffset;
    LString strGroup("default");
    LString strName;
    BOOL bResult = TRUE;

    m_dwFileFlags   = adwSection[FIELD_FILEFLAGS];
    m_dwFileVersion = adwSection[FIELD_FILEVERSION];

    SeekSection(ar, adwSection[SECTION_GENERAL]);
    ar.ReadString(m_strPath);
    m_bSectionsRead = 1;
    ar.Read(reinterpret_cast<char*>(&m_vBoundMin), 2 * sizeof(D3DXVECTOR3));
    ar.Read(reinterpret_cast<char*>(&m_vBoundMin2), 2 * sizeof(D3DXVECTOR3));
    ar.ReadValue(m_bHasLocalMatrix);
    if (m_bHasLocalMatrix)
        ar.Read(reinterpret_cast<char*>(&m_matLocal), sizeof(m_matLocal));

    unsigned int nMaterialSet = pnMaterialSet ? (unsigned int)*pnMaterialSet : 0;

    // Materials: the named material sets; the selected one is acquired now.
    SeekSection(ar, adwSection[SECTION_MATERIALS]);
    int nSets = 0;
    ar.ReadValue(nSets);
    for (int i = 0; i < nSets; ++i)
    {
        int nSet = 0;
        ar.ReadValue(nSet);
        ar.ReadString(m_astrMaterialSetNames[nSet]);
    }
    if (m_astrMaterialSetNames[nMaterialSet].size() && !LoadMaterialSet(nMaterialSet, FALSE))
        bResult = FALSE;

    // Meshes.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_MESHES]);
        int nMeshes = 0;
        ar.ReadValue(nMeshes);
        m_bHasClothMesh = 0;
        m_bHasSkinnedMesh = 0;
        m_bHasSerializedMesh = 0;
        for (int i = 0; i < nMeshes && bResult; ++i)
        {
            ar.ReadString(strName);
            CPrimMesh* pMesh = LoadMesh(strGroup, strName, FALSE);
            // CPrim slot 4 reads the primitive's payload (bit0 of the file flags: keep the data).
            if (!pMesh || !pMesh->OnValidate(reinterpret_cast<int>(&ar), m_dwFileFlags & 1))
                bResult = FALSE;
            else if (pMesh->m_serializedFlag)
                m_bHasSerializedMesh = 1;
        }
    }

    // Animations.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_ANIMATIONS]);
        if (!ReadAnimations(&ar))
            bResult = FALSE;
    }

    // Skeleton.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_SKELETON]);
        BOOL bHasSkeleton = 0;
        ar.ReadValue(bHasSkeleton);
        if (bHasSkeleton)
        {
            ar.ReadString(strName);
            if (!LoadSkeleton(strName) || !m_pSkeleton->OnValidate(reinterpret_cast<int>(&ar), 0))
                bResult = FALSE;
        }
    }

    // Mesh groups: a name and the indices of its meshes.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_MESHGROUPS]);
        int nGroups = 0;
        ar.ReadValue(nGroups);
        if (m_vecMeshGroups.size() != 0
            && !BSAssertDialog(1901, kResObjectCpp, "m_PrimMeshGroups.size() == 0"))
            __debugbreak();
        if (nGroups > 0)
        {
            m_vecMeshGroups.resize(nGroups, 0);
            for (int i = 0; i < nGroups; ++i)
            {
                PrimGroup* pGroup = g_poolPrimGroup.New();
                ar.ReadString(pGroup->strName);
                int nMeshes = 0;
                ar.ReadValue(nMeshes);
                m_vecMeshGroups[i] = pGroup;
                m_hashMeshGroups[pGroup->strName] = pGroup;
                if (nMeshes > 0)
                {
                    pGroup->vecMeshes.resize(nMeshes, 0);
                    for (int j = 0; j < nMeshes; ++j)
                    {
                        unsigned int nMesh = 0;
                        ar.ReadValue(nMesh);
                        pGroup->vecMeshes[j] =
                            static_cast<CPrimMesh*>(m_avecPrimitives[PRIMLIST_MESH][nMesh]);
                    }
                }
            }
        }
    }

    // Animation groups.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_ANIMGROUPS]);
        if (!ReadAnimationGroups(&ar))
            bResult = FALSE;
    }

    if (!bResult)
    {
        Clear();
        return 0;
    }

    // Palette, then the file name as the cache key.
    SeekSection(ar, adwSection[SECTION_PALETTE]);
    m_pPalette->ReadFromArchive(&ar);
    char szFileName[1024];
    ar.m_pFileManager->GetFileName(ar.m_hFile, szFileName, sizeof(szFileName));
    m_strCacheKey.assign(szFileName, strlen(szFileName));
    return 1;
}

// slot 9 (0xBD2DA0). A non-mesh primitive also leaves the palette; the primitive is released and its
// first occurrence erased from its list.
void CResObject::RemovePrimitive(short nKind, int /*nKey*/, CPrim* pPrimitive)
{
    int nList = (nKind != KIND_MESH) ? PRIMLIST_ANIMATION : PRIMLIST_MESH;
    if (nList == PRIMLIST_ANIMATION && m_pPalette)
    {
        const AnimationData& anim = static_cast<CPrimAnimation*>(pPrimitive)->m_animation;
        m_pPalette->RemoveDataSet(reinterpret_cast<const SAnimationNameView*>(&anim)->strName);
    }
    g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(pPrimitive);

    PrimitiveVector& vecList = m_avecPrimitives[nList];
    for (PrimitiveVector::iterator it = vecList.begin(); it != vecList.end(); ++it)
    {
        if (*it == pPrimitive)
        {
            vecList.erase(it);
            return;
        }
    }
}

// ==================================================================================================
// Material sets
// ==================================================================================================

// 0xBC7F90
int CResObject::FindMaterialIndex(int nSet, const char* pszMaterial)
{
    if (!m_apMaterialSets[nSet])
        return -1;
    return m_apMaterialSets[nSet]->FindMaterialIndex(pszMaterial);
}

// 0xBD04E0
BOOL CResObject::LoadMaterialSet(unsigned int nSet, BOOL bReload)
{
    if (bReload)
        ReleaseMaterialSet(nSet);
    if (!m_astrMaterialSetNames[nSet].size())
        return FALSE;
    if (m_apMaterialSets[nSet])
        return TRUE;

    BYTE byLoadContext;
    CPrim* pSet = 0;
    int nResult = g_GlobalObj.GetResourceManager()->AcquirePrimitive(0, m_astrMaterialSetNames[nSet],
                                                                     &byLoadContext, &pSet);
    m_apMaterialSets[nSet] = static_cast<CPrimMtrlSet*>(pSet);
    m_nCurMaterialSet = nSet;
    return nResult && m_apMaterialSets[nSet];
}

// 0xBCB2D0
void CResObject::ReleaseMaterialSet(unsigned int nSet)
{
    if (!g_GlobalObj.GetProgramType()
        && !BSAssertDialog(271, kResObjectCpp, "GLOBALOBJEG.GetProgramType() != PROGRAM_CLIENT"))
        __debugbreak();
    if (nSet > 4
        && !BSAssertDialog(272, kResObjectCpp, "(iMtrlSet >= 0) && (iMtrlSet < MATERIALSET_MAXCOUNTMAX)"))
        __debugbreak();
    if (m_apMaterialSets[nSet])
    {
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_apMaterialSets[nSet]);
        m_apMaterialSets[nSet] = 0;
    }
    m_nCurMaterialSet = 0;
}

// 0xBCB370
void CResObject::ReleaseMaterialSets()
{
    for (int i = 0; i < MATERIALSET_MAXCOUNT; ++i)
    {
        if (m_apMaterialSets[i])
        {
            g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_apMaterialSets[i]);
            m_apMaterialSets[i] = 0;
        }
    }
}

// ==================================================================================================
// Primitives / meshes
// ==================================================================================================

// 0xBCB1A0
int CResObject::FindPrimitiveIndex(int nList, CPrim* pPrimitive)
{
    const PrimitiveVector& vecList = m_avecPrimitives[nList];
    for (unsigned int i = 0; (int)i < (int)vecList.size(); ++i)
    {
        if (vecList[i] == pPrimitive)
            return (int)i;
    }
    return -1;
}

// 0xBE3FB0. The current material set must be loaded; the mesh's material is looked up by name
// (asserting when absent), the mesh appended and the cloth / skin / format flags gathered.
CPrimMesh* CResObject::LoadMesh(const LString& strGroup, const LString& strMesh, BOOL bAddToGroup)
{
    if (!m_apMaterialSets[m_nCurMaterialSet])
    {
        if (!BSAssertDialog(735, kResObjectCpp, "Material"))
            __debugbreak();
        return 0;
    }

    BYTE byLoadContext;
    CPrim* pPrim = 0;
    if (!g_GlobalObj.GetResourceManager()->AcquirePrimitive(1, strMesh, &byLoadContext, &pPrim) || !pPrim)
        return 0;
    CPrimMesh* pMesh = static_cast<CPrimMesh*>(pPrim);

    int nMaterial = FindMaterialIndex(m_nCurMaterialSet, pMesh->m_str2.c_str());
    if (nMaterial == -1)
    {
        LString strFile;
        pMesh->GetFileName(strFile);
        if (!BSAssertDialog(776, kResObjectCpp, "Mesh [%s(%s)]", strFile.c_str(), pMesh->m_str2.c_str()))
            __debugbreak();
    }
    pMesh->m_field38 = nMaterial;
    m_avecPrimitives[PRIMLIST_MESH].push_back(pMesh);

    if (pMesh->HasClothData())
        m_bHasClothMesh = 1;
    if (pMesh->HasSkinWeights())
        m_bHasSkinnedMesh = 1;
    if (bAddToGroup)
        AssignMeshToGroup(1, strGroup, pMesh);
    if (pMesh->HasSkinWeights())
        m_bHasSkinnedMesh = 1;

    if (pMesh->m_field3C & 0x400)
        m_dwMeshKinds |= MESHKIND_SKINNED;
    else if (!g_dwClothMeshAsSkinned || !pMesh->HasClothData())
        m_dwMeshKinds |= MESHKIND_STATIC;
    return pMesh;
}

// 0xBE04B0. Release every mesh, return every mesh group to its pool, empty the group map.
BOOL CResObject::ClearMeshes()
{
    PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
    for (PrimitiveVector::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it)
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(*it);
    vecMeshes.erase(vecMeshes.begin(), vecMeshes.end());

    for (MeshGroupVector::iterator it = m_vecMeshGroups.begin(); it != m_vecMeshGroups.end(); ++it)
        g_poolPrimGroup.Delete(*it);
    m_vecMeshGroups.erase(m_vecMeshGroups.begin(), m_vecMeshGroups.end());
    m_hashMeshGroups.clear();
    return TRUE;
}

// 0xBD0460. Line 1453 asserts the skeleton slot is empty.
BOOL CResObject::LoadSkeleton(const LString& strSkeleton)
{
    if (m_pSkeleton)
    {
        // "ÀÌ¹Ì SkeletonÀÌ ..." (CP949: the skeleton is already set)
        if (!BSAssertDialog(1453, kResObjectCpp,
                "ÀÌ¹Ì SkeletonÀÌ ¼¼ÆÃµÇ¾îÀÖ½À´Ï´Ù."))
            __debugbreak();
        return FALSE;
    }
    BYTE byLoadContext;
    CPrim* pPrim = 0;
    int nResult = g_GlobalObj.GetResourceManager()->AcquirePrimitive(2, strSkeleton, &byLoadContext, &pPrim);
    m_pSkeleton = static_cast<CPrimBranch*>(pPrim);
    return nResult && m_pSkeleton;
}

// 0xBCB290
void CResObject::ReleaseSkeleton()
{
    if (m_pSkeleton)
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_pSkeleton);
    m_pSkeleton = 0;
}

// ==================================================================================================
// Mesh groups
// ==================================================================================================

// 0xBD2AD0
PrimGroup* CResObject::FindMeshGroupByMesh(CPrimMesh* pMesh)
{
    for (MeshGroupVector::iterator it = m_vecMeshGroups.begin(); it != m_vecMeshGroups.end(); ++it)
    {
        LVector<CPrimMesh*>::Type& vecMeshes = (*it)->vecMeshes;
        for (LVector<CPrimMesh*>::Type::iterator m = vecMeshes.begin(); m != vecMeshes.end(); ++m)
        {
            if (*m == pMesh)
                return *it;
        }
    }
    return 0;
}

// 0xBE2430
PrimGroup* CResObject::FindOrCreateMeshGroup(const LString& strName, BOOL bCreate)
{
    MeshGroupMap::iterator it = m_hashMeshGroups.find(strName);
    if (it != m_hashMeshGroups.end())
        return it->second;
    if (!bCreate)
        return 0;

    PrimGroup* pGroup = g_poolPrimGroup.New();
    pGroup->strName.assign(strName, 0, LString::npos);
    m_hashMeshGroups[strName] = pGroup;
    m_vecMeshGroups.push_back(pGroup);
    return pGroup;
}

// 0xBE3F60. A mesh already grouped elsewhere leaves that group (the group is removed when it would
// become empty), then joins strGroup.
PrimGroup* CResObject::AssignMeshToGroup(int /*nKind*/, const LString& strGroup, CPrimMesh* pMesh)
{
    PrimGroup* pOld = FindMeshGroupByMesh(pMesh);
    if (pOld)
    {
        // 0xBC6130: erase the first occurrence; a group left empty is removed.
        LVector<CPrimMesh*>::Type& vecOld = pOld->vecMeshes;
        for (LVector<CPrimMesh*>::Type::iterator it = vecOld.begin(); it != vecOld.end(); ++it)
        {
            if (*it == pMesh)
            {
                vecOld.erase(it);
                break;
            }
        }
        if (vecOld.empty())
            RemoveMeshGroup(pOld, FALSE);
    }
    PrimGroup* pGroup = FindOrCreateMeshGroup(strGroup, TRUE);
    pGroup->AddPrimitive(pMesh);
    return pGroup;
}

// ==================================================================================================
// Render data
// ==================================================================================================

// 0xBCB4F0
BOOL CResObject::HasResourceRenderEntries() const
{
    return m_pPalette->m_named.size() + m_pPalette->m_geometrySets.size() > 0;
}
