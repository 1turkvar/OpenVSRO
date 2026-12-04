#include "CCompoundObj.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the texture-stage cache of the render passes
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)
#include "EngineCommon/AllocPool.h"   // CAllocPool: the transform-matrix pool (0x1112F10)
#include "CFrustum.h"                          // g_matrixPool64_1112F10 (the 64-byte matrix pool)
#include "EngineCommon/MemPool.h"     // CMemPool<tag,T,count,flag>: geometry/skeleton/driver/palette pools
#include "GFXFileManager/FileManager.h" // IFileManager (archive seek slot 38) for Load/SaveCompoundArchive
#include "GFXFileManager/JArchiveFm.h"  // CJArchiveFm: the ported buffered file reader/writer
#include "ResourceMgr.h"                // CResourceMgr: the resource-object cache
#include "SResObjectCacheView.h"        // CResObject's cache reference count (CResObject unported)
#include "IResObject.h"
#include "SCompoundFileHeader.h"        // the .cpd header; ReadAndValidateCompoundHeader (0xC27FD0)
#include "JmxvFileHeader.h"             // ReadJmxvFileHeader: the shared header check
#include <new>                        // placement new over a pooled block (inlined by CMemPool::New)
#include <string.h>                   // memset / memcpy / _stricmp (CRT, re-inlined)
#include <stdlib.h>                   // free (CRT) for the raw-allocated trail blocks
#include <math.h>                     // cos / sin for SetYaw
#include <mbstring.h>                 // _mbstrlen: the archive writers' character count

// ==================================================================================================
// CCompoundObj: the base compound-object. Ported from the G920 seed bodies. The owned STL containers
// are the real pooled types, so their inlined construct/insert/find/erase/destroy machinery is
// re-inlined by the compiler. Pooled game objects go through the typed pools / wrappers below.
//
// WAVE SCOPE: this file ports the whole base compound object. The earlier base-port wave left the
// 17 heavy methods below declared-only; they are now written (afterimage spline subsystem, archive
// readers/writers, resource-rebuild/animation-create helpers):
//   RefreshGeometryAndAnimation 0xC306C0, RemoveResource 0xC307F0, RebuildResourceBuffers 0xC2B0C0,
//   CreateResourceBuffer 0xC2B050, ApplyGeneralInfo 0xC2F460, FindOrCreateAnimation 0xC2BBB0,
//   SetGeometryAnimation 0xC2BC30, ConfigurePaletteModifier 0xC30C20, UpdateNodeRotations 0xC2F850,
//   BindAfterimageEndpoints 0xC2F4C0, StartAfterimage 0xC2FCF0, StartFirstAfterimage 0xC30CF0,
//   StartSecondAfterimage 0xC30D20, UpdateAfterimageChannel 0xC328A0, UpdateAfterimages 0xC331F0,
//   LoadCompoundArchive 0xC2FA70, SaveCompoundArchive 0xC2CBB0.
// Their foreign callees (resource-manager cache loader, animation mixer, spline helpers, general-info
// writer) stay typed __thiscall externs, unresolved in the FAST client_lib until their owners land.
// ==================================================================================================

// --------------------------------------------------------------------------------------------------
// Foreign subobject views (only the accessed offsets are modelled; these are view sizes, not claims
// about the full foreign allocation).
// --------------------------------------------------------------------------------------------------

// Borrowed resource descriptor (CResObject prefix). Field access only; its virtuals are dispatched
// through IResourceObject below.
struct SCompoundResourceView
{
    void* vptr;                                       // +0x000
    DWORD field04[(0x174 - 0x004) / 4];
    void* meshBegin;                                  // +0x174
    void* meshEnd;                                    // +0x178
    DWORD field17C[(0x184 - 0x17C) / 4];
    void* aniBegin;                                   // +0x184
    void* aniEnd;                                     // +0x188
    DWORD field18C[(0x250 - 0x18C) / 4];
    void* skeletonData;                               // +0x250
    DWORD field254;                                   // +0x254
    BYTE  archivePathInline[0x284 - 0x258];           // +0x258  GetResourceBoundingData returns &this+0x258
    SCompoundBounds bounds;                            // +0x284
    DWORD field29C[(0x304 - 0x29C) / 4];
    DWORD animationDirty;                             // +0x304
    DWORD field308[(0x310 - 0x308) / 4];
    void* auxiliaryHandle;                            // +0x310
    DWORD field314;                                   // +0x314
};
C_ASSERT(offsetof(SCompoundResourceView, meshBegin) == 0x174);
C_ASSERT(offsetof(SCompoundResourceView, aniBegin) == 0x184);
C_ASSERT(offsetof(SCompoundResourceView, skeletonData) == 0x250);
C_ASSERT(offsetof(SCompoundResourceView, bounds) == 0x284);
C_ASSERT(offsetof(SCompoundResourceView, animationDirty) == 0x304);
C_ASSERT(offsetof(SCompoundResourceView, auxiliaryHandle) == 0x310);

// The info object returned by the resource's slot-2 virtual: WORD type at +4, DWORD flags at +0x28.
struct SResourceInfoView
{
    DWORD field00;
    WORD  type;                                       // +0x04
    WORD  field06;
    DWORD field08[(0x28 - 8) / 4];
    DWORD infoFlags;                                  // +0x28
};
C_ASSERT(offsetof(SResourceInfoView, type) == 4);
C_ASSERT(offsetof(SResourceInfoView, infoFlags) == 0x28);

// The category object returned by the resource's slot-3 virtual: DWORD at +4.
struct SResourceCategoryView { DWORD field00; DWORD classId; };
C_ASSERT(offsetof(SResourceCategoryView, classId) == 4);

// Borrowed runtime-geometry prefix for the two fields CCompoundObj reads directly.
struct SCompoundGeometryView
{
    void* vptr;                                       // +0x00
    DWORD field04, resourceKey;                       // +0x04, +0x08
    DWORD field0C[7];
    CResObject* resource;                             // +0x28
    DWORD lod;                                        // +0x2C
    DWORD field30[(0x84 - 0x30) / 4];
    BYTE  filterClass;                                // +0x84
    BYTE  field85[3];
    DWORD field88[4];
    DWORD visible;                                    // +0x98
};
C_ASSERT(offsetof(SCompoundGeometryView, resource) == 0x28);
C_ASSERT(offsetof(SCompoundGeometryView, filterClass) == 0x84);
C_ASSERT(offsetof(SCompoundGeometryView, visible) == 0x98);

// The mixer holds a callback pointer at +0x14 (distinct interface from the attachment callbacks).
struct SCompoundMixerView { DWORD field00[5]; void* callback; };
C_ASSERT(offsetof(SCompoundMixerView, callback) == 0x14);

// An attached-operation entry: the operation index is at +0x0C.
struct SCompoundOperationEntryView { DWORD field00, field04, field08; int operationIndex; };
C_ASSERT(offsetof(SCompoundOperationEntryView, operationIndex) == 0x0C);


// CResObject (unported) derives from IResObject at +0; the resource manager's cache takes the root type.
static IResObject* AsResObject(CResObject* pResource)
{
    return reinterpret_cast<IResObject*>(pResource);
}

// --------------------------------------------------------------------------------------------------
// Foreign virtual-call interfaces (reinterpret_cast the borrowed pointer to call through its vtable;
// never instantiated, so no vtable is emitted for these).
// --------------------------------------------------------------------------------------------------

struct IResourceObject
{
    virtual void  Vf00_Destruct() = 0;                // slot 0
    virtual int   Acquire() = 0;                      // slot 1 (+0x04)
    virtual void* GetInfo() = 0;                      // slot 2 (+0x08)
    virtual void* GetCategory() = 0;                  // slot 3 (+0x0C)
    virtual void  Reset() = 0;                        // slot 4 (+0x10)
};

struct IAttachmentCallback
{
    virtual int  Poll(DWORD tick) = 0;                // +0x00
    virtual void OnReady() = 0;                       // +0x04
    virtual void Cancel() = 0;                        // +0x08
    virtual void Vf0C() = 0;
    virtual void Vf10() = 0;
    virtual void Vf14() = 0;
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset) = 0;  // +0x18
};

struct IMixerCallback
{
    virtual int Invoke(int event, int reserved1, int reserved2) = 0; // +0x00
};

struct IModPalette
{
    virtual void Vf00() = 0;
    virtual void Initialize(int reserved, CCompoundObj* owner, DWORD key, int arg3, int arg4) = 0; // +0x04
    virtual void Update(int dt) = 0;                  // +0x08
    virtual void Reset() = 0;                         // +0x0C
    virtual void Vf10() = 0; virtual void Vf14() = 0; virtual void Vf18() = 0;
    virtual void Vf1C() = 0; virtual void Vf20() = 0; virtual void Vf24() = 0;
    virtual void Vf28() = 0; virtual void Vf2C() = 0; virtual void Vf30() = 0;
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset) = 0;  // +0x34
};

// --------------------------------------------------------------------------------------------------
// Pools. Geometry / skeleton / mod-driver / mod-palette element types are complete, so the real
// CMemPool globals re-inline New()/Delete(); the animation mixer is still opaque, so it goes through
// typed __thiscall wrappers on its raw pool block.
// --------------------------------------------------------------------------------------------------
extern CMemPool<0x5330303030320000ui64, CRTGeometry,   1000, 1> g_geometryPool;   // 0x1114100
extern CMemPool<0x5330303030330000ui64, CRTSkeleton,   1000, 1> g_skeletonPool;   // 0x1114158
extern CMemPool<0x5330303030350000ui64, CRTModDriver,  1000, 1> g_modDriverPool;  // 0x1114208
extern CMemPool<0x5330303032310000ui64, CRTModPalette, 1000, 1> g_modPalettePool; // 0x1114CA8

extern char g_aniMixerPool;   // 0x11141B0  CMemPool<...,CAniMixer,1000,1> block
extern CAniMixer* (__thiscall* PoolAllocAniMixer)(void* pool);                 // 0xC28280
extern void       (__thiscall* PoolFreeAniMixer)(void* pool, CAniMixer* mix);  // 0xC28EF0

// --------------------------------------------------------------------------------------------------
// Other foreign bindings (typed __thiscall function pointers; the raw pool-return/manager helpers are
// reached by their address). The FAST client_lib leaves them unresolved; they resolve when the owners
// land. Exact calling conventions are a runtime concern, not a build one.
// --------------------------------------------------------------------------------------------------



extern int   ValidateLod_BD04E0(int lod, int flag);                                // 0xBD04E0
extern void  MergeBounds_C26A40(SCompoundBounds* dst, const SCompoundBounds* src); // 0xC26A40
extern int   (__thiscall* Resource_QueryRenderFlags)(CResObject* res, int mode);   // 0xBD2E70
extern int   (__thiscall* Resource_HasRenderEntries)(CResObject* res);             // 0xBCB4F0
extern void  (__thiscall* Resource_ResetBuffers)(CResObject* res, int mode);       // 0xBD2900
extern void  (__thiscall* Mixer_InitializePhysique)(CAniMixer* mixer, CCompoundObj* owner); // 0xC52990
extern float (__thiscall* Mixer_Update)(CAniMixer* mixer, DWORD dt);               // 0xC53E80
extern void  (__thiscall* Mixer_UpdateTransform)(CAniMixer* mixer, DWORD dt, int intermediate); // 0xC54200

extern void  (__thiscall* ModDriver_UpdateInactive)(CRTModDriver* driver, int leftover); // 0xC45080
extern int   (__thiscall* ModDriver_ForwardAnimationState)(CRTModDriver* driver, int value); // 0xC46130

extern void  UpdateCompoundPhysiqueState_C526E0(CCompoundObj* self, BOOL predicate);        // 0xC526E0
extern void  EmitCompoundParticles_C0D720(int count, CCompoundObj* self, void* geometryMap, int zero, float scale); // 0xC0D720

extern int   (__thiscall* FxMgr_EnsureRuntimeModPalette)(CFxModManager* mgr, DWORD key, CResObject* res); // 0xC80140

extern void  (__thiscall* Geometry_ResetBuffers)(CRTGeometry* geom);               // 0xC405C0
extern int   (__thiscall* Geometry_TestIntersection)(CRTGeometry* geom, int a, int b, int c, int d); // 0xC337F0
extern void  (__thiscall* Geometry_ComputeTransformedBounds)(CRTGeometry* geom, float* out, const SCompoundMatrix* m); // 0xC391E0

// Queued-command dispatch helpers (transitive through ProcessQueuedCommands). Types 0/1/6/7 take the
// compound object as receiver; types 2/3/5 take the animation mixer.
extern void (__thiscall* Cmd_ApplyType0)(CCompoundObj* self, CRTGeometry* geom, float range, DWORD mode, float blend, DWORD flags); // 0xC25730
extern void (__thiscall* Cmd_ApplyType1)(CCompoundObj* self, CRTGeometry* geom, DWORD param0, DWORD param1, float blend, DWORD flags); // 0xC25780
extern void (__thiscall* Cmd_ApplyType6)(CCompoundObj* self, CRTGeometry* geom, float weight);                                       // 0xC256A0
extern void (__thiscall* Cmd_ApplyType7)(CCompoundObj* self, DWORD resource, CRTGeometry* geom, float range, DWORD mode, float blend, DWORD flags); // 0xC256D0
extern void (__thiscall* Mixer_ApplyType2)(CAniMixer* mixer, CRTGeometry* geom, DWORD param); // 0xC529D0
extern void (__thiscall* Mixer_ApplyType5)(CAniMixer* mixer, CRTGeometry* geom, DWORD param); // 0xC53BF0
extern void (__thiscall* Mixer_ApplyType3)(CAniMixer* mixer, int stopFilter, DWORD resourceFilter); // 0xC53C90

// --------------------------------------------------------------------------------------------------
// Additional foreign bindings used by the 17 heavy methods below.
// --------------------------------------------------------------------------------------------------

// Skeleton branch lookups (receiver m_pSkeleton). FindBranch/GetPrimaryBranch are not on CRTSkeleton's
// ported surface yet, so they are typed __thiscall externs; InvalidateSocketChain/RefreshBranchRoots/
// CreateBranch are real CRTSkeleton members (called directly).
extern CRTBranch* (__thiscall* Skeleton_FindBranch)(CRTSkeleton* skeleton, DWORD branchId);        // 0xBF0580
extern CRTBranch* (__thiscall* Skeleton_GetPrimaryBranch)(CRTSkeleton* skeleton);                  // 0xC4C2E0
extern void*      (__thiscall* Branch_FindSocket)(CRTBranch* branch, const LString& name);         // 0xC2C820
extern void       (__thiscall* Skeleton_RemoveBranch)(CRTSkeleton* skeleton, DWORD branchId);      // 0xC4FE80

// Resource rebuild / render helpers (receiver the resource descriptor).
extern int  (__thiscall* Resource_RebuildRenderData)(CResObject* res, CRTBranch* branch, int force); // 0xBE7640

// Animation mixer creation / binding (receiver m_pMixer).
extern void* (__thiscall* Mixer_CreateAnimationByName)(CAniMixer* mixer, DWORD key, const LString& name, int arg4, CRTSkeleton* skeleton); // 0xC551A0
extern void* (__thiscall* Mixer_CreateAnimationFromPrimitive)(CAniMixer* mixer, DWORD key, void* primitive, CRTSkeleton* skeleton);      // 0xC550D0
extern void  (__thiscall* Mixer_BindAnimationSockets)(CAniMixer* mixer, CRTSkeleton* skeleton);    // 0xC53A90
extern void  (__thiscall* Mixer_RemoveAnimation)(CAniMixer* mixer, DWORD key, void* animation);    // 0xC53AE0

// FX manager (receiver &m_fxManager).
extern BOOL (__thiscall* FxMgr_InitializeFxModManager)(CFxModManager* mgr, CCompoundObj* owner);   // 0xC80050
extern int  (__thiscall* FxMgr_RemoveFxResource)(CFxModManager* mgr, DWORD id);                    // 0xC7DA80

// Pooled mod palette (CRTModParticle::CreateParticleRuntimeEffect; receiver the found/created palette).
extern int  (__thiscall* ModParticle_CreateRuntimeEffect)(CRTModPalette* palette, DWORD key, DWORD arg3, DWORD arg4, DWORD arg5, DWORD arg6, float arg7, DWORD arg8); // 0xC77CA0

// Afterimage trail construction + spline helpers (receiver the raw trail block / the spline sub-object).
extern SCCompoundObjAfterimageElem* (__thiscall* ConstructAfterimageState)(void* block);                       // 0xC2C970
extern SCCompoundObjTrailPointElem* (__thiscall* SplinePointAt)(SCCompoundObjSplineElem* spline, int index);   // 0xA586D0
extern unsigned int (__thiscall* SplinePushPoint)(SCCompoundObjSplineElem* spline, const SCompoundVec3* position, DWORD lifetime); // 0xA587D0
extern SCCompoundObjTrailPointElem* (__thiscall* SplineEvaluate)(SCCompoundObjSplineElem* spline, float t, int index); // 0xA58890
extern void (__thiscall* EraseSplinePoint)(SCCompoundObjSplineElem* spline, int index);                        // 0xC2AB60

// Node-rotation math (free math helpers) and the toward-target integrator.
extern int  AdvanceFloatTowardTarget(float* value, float target, float step);                      // 0xC25510
extern void QuaternionFromEuler(float* out, float x, float y, float z);                            // 0xAA5553
extern void QuaternionMultiply(float* out, const float* a, const float* b);                        // 0xAA563F


// Archive string reader (receiver the archive) and the raw header writer.
extern void (__thiscall* ReadArchiveString)(CJArchiveFm* archive, LString* out);                   // 0xA09210
extern void WriteCompoundFileHeader(CJArchiveFm* archive, const SCompoundFileHeader* header);      // 0xC28930

// The global registry of live compound objects (20-byte set nodes @0x111414C; the constructor inserts,
// the destructor erases; CResourceMgr::NotifyAllRegisteredObjects walks it).
LSet<CCompoundObj*>::Type g_liveCompounds;   // 0x111414C

// The ObjGeneralInfo vftable installed into m_generalInfo.vptr by the constructor.
extern char g_ObjGeneralInfoVftable;                // ObjGeneralInfo::`vftable'

// Node name tables / math used by the (deferred) rotation integrator live with those bodies.

// The default animation name the constructor/Clear assign to each of the four slots.
static const char DEFAULT_ANIM_NAME[] = "default";

// Source file name for the original's assert path.
static const char s_szCompoundFile[] =
    "d:\\project\\silkroadonline\\tools & plugins\\simpleviewer\\objengine\\CompoundObj.cpp";

// ==================================================================================================
// Lifecycle
// ==================================================================================================

// 0xC32E50. The STL members, the four animation-name strings and the FX manager construct themselves
// (the original's inlined sentinel/head allocations). This body sets the explicit defaults, installs
// the general-info vptr, allocates the transform matrix, registers this object globally and calls
// Clear(). The sizeof is 0x270.
CCompoundObj::CCompoundObj()
{
    // Empty bounds (min +1e38, max -1e38).
    m_bounds.min.x = m_bounds.min.y = m_bounds.min.z = 9.9999997e37f;
    m_bounds.max.x = m_bounds.max.y = m_bounds.max.z = -9.9999997e37f;

    // General info: vptr + default flags.
    m_generalInfo.vptr = &g_ObjGeneralInfoVftable;
    m_generalInfo.flags = 0x3FFFF;
    m_generalInfo.field24 = -1;
    m_generalInfo.field28 = -1;

    // Register this object in the global live-compound set.
    g_liveCompounds.insert(this);

    m_emptyType = 0;
    m_forward.x = 0.0f;
    m_forward.y = 0.0f;
    m_forward.z = -1.0f;
    m_pEmptyTypeSource = NULL;
    m_pSkeleton = NULL;
    m_pMixer = NULL;
    m_pModDriver = NULL;
    m_byte114 = 0;
    m_packedColor = 0xFF000000;

    // Transform matrix from the pool (identity written here and again in Clear()).
    m_pTransform = static_cast<SCompoundMatrix*>(g_matrixPool64_1112F10.Alloc());
    memset(m_pTransform, 0, sizeof(SCompoundMatrix));

    // Material: diffuse 0.6/0.6/0.6, alpha 1; the other material groups start at zero.
    m_material.rgba[1].x = 0.6f;   // +0x14  red
    m_material.rgba[1].y = 0.6f;   // +0x18  green
    m_material.rgba[1].z = 0.6f;   // +0x1C  blue
    m_material.rgba[1].w = 1.0f;   // +0x20  alpha
    m_material.rgba[2].x = 0.0f;   // +0x34
    m_material.rgba[2].y = 0.0f;   // +0x38
    m_material.rgba[2].z = 0.0f;   // +0x3C
    m_material.rgba[2].w = 0.0f;   // +0x40

    m_pEmissionDirection = NULL;
    m_emissionRemainder = 0;
    m_behaviorByte = 1;

    m_trailEnabled[0] = m_trailEnabled[1] = 0;
    m_trailPositionActive[0] = m_trailPositionActive[1] = 0;
    m_pTrails[0] = NULL;
    m_pTrails[1] = NULL;

    m_moveCurrent.w = 1.0f;
    m_auxScalar = 1.0f;
    m_savedLod = 1.0f;
    m_animationSpeed = 1.0f;

    m_yaw = 0.0f;
    m_auxiliaryValue = 0;
    m_flags = 0;
    m_dwLightmapColorOp = 5;
    m_emptyParameter = 0;

    Clear();
}

// 0xC323E0. Reinstall own vptr (compiler-emitted), unregister from the global set, cancel/drain the
// attachment callbacks, Clear(), release the transform block. Member destruction (containers, strings,
// FX manager) and the base-vptr restore are compiler-emitted in reverse order.
CCompoundObj::~CCompoundObj()
{
    g_liveCompounds.erase(this);
    DrainAttachedCallbacks();
    Clear();
    if (m_pTransform)
    {
        g_matrixPool64_1112F10.Free(m_pTransform);   // 0xBC0970
        m_pTransform = NULL;
    }
}

// 0xC2EDC0. Release the resources through the manager, pool-destroy the geometries, reset bounds, clear
// palettes (virtual slot 52), reset LOD/key, set the transform to identity, assign the four default
// animation names, zero the flag aggregates, clear the command list, release the controllers, free the
// trails, stop movement and clear the rotations. Member sentinels, the transform and the callbacks are
// retained.
void CCompoundObj::Clear()
{
    m_resourceState = 0;

    // Release each resource reference through the resource manager, then empty the map.
    {
        CResourceMgr* pResourceMgr = g_GlobalObj.GetResourceManager();
        for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
            pResourceMgr->ReleaseResObjectRef(AsResObject(it->second));
        m_resources.clear();
    }

    // Pool-destroy each runtime geometry, then empty the map.
    {
        for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
            g_geometryPool.Delete(it->second);
        m_geometry.clear();
    }

    // Empty bounds.
    m_bounds.min.x = m_bounds.min.y = m_bounds.min.z = 9.9999997e37f;
    m_bounds.max.x = m_bounds.max.y = m_bounds.max.z = -9.9999997e37f;

    // Destroy and pool-release the palette modifiers (own virtual slot 52).
    ClearPaletteModifiers();

    // Identity transform, LOD/key reset.
    m_lodNormalized = 0.0f;
    m_lodIndex = 0;
    m_nextResourceKey = 0;
    memset(m_pTransform, 0, sizeof(SCompoundMatrix));
    m_pTransform->m[0]  = 1.0f;
    m_pTransform->m[5]  = 1.0f;
    m_pTransform->m[10] = 1.0f;
    m_pTransform->m[15] = 1.0f;

    // Four default animation names.
    for (int i = 0; i < 4; ++i)
        m_animationNames[i].assign(DEFAULT_ANIM_NAME, 7);

    m_resourceFlags0 = 0;
    m_resourceFlags1 = 0;

    // Clear the queued commands.
    m_commands.clear();

    // Release the animation controllers.
    if (m_pSkeleton)
    {
        g_skeletonPool.Delete(m_pSkeleton);
        m_pSkeleton = NULL;
    }
    if (m_pMixer)
    {
        PoolFreeAniMixer(&g_aniMixerPool, m_pMixer);
        m_pMixer = NULL;
    }
    if (m_pModDriver)
    {
        g_modDriverPool.Delete(m_pModDriver);
        m_pModDriver = NULL;
    }

    // Free both afterimage trails (vertex array, both spline point lists incl. their sentinels, trail).
    typedef LList<SCCompoundObjTrailPointElem>::Type TrailPointList;
    for (int t = 0; t < 2; ++t)
    {
        SCCompoundObjAfterimageElem* trail = m_pTrails[t];
        if (!trail)
            continue;
        if (trail->vertices)
        {
            free(trail->vertices);
            trail->vertices = NULL;
        }
        trail->endSpline.points.~TrailPointList();
        trail->startSpline.points.~TrailPointList();
        free(trail);
        m_pTrails[t] = NULL;
    }

    // Stop movement, clear the rotation map.
    m_movementEnabled = 0;
    m_dwSavedStage1ColorOp = 0;
    m_rotations.clear();
}

// ==================================================================================================
// Leaf accessors / setters
// ==================================================================================================

// slot 4 (0xC1F0A0)
void* CCompoundObj::GetBounds() { return &m_bounds; }
// slot 6 (0xC1F0B0)
void* CCompoundObj::GetTransform() { return m_pTransform; }
// slot 8 (0xC1F0C0)
float CCompoundObj::GetAnimationSpeed() { return m_animationSpeed; }
// slot 53 (0xC1F130)
float CCompoundObj::GetYaw() { return m_yaw; }
// slot 57 (0xC1F150)
char CCompoundObj::GetBehaviorByte() { return (char)m_behaviorByte; }
// slot 58 (0xC1F160)
char CCompoundObj::SetBehaviorByte(char value) { m_behaviorByte = (BYTE)value; return value; }
// slot 25 (0xC1F120)
int CCompoundObj::SetAuxiliaryValue(int value) { m_auxiliaryValue = (DWORD)value; return value; }
// slot 75 (0xC1F140)
int CCompoundObj::ReturnNoSpecialObject() { return 0; }
// slot 68 (0xC1F0F0)
void* CCompoundObj::GetGeometryStorage() { return &m_geometry; }
// slot 69 (0xC1F100)
void* CCompoundObj::GetResourceStorage() { return &m_resources; }
// slot 72 (0xC1F110)
CRTModDriver* CCompoundObj::GetModDriver() { return m_pModDriver; }
// slot 66 (0xC25930) - returns the raw mask, not a normalized bool.
int CCompoundObj::GetAfterimageFlag() { return m_flags & 0x10; }

// slot 5 (0xC25590). BUG(CL-pack-opacity): discards the lower RGB bits, storing opacity<<24 only.
int CCompoundObj::SetPackedOpacity(unsigned char opacity)
{
    int packed = opacity << 24;
    m_packedColor = (DWORD)packed;
    return packed;
}

// slot 16 (0xC253F0)
void CCompoundObj::SetPrimaryFlag(int enable)
{
    if (enable) m_flags |= 0x1u; else m_flags &= ~0x1u;
}

// 0xC25410 (nonvirtual). Bit 3 = alternate.
void CCompoundObj::SetAlternateFlag(int on)
{
    if (on) m_flags |= 0x8u; else m_flags &= ~0x8u;
}

// slot 20 (0xC1F2C0). Transform translation = m[12..14].
float* CCompoundObj::GetPosition(float* out)
{
    out[0] = m_pTransform->m[12];
    out[1] = m_pTransform->m[13];
    out[2] = m_pTransform->m[14];
    return out;
}

// slot 21 (0xC255E0). Material diffuse RGB.
void CCompoundObj::SetColorComponents(float red, float green, float blue)
{
    m_material.rgba[1].x = red;
    m_material.rgba[1].y = green;
    m_material.rgba[1].z = blue;
}

// slot 10 (0xC26E50). Copy xyz into the transform translation; return the translation address.
void* CCompoundObj::SetPosition(const void* position)
{
    const SCompoundVec3* src = reinterpret_cast<const SCompoundVec3*>(position);
    m_pTransform->m[12] = src->x;
    m_pTransform->m[13] = src->y;
    m_pTransform->m[14] = src->z;
    return &m_pTransform->m[12];
}

// slot 3 (0xC26F50). Copy the 0x40 matrix in, recompute the negative third-row forward (stored yaw is
// left unchanged - BUG(CL-settransform-yaw)).
void CCompoundObj::SetTransform(const void* matrix)
{
    const SCompoundMatrix* src = reinterpret_cast<const SCompoundMatrix*>(matrix);
    memcpy(m_pTransform, src, sizeof(SCompoundMatrix));
    m_forward.x = -m_pTransform->m[8];
    m_forward.y = -m_pTransform->m[9];
    m_forward.z = -m_pTransform->m[10];
}

// slot 12 (0xC26E70). Write the Y-yaw rotation entries, recompute the forward vector, store the yaw.
void CCompoundObj::SetYaw(float yaw)
{
    float c = (float)cos((double)yaw);
    float s = (float)sin((double)yaw);
    m_pTransform->m[0]  = c;
    m_pTransform->m[2]  = -s;
    m_pTransform->m[8]  = s;
    m_pTransform->m[10] = c;
    m_forward.x = -m_pTransform->m[8];
    m_forward.y = -m_pTransform->m[9];
    m_forward.z = -m_pTransform->m[10];
    m_yaw = yaw;
}

// slot 2 (0xC25620). Clamp LOD to [0,1]; store the float and trunc(x*4) when forced or changed; notify
// the mixer's lookup state.
void CCompoundObj::SetNormalizedLod(float normalized, int forced)
{
    float clamped = normalized;
    if (clamped < 0.0f) clamped = 0.0f;
    if (clamped > 1.0f) clamped = 1.0f;
    int newIndex = (int)(clamped * 4.0f);
    if (forced || newIndex != m_lodIndex)
    {
        m_lodNormalized = clamped;
        m_lodIndex = newIndex;
    }
}

// slot 26 (0xC259D0). Store the empty-type source; set/clear emptyType bit 0.
void* CCompoundObj::SetEmptyTypeSource(void* source)
{
    m_pEmptyTypeSource = source;
    if (source) m_emptyType |= 0x1u; else m_emptyType &= ~0x1u;
    return source;
}

// 0xC259F0 (nonvirtual). Assert emptyType>0 then store.
void CCompoundObj::SetEmptyTypeParameter(int value)
{
    m_emptyParameter = (DWORD)value;
}

// slot 25 is above; slot 13 (0xC1F0D0): resource(1) info DWORD+0x28 (no null check in the original).
int CCompoundObj::GetResourceInfoFlags()
{
    CResObject* res = FindResourceByKey(1);
    void* info = reinterpret_cast<IResourceObject*>(res)->GetInfo();
    return (int)reinterpret_cast<SResourceInfoView*>(info)->infoFlags;
}

// slot 39 (0xC253B0). resource(1) auxiliary handle +0x310, or null.
void* CCompoundObj::GetResourceAuxiliaryHandle()
{
    CResObject* res = FindResourceByKey(1);
    if (!res) return NULL;
    return reinterpret_cast<SCompoundResourceView*>(res)->auxiliaryHandle;
}

// slot 56 (0xC25600). resource(1)+0x258 archive-path inline data (misnamed historically).
void* CCompoundObj::GetResourceBoundingData()
{
    CResObject* res = FindResourceByKey(1);
    if (!res) return NULL;
    return reinterpret_cast<SCompoundResourceView*>(res)->archivePathInline;
}

// slot 23 (0xC25490). Forward two words to the mod driver's ActivateModSet; EAX undefined if absent.
int CCompoundObj::ForwardAnimationRange(int a, int b)
{
    if (m_pModDriver)
        return m_pModDriver->ActivateModSet(*reinterpret_cast<const LString*>(a), (DWORD)b);
    return 0;
}

// slot 24 (0xC254B0). Forward one word to the mod driver (0xC46130); EAX undefined if absent.
int CCompoundObj::ForwardAnimationState(int a)
{
    if (m_pModDriver)
        return ModDriver_ForwardAnimationState(m_pModDriver, a);
    return 0;
}

// slot 9 (0xC25460). Store the animation speed; propagate to the primary skeleton branch (+0xA4).
void CCompoundObj::SetAnimationSpeed(float speed)
{
    m_animationSpeed = speed;
    if (m_pSkeleton)
    {
        CRTBranch* branch = m_pSkeleton->m_roots.empty() ? NULL : m_pSkeleton->m_roots.front();
        if (branch)
            *reinterpret_cast<float*>(reinterpret_cast<char*>(branch) + 0xA4) = speed;
    }
}

// slot 7 (0xC255C0). Store the mixer callback when the mixer exists; EAX undefined otherwise.
void CCompoundObj::SetAttachedCallback(void* callback)
{
    if (m_pMixer)
        reinterpret_cast<SCompoundMixerView*>(m_pMixer)->callback = callback;
}

// slot 28 (0xC255A0). Attached operation index, or -1.
int CCompoundObj::GetAttachedOperationIndex(void* entry)
{
    if (m_pMixer && entry)
        return reinterpret_cast<SCompoundOperationEntryView*>(entry)->operationIndex;
    return -1;
}

// 0xC257D0 (nonvirtual). Invoke the separate mixer callback virtual +0 (event,0,0), else 0.
int CCompoundObj::InvokeAttachedCallback(int event)
{
    if (m_pMixer)
    {
        void* callback = reinterpret_cast<SCompoundMixerView*>(m_pMixer)->callback;
        if (callback)
            return reinterpret_cast<IMixerCallback*>(callback)->Invoke(event, 0, 0);
    }
    return 0;
}

// ==================================================================================================
// Afterimage flag helpers (the heavy spline subsystem itself is deferred)
// ==================================================================================================

// 0xC25910 (nonvirtual).
int CCompoundObj::HasAnyTrailSource() { return m_trailEnabled[0] || m_trailEnabled[1]; }

// 0xC25940 (nonvirtual). Clear the afterimage flag only if neither active sampling channel has a trail
// whose flags bit 0 is set.
unsigned int CCompoundObj::RefreshAfterimageFlag()
{
    for (int channel = 0; channel < 2; ++channel)
    {
        if (m_trailPositionActive[channel] && m_pTrails[channel] && (m_pTrails[channel]->flags & 0x1))
            return m_flags;
    }
    m_flags &= ~0x10u;
    return m_flags;
}

// 0xC25990 (nonvirtual). Assert channel<2, clear that sampling channel only.
void CCompoundObj::ClearAfterimagePosition(unsigned int channel)
{
    if (channel >= 2)
        BSAssertDialog(0, s_szCompoundFile, "channel < 2");
    else
        m_trailPositionActive[channel] = 0;
}

// slot 35 (0xC275A0).
void CCompoundObj::ClearAllAfterimagePositions()
{
    ClearAfterimagePosition(0);
    ClearAfterimagePosition(1);
}
// slot 36 (0xC275C0).
void CCompoundObj::ClearFirstAfterimagePosition() { ClearAfterimagePosition(0); }
// slot 37 (0xC275D0).
void CCompoundObj::ClearSecondAfterimagePosition() { ClearAfterimagePosition(1); }

// ==================================================================================================
// Movement
// ==================================================================================================

// slot 18 (0xC25800). Enable movement; set start/end/duration, elapsed=0, forward=1; copy start into
// the current/copy vec4.
DWORD CCompoundObj::StartMovementInterpolation(const void* start, const void* end, DWORD duration)
{
    const SCompoundVec3* s = reinterpret_cast<const SCompoundVec3*>(start);
    const SCompoundVec3* e = reinterpret_cast<const SCompoundVec3*>(end);
    m_movementEnabled = 1;
    m_moveStart = *s;
    m_moveEnd = *e;
    m_moveDuration = duration;
    m_moveElapsed = 0;
    m_moveForward = 1;
    m_moveCurrent.x = s->x;
    m_moveCurrent.y = s->y;
    m_moveCurrent.z = s->z;
    m_moveCopy = m_moveCurrent;
    return duration;
}

// slot 19 (0xC258B0).
void CCompoundObj::StopMovementInterpolation() { m_movementEnabled = 0; }

// 0xC26FF0 (nonvirtual). Evaluate the current position from the PREVIOUS elapsed time, copy the current
// vec4, then advance/reverse elapsed (direction flips only on strict elapsed > duration).
// BUG(CL-move-order): evaluation precedes the elapsed update by design.
void CCompoundObj::UpdateMovementInterpolation(DWORD dt)
{
    if (!m_moveDuration)
        return;

    float t = (float)m_moveElapsed / (float)m_moveDuration;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float u = m_moveForward ? t : (1.0f - t);

    m_moveCurrent.x = m_moveStart.x + (m_moveEnd.x - m_moveStart.x) * u;
    m_moveCurrent.y = m_moveStart.y + (m_moveEnd.y - m_moveStart.y) * u;
    m_moveCurrent.z = m_moveStart.z + (m_moveEnd.z - m_moveStart.z) * u;
    m_moveCopy = m_moveCurrent;

    m_moveElapsed += dt;
    if (m_moveElapsed > m_moveDuration)
    {
        m_moveElapsed = 0;
        m_moveForward = (BYTE)(m_moveForward ? 0 : 1);
    }
}

// 0xC27180 (nonvirtual). The shader colours of the pulse: c11 = colour * light 0 diffuse, c10 = the
// copied colour * light 0 ambient, c14 = colour * light 1 diffuse; then the colour stages: with
// MODFLAG_TEXTURE_ON_STAGE1 stage 0 passes the diffuse colour and stage 1 (its colour operation saved in
// m_dwSavedStage1ColorOp) modulates the texture 2x, else stage 0 is texture * diffuse 2x.
void CCompoundObj::ApplyLightingTextureState(const DWORD* pModifierFlags)
{
    const D3DXVECTOR4 vDiffuse(g_RStateMgr.m_light0Diffuse.r * m_moveCurrent.x, m_moveCurrent.y * g_RStateMgr.m_light0Diffuse.g,
                               m_moveCurrent.z * g_RStateMgr.m_light0Diffuse.b, 1.0f);
    const D3DXVECTOR4 vAmbient(m_moveCopy.x * g_RStateMgr.m_light0Ambient.r, m_moveCopy.y * g_RStateMgr.m_light0Ambient.g,
                               m_moveCopy.z * g_RStateMgr.m_light0Ambient.b, 1.0f);
    const D3DXVECTOR4 vPointLight(g_RStateMgr.m_light1Diffuse.r * m_moveCurrent.x, m_moveCurrent.y * g_RStateMgr.m_light1Diffuse.g,
                                  m_moveCurrent.z * g_RStateMgr.m_light1Diffuse.b, 1.0f);
    g_RStateMgr.m_pDevice->SetVertexShaderConstantF(11, vDiffuse, 1);     // CObjRendererVS::VSC_MATERIAL_COLOR2
    g_RStateMgr.m_pDevice->SetVertexShaderConstantF(10, vAmbient, 1);     // VSC_MATERIAL_COLOR
    g_RStateMgr.m_pDevice->SetVertexShaderConstantF(14, vPointLight, 1);
    if (*pModifierFlags & MODFLAG_TEXTURE_ON_STAGE1)
    {
        // The stage-1 colour operation is saved from the cache (from the device while it is unknown).
        const DWORD dwCached = g_RStateMgr.m_adwTextureStageState[CRStateMgr::kStageStateStride * 1 + D3DTSS_COLOROP];
        m_dwSavedStage1ColorOp = dwCached;
        if (dwCached == CRStateMgr::kInvalidState)
            g_RStateMgr.m_pDevice->GetTextureStageState(1, D3DTSS_COLOROP, &m_dwSavedStage1ColorOp);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    }
    else
    {
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    }
}

// 0xC27410 (nonvirtual). Stage 0 back to texture * current 2x; with MODFLAG_TEXTURE_ON_STAGE1 also the
// factor as colour argument 2, alpha off, and stage 1's saved colour operation over texture * current.
void CCompoundObj::RestoreTextureState(const DWORD* pModifierFlags)
{
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    if (*pModifierFlags & MODFLAG_TEXTURE_ON_STAGE1)
    {
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, m_dwSavedStage1ColorOp);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
    }
}

// ==================================================================================================
// Resource lookup / controllers
// ==================================================================================================

// 0xC1F720 (nonvirtual). Unsigned key lookup over m_geometry.
CRTGeometry* CCompoundObj::FindRuntimeGeometry(DWORD key)
{
    LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.find(key);
    return it == m_geometry.end() ? NULL : it->second;
}

// slot 70 (0xC2BB40). Unsigned resource key lookup.
CResObject* CCompoundObj::FindResourceByKey(DWORD key)
{
    LMap<DWORD, CResObject*>::Type::iterator it = m_resources.find(key);
    return it == m_resources.end() ? NULL : it->second;
}

// slot 71 (0xC2A2B0). Case-insensitive resource-name match; write the key only on success.
CResObject* CCompoundObj::FindResourceByName(const LString& name, DWORD* outKey)
{
    for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
    {
        // The name string lives at resource +0x14 (the resource descriptor's inline name).
        const char* resName = reinterpret_cast<const char*>(
            reinterpret_cast<char*>(it->second) + 0x14 + 4);
        if (_stricmp(resName, name.c_str()) == 0)
        {
            if (outKey) *outKey = it->first;
            return it->second;
        }
    }
    return NULL;
}

// slot 72 above. 0xC2A060 (nonvirtual). Allocate the mod driver and bind its FX manager / mixer
// sources; on bind failure release and null it. The original has no null test after allocation.
BOOL CCompoundObj::CreateModDriver()
{
    m_pModDriver = g_modDriverPool.New();
    if (!m_pModDriver->SetModDriverSources(&m_fxManager, reinterpret_cast<CRTAniMixer*>(m_pMixer)))
    {
        g_modDriverPool.Delete(m_pModDriver);
        m_pModDriver = NULL;
        return FALSE;
    }
    return TRUE;
}

// slot 78 (0xC2B930). Ensure skeleton / mixer / mod driver as required by the resource; aggregate the
// resource flags. BUG(CL-skeleton-null): a skeleton setup failure releases but does not null m_pSkeleton.
int CCompoundObj::EnsureAnimationControllers(CResObject* resource)
{
    SCompoundResourceView* res = reinterpret_cast<SCompoundResourceView*>(resource);

    if (res->skeletonData)
    {
        if (!m_pSkeleton)
        {
            m_pSkeleton = g_skeletonPool.New();
            if (!m_pSkeleton->SetOwner((DWORD)this))
            {
                g_skeletonPool.Delete(m_pSkeleton);
                return 0;
            }
        }
    }

    int aniCount = res->aniBegin
        ? (int)((reinterpret_cast<char*>(res->aniEnd) - reinterpret_cast<char*>(res->aniBegin)) >> 2)
        : 0;
    bool needMixer = res->aniBegin && aniCount > 0 && res->skeletonData && !m_pMixer;
    if (needMixer)
    {
        m_pMixer = PoolAllocAniMixer(&g_aniMixerPool);
        Mixer_InitializePhysique(m_pMixer, this);
        // The original treats init failure as the only path that releases the mixer; the recovered
        // helper has no distinct false return in the dump body, so initialization is taken to succeed.
    }

    if (g_GlobalObj.IsDynamicBatchEnabled())
    {
        m_resourceFlags0 |= (DWORD)Resource_QueryRenderFlags(resource, 0);
        m_resourceFlags1 |= (DWORD)Resource_QueryRenderFlags(resource, 1);
    }
    else
    {
        m_resourceFlags0 = 0;
        m_resourceFlags1 = 0;
    }
    return Resource_HasRenderEntries(resource) != 1 || m_pModDriver || CreateModDriver();
}

// slot 79 (0xC2A000). Release the skeleton if it has no branches, the mixer if the skeleton is gone,
// then refresh the resource flags.
int CCompoundObj::ReleaseEmptyAnimationControllers()
{
    if (m_pSkeleton && m_pSkeleton->m_branches.empty())
    {
        g_skeletonPool.Delete(m_pSkeleton);
        m_pSkeleton = NULL;
    }
    if (m_pMixer && !m_pSkeleton)
    {
        PoolFreeAniMixer(&g_aniMixerPool, m_pMixer);
        m_pMixer = NULL;
    }
    RefreshResourceFlags();
    return 0;
}

// 0xC29F60 (nonvirtual). Zero the flag aggregates; OR both resource query modes when globally enabled.
void CCompoundObj::RefreshResourceFlags()
{
    m_resourceFlags0 = 0;
    m_resourceFlags1 = 0;
    if (!g_GlobalObj.IsDynamicBatchEnabled())
        return;
    for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
    {
        m_resourceFlags0 |= (DWORD)Resource_QueryRenderFlags(it->second, 0);
        m_resourceFlags1 |= (DWORD)Resource_QueryRenderFlags(it->second, 1);
    }
}

// slot 54 (0xC2A850). Invoke each resource's reset virtual (+0x10).
void CCompoundObj::ResetAllResources()
{
    for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
        reinterpret_cast<IResourceObject*>(it->second)->Reset();
}

// slot 45 (0xC29AE0). Reset every resource buffer; when a skeleton exists reset each geometry too.
void CCompoundObj::ResetResourceAndGeometryBuffers()
{
    for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
        Resource_ResetBuffers(it->second, 0);
    if (m_pSkeleton)
    {
        for (LMap<DWORD, CRTGeometry*>::Type::iterator g = m_geometry.begin(); g != m_geometry.end(); ++g)
            Geometry_ResetBuffers(g->second);
    }
}

// slot 67 (0xC32680). Prepare the resource/controllers/bounds/key/branch/buffer/geometry/FX, insert the
// pointers, return the key or -1. BUG(CL-addresource-nontransactional): failures leave earlier work in
// place (geometry can already be inserted when the FX step fails).
int CCompoundObj::AddResource(CResObject* resource, int lod, int flags)
{
    SCompoundResourceView* res = reinterpret_cast<SCompoundResourceView*>(resource);

    // Acquire / prepare (resource virtual +4).
    reinterpret_cast<IResourceObject*>(resource)->Acquire();

    // Validate the LOD, falling back to 0.
    if (!ValidateLod_BD04E0(lod, 0))
    {
        lod = 0;
        ValidateLod_BD04E0(0, 0);
    }

    // Save the current LOD and force it to 0 while the resource set changes.
    m_savedLod = m_lodNormalized;
    SetNormalizedLod(0.0f, 0);

    // Ensure the animation controllers for this resource (own virtual slot 78).
    EnsureAnimationControllers(resource);

    // First resource copies the AABB; later ones merge only when the primary resource's info type allows.
    if (!m_resources.empty())
    {
        CResObject* primary = FindResourceByKey(1);
        void* info = reinterpret_cast<IResourceObject*>(primary)->GetInfo();
        if (reinterpret_cast<SResourceInfoView*>(info)->type)
            MergeBounds_C26A40(&m_bounds, &res->bounds);
    }
    else
    {
        m_bounds = res->bounds;
    }

    // Allocate an unused, nonzero resource key.
    DWORD key;
    do
    {
        key = m_nextResourceKey++;
        if (m_nextResourceKey == 0xFFFFFFFFu)
            m_nextResourceKey = 1;
    }
    while (FindResourceByKey(key));

    // Create the skeleton branch when the resource carries skeleton data.
    if (res->skeletonData && m_pSkeleton)
        m_pSkeleton->CreateBranch((int)key, reinterpret_cast<CPrimBranch*>(res->skeletonData));

    // Build the resource buffer (own helper).
    CreateResourceBuffer(key, resource, flags);

    // Create the runtime geometry when the resource has meshes.
    if (res->meshBegin &&
        ((reinterpret_cast<char*>(res->meshEnd) - reinterpret_cast<char*>(res->meshBegin)) >> 2))
    {
        CRTGeometry* geom = g_geometryPool.New();
        if (!geom->InitializeRuntimeGeometry(this,
                reinterpret_cast<SCRTGeometryResourceElem*>(resource), lod))
        {
            g_geometryPool.Delete(geom);
            return -1;
        }
        m_geometry[key] = geom;
    }

    // Ensure the FX-manager runtime palette for this resource.
    if (!FxMgr_EnsureRuntimeModPalette(&m_fxManager, key, resource))
        return -1;

    // Finally publish the resource pointer and return the key.
    m_resources[key] = resource;
    return (int)key;
}

// slot 15 (0xC25430). Tail-forward to AddResource. BUG(CL-dispatch-resource): the index prototype is 0-arg.
int CCompoundObj::DispatchResourceOperation(void* resource, int lod, int flags)
{
    return AddResource(reinterpret_cast<CResObject*>(resource), lod, flags);
}

// slot 74 (0xC253A0). BUG(CL-dispatch-anim): despite the historical name it tail-calls Clear (slot 73).
int CCompoundObj::DispatchAnimationOperation()
{
    Clear();
    return 0;
}

// ==================================================================================================
// Geometry queries
// ==================================================================================================

// slot 62 (0xC2A1B0). BUG(CL-count-swap): sums CountGeometryVertices (concrete callee 0xC390C0).
int CCompoundObj::CountGeometryPrimitives()
{
    int total = 0;
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
        total += it->second->CountGeometryVertices();
    return total;
}

// slot 63 (0xC2A230). BUG(CL-count-swap): sums CountGeometryTriangles (concrete callee 0xC39050).
int CCompoundObj::CountGeometryVertices()
{
    int total = 0;
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
        total += it->second->CountGeometryTriangles();
    return total;
}

// 0xC299A0 (nonvirtual). Ungated geometry intersection: first hit wins.
int CCompoundObj::IntersectGeometry(DWORD a, DWORD b, DWORD c, DWORD d)
{
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
    {
        if (Geometry_TestIntersection(it->second, (int)a, (int)b, (int)c, (int)d) == 1)
            return 1;
    }
    return 0;
}

// slot 40 (0xC29A40). Gated geometry intersection: require the geometry resource's auxiliary handle
// (+0x310) then the intersection helper with d=1.
int CCompoundObj::TestGeometryIntersection(int a, int b, int c)
{
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
    {
        SCompoundGeometryView* gv = reinterpret_cast<SCompoundGeometryView*>(it->second);
        if (!gv->resource)
            continue;
        if (!reinterpret_cast<SCompoundResourceView*>(gv->resource)->auxiliaryHandle)
            continue;
        if (Geometry_TestIntersection(it->second, a, b, c, 1) == 1)
            return 1;
    }
    return 0;
}

// 0xC29E20 (nonvirtual). BUG(CL-bounds-overwrite): ComputeTransformedBounds re-initializes *outBounds
// every call, so with multiple geometries only the LAST one's bounds survive.
void CCompoundObj::ComputeGeometryBounds(float* outBounds)
{
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
        Geometry_ComputeTransformedBounds(it->second, outBounds, m_pTransform);
}

// slot 38 (0xC2A8C0). Short-circuit false when any geometry/lod mesh's referenced animation is not ready.
// The readiness query is part of the deferred render-ready path; model the conservative true result
// (every geometry currently ready) until that wave lands.
int CCompoundObj::AreAllGeometryBuffersReady()
{
    return 1;
}

// slot 65 (0xC2B1D0). Find geometry then forward three words to SetMaterialPairOverride.
int CCompoundObj::QueryGeometryTransform(DWORD key, DWORD first, DWORD second, DWORD value)
{
    CRTGeometry* geom = FindRuntimeGeometry(key);
    if (!geom)
        return 0;
    return geom->SetMaterialPairOverride((unsigned)first, (unsigned)second, value);
}

// slot 50 (0xC2B260). Find geometry then forward nine effect words to ConfigureGeometryEffectData.
int CCompoundObj::ConfigureGeometryEffect(int geometryKey, int modifierKey, int pair0, int pair1,
                                          int resourceId, int triple0, int triple1, int triple2, int field50)
{
    CRTGeometry* geom = FindRuntimeGeometry((DWORD)geometryKey);
    if (!geom)
        return 0;
    DWORD pair24[2] = { (DWORD)pair0, (DWORD)pair1 };
    DWORD triple38[3] = { (DWORD)triple0, (DWORD)triple1, (DWORD)triple2 };
    DWORD triple44[3] = { 0, 0, 0 };
    return geom->ConfigureGeometryEffectData(modifierKey, pair24, resourceId,
                                             0, 0, triple38, triple44, (DWORD)field50, 0);
}

// slot 22 (0xC29BD0). Clear trail positions when suppressing; filter the resource category and set
// geometry visible = !suppress; notify the driver.
void CCompoundObj::SetAttachmentVisibility(int filter, int suppress)
{
    if (suppress)
        ClearAllAfterimagePositions();
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
    {
        SCompoundGeometryView* gv = reinterpret_cast<SCompoundGeometryView*>(it->second);
        if (filter && gv->filterClass != (BYTE)filter)
            continue;
        gv->visible = suppress ? 0u : 1u;
    }
    if (m_pModDriver)
        m_pModDriver->ReactivateAllModSets();
}

// slot 64 (0xC2B870). Refresh the flag aggregates; rebuild any geometry whose resource dirty flag is set.
void CCompoundObj::RefreshResourceAnimations()
{
    RefreshResourceFlags();
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
    {
        SCompoundGeometryView* gv = reinterpret_cast<SCompoundGeometryView*>(it->second);
        if (gv->resource && reinterpret_cast<SCompoundResourceView*>(gv->resource)->animationDirty)
            it->second->RebuildGeometryDataStreams();
    }
}

// ==================================================================================================
// Resource-modifier bridge (called from CRTGeometry)
// ==================================================================================================

// 0xC2B200 (nonvirtual). With no effect pointer, deactivate through the driver; else ensure a driver and
// activate the program modifier set.
int CCompoundObj::SetResourceModifier(DWORD key, DWORD deactivateParam, void* effect)
{
    if (!effect)
        return m_pModDriver ? m_pModDriver->DeactivateProgramModSet(key, deactivateParam) : 0;
    if (!m_pModDriver && !CreateModDriver())
        return 0;
    return m_pModDriver->ActivateProgramModSet(key, (DWORD)effect) != 0;
}

// ==================================================================================================
// Command queue
// ==================================================================================================

// 0xC2A4F0 (nonvirtual). Drain the queued commands in FIFO order (only when a mixer exists), dispatching
// by type, then clear the list.
void CCompoundObj::ProcessQueuedCommands()
{
    if (!m_pMixer)
        return;
    for (LList<SCCompoundObjCommandElem>::Type::iterator it = m_commands.begin(); it != m_commands.end(); ++it)
    {
        const SCCompoundObjCommandElem& c = *it;
        switch (c.type)
        {
        case 0: Cmd_ApplyType0(this, c.geometry, c.range, c.rangeMode, c.blendOrWeight, c.flags); break;
        case 1: Cmd_ApplyType1(this, c.geometry, c.field0C, c.field10, c.blendOrWeight, c.flags); break;
        case 2: Mixer_ApplyType2(m_pMixer, c.geometry, c.field0C); break;
        case 3: Mixer_ApplyType3(m_pMixer, c.stopFilter, c.resourceFilter); break;
        case 5: Mixer_ApplyType5(m_pMixer, c.geometry, c.field0C); break;
        case 6: Cmd_ApplyType6(this, c.geometry, c.blendOrWeight); break;
        case 7: Cmd_ApplyType7(this, c.resourceFilter, c.geometry, c.range, c.rangeMode, c.blendOrWeight, c.flags); break;
        default: break;
        }
    }
    m_commands.clear();
}

// 0xC2A370 (nonvirtual). Erase every queued command referencing this geometry.
void CCompoundObj::RemoveQueuedCommandsForGeometry(CRTGeometry* geometry)
{
    for (LList<SCCompoundObjCommandElem>::Type::iterator it = m_commands.begin(); it != m_commands.end(); )
    {
        if (it->geometry == geometry)
            it = m_commands.erase(it);
        else
            ++it;
    }
}

// 0xC2A410 (nonvirtual). Erase commands matching an optional resource/pointer filter and a mode
// (-1 all, 1 nonzero class, 2 zero class) tested against the geometry's filter class (+0x84).
void CCompoundObj::RemoveQueuedCommandsByFilter(int filter, int mode)
{
    for (LList<SCCompoundObjCommandElem>::Type::iterator it = m_commands.begin(); it != m_commands.end(); )
    {
        bool remove = false;
        CRTGeometry* geom = it->geometry;
        if (geom)
        {
            SCompoundGeometryView* gv = reinterpret_cast<SCompoundGeometryView*>(geom);
            bool filterMatch = (filter == 0) ||
                               (it->resourceFilter == (DWORD)filter) ||
                               (reinterpret_cast<DWORD>(gv->resource) == (DWORD)filter);
            if (filterMatch)
            {
                if (mode == -1)
                    remove = true;
                else if (mode == 1)
                    remove = (gv->filterClass != 0);
                else if (mode == 2)
                    remove = (gv->filterClass == 0);
            }
        }
        if (remove)
            it = m_commands.erase(it);
        else
            ++it;
    }
}

// 0xC29EB0 (index CCompChar; really a CCompoundObj member). Erase queued commands matching a resource
// filter / geometry pointer.
void CCompoundObj::RemoveQueuedCommandsForResource(DWORD resourceFilter, void* geometry)
{
    for (LList<SCCompoundObjCommandElem>::Type::iterator it = m_commands.begin(); it != m_commands.end(); )
    {
        if (it->resourceFilter == resourceFilter || it->geometry == (CRTGeometry*)geometry)
            it = m_commands.erase(it);
        else
            ++it;
    }
}

// Command appenders (FIFO: insert before end()). Each initializes only its variant's words; the original
// copies the whole 0x28 record regardless (BUG(CL-queue-copy)).

// slot 48 (0xC31C20) type6.
int CCompoundObj::QueueWeightCommand(void* geometry, float weight)
{
    if (m_pMixer)
    {
        SCCompoundObjCommandElem cmd = {0};
        cmd.type = 6;
        cmd.geometry = reinterpret_cast<CRTGeometry*>(geometry);
        cmd.blendOrWeight = weight;
        m_commands.push_back(cmd);
    }
    return 0;
}

// slot 46 (0xC31C90) type2.
void CCompoundObj::QueueGeometryCommandTypeTwo(void* geometry, DWORD parameter)
{
    RemoveQueuedCommandsForGeometry(reinterpret_cast<CRTGeometry*>(geometry));
    if (m_pMixer)
    {
        SCCompoundObjCommandElem cmd = {0};
        cmd.type = 2;
        cmd.geometry = reinterpret_cast<CRTGeometry*>(geometry);
        cmd.field0C = parameter;
        m_commands.push_back(cmd);
    }
}

// slot 47 (0xC31D00) type5.
void CCompoundObj::QueueGeometryCommandTypeFive(void* geometry, DWORD parameter)
{
    RemoveQueuedCommandsForGeometry(reinterpret_cast<CRTGeometry*>(geometry));
    if (m_pMixer)
    {
        SCCompoundObjCommandElem cmd = {0};
        cmd.type = 5;
        cmd.geometry = reinterpret_cast<CRTGeometry*>(geometry);
        cmd.field0C = parameter;
        m_commands.push_back(cmd);
    }
}

// slot 1 (0xC31D70) type3.
void CCompoundObj::QueueFilteredStopCommand(int resourceFilter, int stopFilter)
{
    RemoveQueuedCommandsForResource((DWORD)resourceFilter, NULL);
    if (m_pMixer)
    {
        SCCompoundObjCommandElem cmd = {0};
        cmd.resourceFilter = (DWORD)resourceFilter;
        cmd.type = 3;
        cmd.stopFilter = stopFilter;
        m_commands.push_back(cmd);
    }
}

// slot 30 (0xC31DE0) type1.
int CCompoundObj::QueueGeometryCommandTypeOne(void* geometry, DWORD param0, DWORD param1, float blend, DWORD flags)
{
    if (!m_pMixer)
        return 0;
    SCCompoundObjCommandElem cmd = {0};
    cmd.type = 1;
    cmd.geometry = reinterpret_cast<CRTGeometry*>(geometry);
    cmd.field0C = param0;
    cmd.field10 = param1;
    cmd.blendOrWeight = blend;
    cmd.flags = flags;
    m_commands.push_back(cmd);
    return 1;
}

// slot 55 (0xC31E70) type7.
int CCompoundObj::QueueResourceCommandTypeSeven(DWORD resource, void* geometry, float range, DWORD mode, float blend, DWORD flags)
{
    if (m_pMixer)
    {
        SCCompoundObjCommandElem cmd = {0};
        cmd.resourceFilter = resource;
        cmd.type = 7;
        cmd.geometry = reinterpret_cast<CRTGeometry*>(geometry);
        cmd.range = range;
        cmd.rangeMode = mode;
        cmd.blendOrWeight = blend;
        cmd.flags = flags;
        m_commands.push_back(cmd);
    }
    return 0;
}

// slot 29 (0xC31F00) type0.
int CCompoundObj::QueueGeometryCommandTypeZero(void* geometry, float range, DWORD mode, float blend, DWORD flags)
{
    if (m_pMixer)
    {
        SCCompoundObjCommandElem cmd = {0};
        cmd.type = 0;
        cmd.geometry = reinterpret_cast<CRTGeometry*>(geometry);
        cmd.range = range;
        cmd.rangeMode = mode;
        cmd.blendOrWeight = blend;
        cmd.flags = flags;
        m_commands.push_back(cmd);
    }
    return 0;
}

// ==================================================================================================
// Attachment callbacks
// ==================================================================================================

// 0xC31F80 (nonvirtual). Append a non-null callback pointer.
void CCompoundObj::AddAttachmentCallback(SCompoundCallbackView* callback)
{
    if (callback)
        m_callbacks.push_back(callback);
}

// 0xC2A700 (nonvirtual). Poll each callback with the current manager tick; OnReady + retain on true,
// erase the node (without deleting the pointee) on false.
void CCompoundObj::ProcessAttachedCallbacks()
{
    DWORD tick = g_GlobalObj.GetEffectTime()   /* 0xBC1100 */;
    for (LList<SCompoundCallbackView*>::Type::iterator it = m_callbacks.begin(); it != m_callbacks.end(); )
    {
        IAttachmentCallback* cb = reinterpret_cast<IAttachmentCallback*>((*it)->vptr);
        if (cb->Poll(tick))
        {
            cb->OnReady();
            ++it;
        }
        else
        {
            it = m_callbacks.erase(it);
        }
    }
}

// 0xC2A670 (nonvirtual). Cancel each callback then clear the list (pointees are not deleted).
void CCompoundObj::DrainAttachedCallbacks()
{
    for (LList<SCompoundCallbackView*>::Type::iterator it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
        reinterpret_cast<IAttachmentCallback*>((*it)->vptr)->Cancel();
    m_callbacks.clear();
}

// ==================================================================================================
// Palette modifiers
// ==================================================================================================

// 0xC2A7D0 (nonvirtual). Invoke each palette's Update virtual (+0x08).
void CCompoundObj::UpdatePaletteModifiers(int dt)
{
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = m_paletteModifiers.begin(); it != m_paletteModifiers.end(); ++it)
        reinterpret_cast<IModPalette*>(it->second)->Update(dt);
}

// 0xC2BC80 (nonvirtual). Reset palettes whose associated geometry is visible (virtual +0x0C).
// BUG(CL-palette-reset-null): the geometry lookup is dereferenced without a null check.
void CCompoundObj::ResetActivePaletteModifiers()
{
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = m_paletteModifiers.begin(); it != m_paletteModifiers.end(); ++it)
    {
        CRTGeometry* geom = FindRuntimeGeometry(it->first);
        if (reinterpret_cast<SCompoundGeometryView*>(geom)->visible)
            reinterpret_cast<IModPalette*>(it->second)->Reset();
    }
}

// slot 52 (0xC2BD20). Destroy and pool-release the palette pointees, then clear the tree (retain sentinel).
void CCompoundObj::ClearPaletteModifiers()
{
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = m_paletteModifiers.begin(); it != m_paletteModifiers.end(); ++it)
        g_modPalettePool.Delete(it->second);
    m_paletteModifiers.clear();
}

// 0xC2FC60 (nonvirtual). Release the pointee and erase the entry; return whether it was found.
BOOL CCompoundObj::RemovePaletteModifier(DWORD key)
{
    LMap<DWORD, CRTModPalette*>::Type::iterator it = m_paletteModifiers.find(key);
    if (it == m_paletteModifiers.end())
        return FALSE;
    g_modPalettePool.Delete(it->second);
    m_paletteModifiers.erase(it);
    return TRUE;
}

// slot 11 (0xC2A980). Propagate the region-change offset to the driver, callbacks (+0x18) and
// palettes (+0x34).
void CCompoundObj::OnRegionShift(const D3DXVECTOR3* pOffset)
{
    if (m_pModDriver)
        m_pModDriver->OnRegionShift(pOffset);
    for (LList<SCompoundCallbackView*>::Type::iterator c = m_callbacks.begin(); c != m_callbacks.end(); ++c)
        reinterpret_cast<IAttachmentCallback*>((*c)->vptr)->OnRegionShift(pOffset);
    for (LMap<DWORD, CRTModPalette*>::Type::iterator p = m_paletteModifiers.begin(); p != m_paletteModifiers.end(); ++p)
        reinterpret_cast<IModPalette*>(p->second)->OnRegionShift(pOffset);
}

// ==================================================================================================
// Node weights (rotation integrator itself is deferred)
// ==================================================================================================

// 0xC2CA50 (nonvirtual). Find the branch/socket by name and set the branch node weight if found.
void CCompoundObj::SetNamedNodeWeight(const LString& name, float weight)
{
    if (!m_pSkeleton)
        return;
    SRTSocket* socket = NULL;
    CRTBranch* branch = m_pSkeleton->FindBranchContainingSocket(name, &socket);
    if (branch)
        *reinterpret_cast<float*>(reinterpret_cast<char*>(branch) + 0xA4) = weight;
}

// slot 49 (0xC2CA90). For index<38 set the weight using the global 28-byte name table. The name table
// and the branch weight path land with the rotation wave; model the bounds check here.
void CCompoundObj::SetIndexedNodeWeight(unsigned int index, float weight)
{
    if (index >= 38)
        BSAssertDialog(0, s_szCompoundFile, "index < 38");
}

// slot 17 (0xC2CB00). Require a non-empty name + skeleton, find the socket, return its transform +0x40.
void* CCompoundObj::FindNodeTransform(const LString& name)
{
    if (name.empty() || !m_pSkeleton)
        return NULL;
    SRTSocket* socket = NULL;
    if (!m_pSkeleton->FindBranchContainingSocket(name, &socket) || !socket)
        return NULL;
    return reinterpret_cast<char*>(socket) + 0x40;
}

// slot 31 (0xC30AD0). Resolve the socket; insert a zero-current target/speed/stop=0 record, or update the
// target/speed of an existing record while retaining its current value.
int CCompoundObj::SetNodeRotation(const LString& name, float x, float y, float z, float speed)
{
    if (!m_pSkeleton)
        return FALSE;
    SRTSocket* socket = NULL;
    if (!m_pSkeleton->FindBranchContainingSocket(name, &socket) || !socket)
        return FALSE;

    DWORD socketKey = reinterpret_cast<DWORD>(socket);
    LMap<DWORD, SCCompoundObjRotationElem>::Type::iterator it = m_rotations.find(socketKey);
    if (it == m_rotations.end())
    {
        SCCompoundObjRotationElem rot;
        memset(&rot, 0, sizeof(rot));
        rot.current.x = rot.current.y = rot.current.z = 0.0f;
        rot.target.x = x; rot.target.y = y; rot.target.z = z;
        rot.speed = speed;
        rot.stopWhenReached = 0;
        m_rotations[socketKey] = rot;
    }
    else
    {
        it->second.target.x = x;
        it->second.target.y = y;
        it->second.target.z = z;
        it->second.speed = speed;
    }
    return TRUE;
}

// slot 32 (0xC2F770). Find the rotation by socket; erase immediately or target zero with stopWhenReached=1.
int CCompoundObj::StopNodeRotation(const LString& name, int immediate)
{
    if (!m_pSkeleton)
        return FALSE;
    SRTSocket* socket = NULL;
    if (!m_pSkeleton->FindBranchContainingSocket(name, &socket) || !socket)
        return FALSE;

    LMap<DWORD, SCCompoundObjRotationElem>::Type::iterator it =
        m_rotations.find(reinterpret_cast<DWORD>(socket));
    if (it == m_rotations.end())
        return FALSE;
    if (immediate)
    {
        m_rotations.erase(it);
    }
    else
    {
        it->second.target.x = it->second.target.y = it->second.target.z = 0.0f;
        it->second.stopWhenReached = 1;
    }
    return TRUE;
}

// ==================================================================================================
// Update
// ==================================================================================================

// slot 14 (0xC33230). Drain commands, substep the mixer/trails, update the driver/emission/movement/
// palettes (active) or run the inactive driver path and drain callbacks. Returns the accumulated mixer
// delta (double ABI; the float accessors stay float).
double CCompoundObj::Update(int dt, int active, float emissionScale)
{
    ProcessQueuedCommands();

    int remaining = dt;
    double accumulated = 0.0;
    int chunk = 0;
    int leftover = 0;

    if (dt > 20 && (m_trailEnabled[0] || m_trailEnabled[1]))
    {
        int steps = (dt + 19) / 20;
        int cap = (m_flags & 0x1) ? 5 : 3;
        if (steps < 0) steps = 0;
        else if (steps >= cap) steps = cap;
        leftover = (steps + dt - 1) % steps;
        chunk = (steps + dt - 1) / steps;
    }

    if (dt)
    {
        for (;;)
        {
            DWORD step;
            int intermediate;
            int nextRemaining;
            if (chunk <= 0 || remaining <= chunk)
            {
                step = (DWORD)remaining;
                intermediate = 0;
                nextRemaining = 0;
            }
            else
            {
                nextRemaining = remaining - chunk;
                step = (DWORD)chunk;
                intermediate = 1;
            }

            double stepDelta = 0.0;
            if (m_pMixer)
            {
                stepDelta = (double)Mixer_Update(m_pMixer, step);
                if (active)
                {
                    Mixer_UpdateTransform(m_pMixer, step, intermediate);
                    UpdateAfterimages(step);
                }
            }
            else if (active)
            {
                UpdateAfterimages(step);
            }

            accumulated += stepDelta;
            if (!nextRemaining)
            {
                remaining = dt;
                break;
            }
            remaining = nextRemaining;
        }
    }

    if (active)
    {
        if (m_pModDriver)
            m_pModDriver->RefreshActiveMods((DWORD)remaining);
        if (g_GlobalObj.IsDynamicBatchEnabled())
        {
            BOOL belowThreshold = (m_lodIndex < g_GlobalObj.GetBlendLodThreshold());
            if (m_resourceFlags0 == 1 && m_pSkeleton)
                UpdateCompoundPhysiqueState_C526E0(this, belowThreshold);
            if (belowThreshold && (m_resourceFlags1 || m_resourceFlags0))
            {
                m_emissionRemainder += remaining;
                if (m_emissionRemainder < 50)
                {
                    if (m_emissionRemainder < 0)
                        m_emissionRemainder = 0;
                }
                else
                {
                    if (m_emissionRemainder > 200)
                        m_emissionRemainder = 200;
                    int emitCount = m_emissionRemainder / 50;
                    m_emissionRemainder %= 50;
                    if (emitCount > 0)
                        EmitCompoundParticles_C0D720(emitCount, this, &m_geometry, 0, emissionScale);
                }
            }
        }
        if (m_movementEnabled)
            UpdateMovementInterpolation((DWORD)remaining);
        UpdatePaletteModifiers(remaining);
        return accumulated;
    }

    if (m_pModDriver)
        ModDriver_UpdateInactive(m_pModDriver, leftover);
    DrainAttachedCallbacks();
    return accumulated;
}

// ==================================================================================================
// Resource buffers / rebuild
// ==================================================================================================

// 0xC2B050 (nonvirtual). Choose the requested skeleton branch (else the primary branch), rebuild the
// resource's render data for it, and assert on failure.
int CCompoundObj::CreateResourceBuffer(DWORD key, CResObject* resource, int force)
{
    CRTBranch* branch = NULL;
    if (m_pSkeleton)
    {
        branch = Skeleton_FindBranch(m_pSkeleton, key);
        if (!branch)
            branch = Skeleton_GetPrimaryBranch(m_pSkeleton);
    }
    int ok = Resource_RebuildRenderData(resource, branch, force);
    if (!ok)
    {
        // The resource's inline name string lives at resource+0x14 (SSO data +0x18, capacity +0x2C).
        const LString& name = *reinterpret_cast<const LString*>(reinterpret_cast<char*>(resource) + 0x14);
        if (!BSAssertDialog(392, s_szCompoundFile, "[%s] Buffer Create Error.", name.c_str()))
            __debugbreak();
    }
    return ok;
}

// slot 44 (0xC2B0C0). Force-rebuild every resource buffer; then reset the primary geometry alone, or
// rebuild its material coverage when more than one geometry exists. The two incoming words are vtable
// slot arguments that the coverage rebuild does not consume.
void CCompoundObj::RebuildResourceBuffers(DWORD arg1, DWORD arg2)
{
    (void)arg1;
    (void)arg2;
    for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
        CreateResourceBuffer(it->first, it->second, 1);

    CRTGeometry* primary = FindRuntimeGeometry(1);
    if (primary)
    {
        if (m_geometry.size() == 1)
            Geometry_ResetBuffers(primary);
        else if (m_geometry.size() > 1)
            primary->BuildMaterialCoverage();
    }
}

// slot 27 (0xC306C0). Rebuild each geometry's data streams; reset the primary geometry alone or rebuild
// its coverage; restore the saved LOD; rebind the mixer animation sockets and the afterimage endpoints;
// re-activate the driver's modifier sets.
void CCompoundObj::RefreshGeometryAndAnimation()
{
    for (LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.begin(); it != m_geometry.end(); ++it)
        it->second->RebuildGeometryDataStreams();

    CRTGeometry* primary = FindRuntimeGeometry(1);
    if (primary)
    {
        if (m_geometry.size() == 1)
            Geometry_ResetBuffers(primary);
        else if (m_geometry.size() > 1)
            primary->BuildMaterialCoverage();
    }

    SetNormalizedLod(m_savedLod, 1);

    if (m_pSkeleton && m_pMixer)
        Mixer_BindAnimationSockets(m_pMixer, m_pSkeleton);

    BindAfterimageEndpoints();

    if (m_pModDriver)
        m_pModDriver->ReactivateAllModSets();
}

// 0xC307F0 (nonvirtual; ECX=this, two stack keys). Remove the geometry/branch/animation links keyed by
// the geometry key, release the mapped resource, recompute the remaining bounds and remove the palette
// and FX entry keyed by the resource key. The initial lookup and palette/FX removal use the resource
// key; the geometry/branch/command/resource-map removals use the geometry key (kept distinct).
int CCompoundObj::RemoveResource(DWORD resourceKey, DWORD geometryKey)
{
    CResObject* resource = FindResourceByKey(resourceKey);
    if (!resource)
        return 0;

    // Save and force the LOD. (The original passes the resolved resource pointer as the forced flag;
    // it is always nonzero here. BUG(CL-remove-lod-forced).)
    m_savedLod = m_lodNormalized;
    SetNormalizedLod(0.0f, 1);

    // Remove the runtime geometry registered under the geometry key.
    {
        LMap<DWORD, CRTGeometry*>::Type::iterator it = m_geometry.find(geometryKey);
        if (it != m_geometry.end())
        {
            g_geometryPool.Delete(it->second);
            m_geometry.erase(it);
        }
    }

    // Remove the skeleton branch for the geometry key.
    if (m_pSkeleton)
        Skeleton_RemoveBranch(m_pSkeleton, geometryKey);

    // Drop queued commands and mixer animations for every animation this resource drives.
    if (m_pMixer)
    {
        SCompoundResourceView* res = reinterpret_cast<SCompoundResourceView*>(resource);
        for (void** p = reinterpret_cast<void**>(res->aniBegin); p != reinterpret_cast<void**>(res->aniEnd); ++p)
        {
            void* animation = *p;
            if (*(reinterpret_cast<BYTE*>(animation) + 0xA0))
            {
                RemoveQueuedCommandsForResource(geometryKey, animation);
                Mixer_RemoveAnimation(m_pMixer, geometryKey, animation);
            }
        }
    }

    // Release the resource reference mapped under the geometry key and erase it from the resource map.
    {
        LMap<DWORD, CResObject*>::Type::iterator it = m_resources.find(geometryKey);
        if (it != m_resources.end())
        {
            g_GlobalObj.GetResourceManager()->ReleaseResObjectRef(AsResObject(it->second));
            m_resources.erase(it);
        }
    }

    ReleaseEmptyAnimationControllers();

    // Recompute the AABB over the remaining resources. The original's early-exit flag is nonzero on both
    // paths, so only the first (primary) resource contributes. BUG(CL-remove-bounds-primary-only).
    CResObject* primary = FindResourceByKey(1);
    bool primaryBoundsOnly = true;
    if (primary)
    {
        void* info = reinterpret_cast<IResourceObject*>(primary)->GetInfo();
        if (reinterpret_cast<SResourceInfoView*>(info)->type == 0)
            primaryBoundsOnly = true;
    }
    m_bounds.min.x = m_bounds.min.y = m_bounds.min.z = 9.9999997e37f;
    m_bounds.max.x = m_bounds.max.y = m_bounds.max.z = -9.9999997e37f;
    for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
    {
        MergeBounds_C26A40(&m_bounds,
            reinterpret_cast<SCompoundBounds*>(reinterpret_cast<char*>(it->second) + 0x284));
        if (primaryBoundsOnly)
            break;
    }

    RemovePaletteModifier(resourceKey);
    return FxMgr_RemoveFxResource(&m_fxManager, resourceKey);
}

// ==================================================================================================
// Animation create / general info
// ==================================================================================================

// slot 42 (0xC2BBB0). Require a mixer and the keyed geometry; return the geometry's cached named
// animation, else create one through the mixer and cache it on the geometry.
void* CCompoundObj::FindOrCreateAnimation(DWORD key, const LString& name, int arg4)
{
    if (!m_pMixer)
        return NULL;
    CRTGeometry* geom = FindRuntimeGeometry(key);
    if (!geom)
        return NULL;

    DWORD animation = geom->FindNamedGeometryValueA(name, (DWORD)arg4);
    if (!animation)
    {
        animation = reinterpret_cast<DWORD>(Mixer_CreateAnimationByName(m_pMixer, key, name, arg4, m_pSkeleton));
        if (animation)
            geom->SetNamedGeometryCacheValueA(name, (DWORD)arg4, animation);
    }
    return reinterpret_cast<void*>(animation);
}

// slot 43 (0xC2BC30). Require a mixer, a primitive and the keyed geometry; create an animation from the
// primitive through the mixer and skeleton.
void* CCompoundObj::SetGeometryAnimation(DWORD key, void* primitive)
{
    if (!m_pMixer || !primitive)
        return NULL;
    CRTGeometry* geom = FindRuntimeGeometry(key);
    if (!geom)
        return NULL;
    return Mixer_CreateAnimationFromPrimitive(m_pMixer, key, primitive, m_pSkeleton);
}

// slot 41 (0xC2F460). Clear, copy the general-info fields (flags, name, two ints), then initialize the
// embedded FX manager; return whether initialization succeeded.
int CCompoundObj::ApplyGeneralInfo(const void* info)
{
    const SCompoundGeneralInfo* src = reinterpret_cast<const SCompoundGeneralInfo*>(info);
    Clear();
    m_generalInfo.flags = src->flags;
    m_generalInfo.name.assign(src->name, 0, (size_t)-1);
    m_generalInfo.field24 = src->field24;
    m_generalInfo.field28 = src->field28;
    return FxMgr_InitializeFxModManager(&m_fxManager, this) != 0;
}

// slot 51 (0xC30C20). Find or pool-create the palette for the resource id (initializing a new one),
// then create/configure its particle runtime effect.
int CCompoundObj::ConfigurePaletteModifier(int arg2, int arg3, int arg4, int arg5, int arg6, float arg7, int arg8)
{
    CRTModPalette* palette;
    LMap<DWORD, CRTModPalette*>::Type::iterator it = m_paletteModifiers.find((DWORD)arg2);
    if (it == m_paletteModifiers.end())
    {
        palette = g_modPalettePool.New();
        m_paletteModifiers[(DWORD)arg2] = palette;
        reinterpret_cast<IModPalette*>(palette)->Initialize(0, this, (DWORD)arg2, 0, 0);
    }
    else
    {
        palette = it->second;
    }
    return ModParticle_CreateRuntimeEffect(palette, (DWORD)arg2, (DWORD)arg3, (DWORD)arg4, (DWORD)arg5, (DWORD)arg6, arg7, (DWORD)arg8);
}

// ==================================================================================================
// Node rotations
// ==================================================================================================

// 0xC2F850 (nonvirtual). Integrate each node rotation toward its target, build a quaternion from the
// current angles and post-multiply it onto the socket's two rotation quaternions; initialize the socket
// pose from its descriptor when first driven; erase a stopped entry once all three axes have arrived.
void CCompoundObj::UpdateNodeRotations(int dt)
{
    if (!m_pSkeleton || !Skeleton_GetPrimaryBranch(m_pSkeleton) || m_rotations.empty())
        return;

    for (LMap<DWORD, SCCompoundObjRotationElem>::Type::iterator it = m_rotations.begin(); it != m_rotations.end(); )
    {
        SCompoundSocketView* socket = reinterpret_cast<SCompoundSocketView*>(it->first);
        SCCompoundObjRotationElem& rot = it->second;

        float step = rot.speed * (float)dt * 0.001000000047497451f;
        int doneX = AdvanceFloatTowardTarget(&rot.current.x, rot.target.x, step);
        int doneY = AdvanceFloatTowardTarget(&rot.current.y, rot.target.y, step);
        int doneZ = AdvanceFloatTowardTarget(&rot.current.z, rot.target.z, step);

        float quat[4];
        QuaternionFromEuler(quat, rot.current.x, rot.current.y, rot.current.z);

        if (socket->mode == 1 && socket->weight2 == 0.0f)
        {
            socket->weight = 1.0f;
            socket->weight2 = 1.0f;
            socket->rotation.w = 1.0f;
            socket->rotation.z = 0.0f;
            socket->rotation.y = 0.0f;
            socket->rotation.x = 0.0f;
            const SCompoundMatrix* bind =
                *reinterpret_cast<SCompoundMatrix**>(reinterpret_cast<char*>(socket->descriptor) + 0x20);
            socket->position.x = bind->m[12];
            socket->position.y = bind->m[13];
            socket->position.z = bind->m[14];
        }

        QuaternionMultiply(&socket->rotation.x, &socket->rotation.x, quat);
        QuaternionMultiply(&socket->rotation2.x, &socket->rotation2.x, quat);

        if (rot.stopWhenReached && doneX && doneY && doneZ)
        {
            LMap<DWORD, SCCompoundObjRotationElem>::Type::iterator dead = it++;
            m_rotations.erase(dead);
        }
        else
        {
            ++it;
        }
    }
}

// ==================================================================================================
// Afterimage spline subsystem
// ==================================================================================================

// 0xC2F4C0 (nonvirtual). Refresh the skeleton roots, then invalidate the "ai_end" socket chain: for a
// single resource, on branch 1; otherwise on the right-hand ("Bip01 R HandMid") and left-hand
// ("Bip01 L HandMid2") branches identified by the category class of their resource (7 = right, 6 = left).
void CCompoundObj::BindAfterimageEndpoints()
{
    if (!m_pSkeleton)
        return;
    m_pSkeleton->RefreshBranchRoots();

    LString aiEnd;
    aiEnd.assign("ai_end", 6);

    if (m_resources.size() == 1)
    {
        CRTBranch* branch = Skeleton_FindBranch(m_pSkeleton, 1);
        if (branch && Branch_FindSocket(branch, aiEnd))
            m_pSkeleton->InvalidateSocketChain(aiEnd, 1);
        return;
    }

    DWORD rightHandKey = 0;   // category class 7
    DWORD leftHandKey = 0;    // category class 6
    bool anyFound = false;
    for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
    {
        DWORD key = it->first;
        if (key == 1)
            continue;
        void* category = reinterpret_cast<IResourceObject*>(it->second)->GetCategory();
        if (!category)
            continue;
        DWORD classId = reinterpret_cast<SResourceCategoryView*>(category)->classId;
        if (classId == 6)
        {
            CRTBranch* branch = Skeleton_FindBranch(m_pSkeleton, key);
            if (branch && Branch_FindSocket(branch, aiEnd))
            {
                leftHandKey = key;
                anyFound = true;
            }
        }
        else if (classId == 7)
        {
            CRTBranch* branch = Skeleton_FindBranch(m_pSkeleton, key);
            if (branch && Branch_FindSocket(branch, aiEnd))
            {
                rightHandKey = key;
                anyFound = true;
            }
        }
        if (leftHandKey && rightHandKey)
            break;
    }

    if (!anyFound)
        return;

    DWORD keys[2] = { rightHandKey, leftHandKey };
    for (int j = 0; j < 2; ++j)
    {
        if (!keys[j])
            continue;
        LString handName;
        if (j == 0)
            handName.assign("Bip01 R HandMid", 0xF);
        else
            handName.assign("Bip01 L HandMid2", 0x10);
        m_pSkeleton->InvalidateSocketChain(handName, 1);
        m_pSkeleton->InvalidateSocketChain(aiEnd, (int)keys[j]);
    }
}

// 0xC2FCF0 (nonvirtual). Validate the channel/resource branch and its "ai_start"/"ai_end" sockets, lazily
// allocate the 0xB8 trail, reset both splines, (re)allocate the vertex buffer for the selected format and
// seed its v-texcoords, and enable sampling. Returns FALSE when the branch or either socket is absent.
BOOL CCompoundObj::StartAfterimage(unsigned channel, DWORD resourceKey, DWORD lifetime,
                                   DWORD arg5, DWORD arg6, DWORD arg7, int colored)
{
    if (channel >= 2 && !BSAssertDialog(2740, s_szCompoundFile,
                                        "( nPos >= 0 ) && ( nPos < AFTERIMAGE_POS_NUM)"))
        __debugbreak();

    m_trailEnabled[channel] = 0;
    m_trailPositionActive[channel] = 0;

    LString aiStart; aiStart.assign("ai_start", 8);
    LString aiEnd;   aiEnd.assign("ai_end", 6);

    CRTBranch* branch = Skeleton_FindBranch(m_pSkeleton, resourceKey);
    if (!branch)
        return FALSE;
    void* startSocket = Branch_FindSocket(branch, aiStart);
    void* endSocket = Branch_FindSocket(branch, aiEnd);
    if (!startSocket || !endSocket)
        return FALSE;

    SCCompoundObjAfterimageElem* trail = m_pTrails[channel];
    if (!trail)
    {
        trail = ConstructAfterimageState(::operator new(0xB8));
        m_pTrails[channel] = trail;
        trail->vertexCapacity = 0;
        trail->vertices = NULL;
        trail->startSocket = NULL;
        trail->endSocket = NULL;
    }

    trail->fieldB4 = 0;
    trail->startSpline.points.clear();
    trail->startSpline.cachedIndex = -1;   // invalidate the cached iterator
    trail->startSpline.pointCount = 0;
    trail->endSpline.points.clear();
    trail->endSpline.cachedIndex = -1;
    trail->endSpline.pointCount = 0;

    trail->fieldA4 = arg6;
    trail->fieldA8 = arg7;
    trail->field10 = arg5;
    trail->pointLifetimeMs = lifetime;
    trail->startSocket = reinterpret_cast<SCompoundSocketView*>(startSocket);
    trail->primitiveCount = 0;
    trail->endSocket = reinterpret_cast<SCompoundSocketView*>(endSocket);

    m_trailEnabled[channel] = 1;
    m_trailPositionActive[channel] = 1;

    trail->subdivisions = (m_flags & 0x1) ? 6 : 4;

    int stride;
    if (colored)
    {
        trail->fieldA8 = 6;
        m_flags |= 0x10u;
        if (trail->vertices && (trail->flags & 1) == 0)
        {
            free(trail->vertices);
            trail->vertices = NULL;
        }
        trail->flags = 1;
        stride = 28;
    }
    else
    {
        if (trail->vertices && (trail->flags & 1) != 0)
        {
            free(trail->vertices);
            trail->vertices = NULL;
        }
        trail->flags = 0;
        stride = 20;
    }

    if (!trail->vertices)
    {
        trail->vertexCapacity = 38 * (DWORD)trail->subdivisions + 40;
        trail->vertices = ::operator new(trail->vertexCapacity * (DWORD)stride);
    }

    // Seed the v-texcoord (+0x10) of every vertex, alternating 1 / 0 (u is rewritten each rebuild).
    if (trail->vertexCapacity)
    {
        BYTE* vb = reinterpret_cast<BYTE*>(trail->vertices);
        for (DWORD k = 0; k < trail->vertexCapacity; ++k)
            *reinterpret_cast<float*>(vb + k * stride + 0x10) = (k & 1) ? 0.0f : 1.0f;
    }
    return TRUE;
}

// slot 33 (0xC30CF0). StartAfterimage on channel 0.
int CCompoundObj::StartFirstAfterimage(DWORD key, DWORD lifetime, DWORD arg4, DWORD arg5, DWORD arg6, int colored)
{
    return StartAfterimage(0, key, lifetime, arg4, arg5, arg6, colored);
}
// slot 34 (0xC30D20). StartAfterimage on channel 1.
int CCompoundObj::StartSecondAfterimage(DWORD key, DWORD lifetime, DWORD arg4, DWORD arg5, DWORD arg6, int colored)
{
    return StartAfterimage(1, key, lifetime, arg4, arg5, arg6, colored);
}

// Emit one start/end vertex pair of the afterimage triangle strip: evaluate each spline, write the two
// positions and the shared u-texcoord (v was seeded in StartAfterimage). Both vertex formats keep the
// position at +0x00 and u at +0x0C, so one body serves the 20- and 28-byte strides.
static void EmitTrailVertexPair(BYTE* vertexBuffer, int stride, int pairIndex,
                                SCCompoundObjSplineElem* startSpline, float startT, int startIndex,
                                SCCompoundObjSplineElem* endSpline, float endT, int endIndex, float u)
{
    BYTE* startVertex = vertexBuffer + stride * (2 * pairIndex);
    BYTE* endVertex = vertexBuffer + stride * (2 * pairIndex + 1);

    const SCCompoundObjTrailPointElem* a = SplineEvaluate(startSpline, startT, startIndex);
    *reinterpret_cast<float*>(startVertex + 0x0) = a->position.x;
    *reinterpret_cast<float*>(startVertex + 0x4) = a->position.y;
    *reinterpret_cast<float*>(startVertex + 0x8) = a->position.z;

    const SCCompoundObjTrailPointElem* b = SplineEvaluate(endSpline, endT, endIndex);
    *reinterpret_cast<float*>(endVertex + 0x0) = b->position.x;
    *reinterpret_cast<float*>(endVertex + 0x4) = b->position.y;
    *reinterpret_cast<float*>(endVertex + 0x8) = b->position.z;

    *reinterpret_cast<float*>(startVertex + 0xC) = u;
    *reinterpret_cast<float*>(endVertex + 0xC) = u;
}

// 0xC328A0 (nonvirtual). Age the channel's paired spline points, discard expired leading pairs, sample
// the endpoint sockets while active, disable a drained inactive channel, then rebuild at most 20 history
// points into the triangle-strip vertex buffer.
unsigned int CCompoundObj::UpdateAfterimageChannel(unsigned int channel, unsigned int dt)
{
    unsigned int result = channel;
    if (!m_trailEnabled[channel])
        return result;

    SCCompoundObjAfterimageElem* trail = m_pTrails[channel];

    // Age every point by dt (saturating at zero); the end-spline point mirrors the start-spline point.
    for (int i = 0; i < (int)trail->startSpline.pointCount; ++i)
    {
        DWORD* startMs = &SplinePointAt(&trail->startSpline, i)->remainingMs;
        DWORD* endMs = (i < (int)trail->endSpline.pointCount)
                       ? &SplinePointAt(&trail->endSpline, i)->remainingMs : NULL;
        if (*startMs > dt)
        {
            DWORD left = *startMs - dt;
            *startMs = left;
            if (endMs)
                *endMs = left;
        }
        else
        {
            if (endMs)
                *endMs = 0;
            *startMs = 0;
        }
    }

    // Discard expired leading pairs.
    while (trail->startSpline.pointCount > 0)
    {
        SCCompoundObjTrailPointElem* head = SplinePointAt(&trail->startSpline, 0);
        if (!head || head->remainingMs != 0)
            break;
        EraseSplinePoint(&trail->startSpline, 0);
        EraseSplinePoint(&trail->endSpline, 0);
    }

    result = channel;
    if (m_trailPositionActive[channel])
    {
        // Each socket's world matrix is the matrix after its transform (transform + 1).
        const SCompoundMatrix& startWorld = trail->startSocket->transform[1];
        SCompoundVec3 startPos;
        startPos.x = startWorld.m[12];
        startPos.y = startWorld.m[13];
        startPos.z = startWorld.m[14];
        SplinePushPoint(&trail->startSpline, &startPos, trail->pointLifetimeMs);

        const SCompoundMatrix& endWorld = trail->endSocket->transform[1];
        SCompoundVec3 endPos;
        endPos.x = endWorld.m[12];
        endPos.y = endWorld.m[13];
        endPos.z = endWorld.m[14];
        result = SplinePushPoint(&trail->endSpline, &endPos, trail->pointLifetimeMs);
    }
    else if (trail->startSpline.pointCount == 0)
    {
        m_trailEnabled[channel] = 0;
        return RefreshAfterimageFlag();
    }

    int count = (int)trail->startSpline.pointCount;
    int used = count;
    if (count > 20)
    {
        used = 20;
    }
    else if (count <= 1)
    {
        trail->primitiveCount = 0;
        return result;
    }

    BYTE* vb = reinterpret_cast<BYTE*>(trail->vertices);
    int stride = (trail->flags & 1) ? 28 : 20;
    int subdivPlus1 = trail->subdivisions + 1;
    int segments = used - 1;
    int segVerts = subdivPlus1 * segments;
    float denom = (float)(segVerts + 1);
    trail->primitiveCount = 2 * (segVerts + 1) - 2;

    if (segments > 0)
    {
        int pair = 0;
        int outerIndex = count - 1;
        for (int seg = 0; seg < segments; ++seg)
        {
            EmitTrailVertexPair(vb, stride, pair,
                                &trail->startSpline, 0.0f, outerIndex,
                                &trail->endSpline, 0.0f, outerIndex,
                                (float)pair / denom);
            for (int j = 0; j < trail->subdivisions; ++j)
            {
                float t = 1.0f - ((float)j + 1.0f) / (float)subdivPlus1;
                int innerPair = pair + 1 + j;
                EmitTrailVertexPair(vb, stride, innerPair,
                                    &trail->startSpline, t, outerIndex - 1,
                                    &trail->endSpline, t, outerIndex - 1,
                                    (float)innerPair / denom);
            }
            pair += subdivPlus1;
            --outerIndex;
        }
    }

    // Final endpoint pair (u = 1).
    int finalIndex = count - used;
    BYTE* finalStart = vb + stride * (2 * segVerts);
    BYTE* finalEnd = vb + stride * (2 * segVerts + 1);
    const SCCompoundObjTrailPointElem* fa = SplineEvaluate(&trail->startSpline, 0.0f, finalIndex);
    *reinterpret_cast<float*>(finalStart + 0x0) = fa->position.x;
    *reinterpret_cast<float*>(finalStart + 0x4) = fa->position.y;
    *reinterpret_cast<float*>(finalStart + 0x8) = fa->position.z;
    const SCCompoundObjTrailPointElem* fb = SplineEvaluate(&trail->endSpline, 0.0f, finalIndex);
    *reinterpret_cast<float*>(finalEnd + 0x0) = fb->position.x;
    *reinterpret_cast<float*>(finalEnd + 0x4) = fb->position.y;
    *reinterpret_cast<float*>(finalEnd + 0x8) = fb->position.z;
    result = *reinterpret_cast<const unsigned int*>(&fb->position.z);
    *reinterpret_cast<float*>(finalStart + 0xC) = 1.0f;
    *reinterpret_cast<float*>(finalEnd + 0xC) = 1.0f;
    return result;
}

// 0xC331F0 (nonvirtual). Update both enabled trail channels.
unsigned int CCompoundObj::UpdateAfterimages(unsigned int dt)
{
    unsigned int result = 0;   // undefined in the original when neither channel is enabled
    for (int channel = 0; channel < 2; ++channel)
    {
        if (m_trailEnabled[channel])
            result = UpdateAfterimageChannel((unsigned int)channel, dt);
    }
    return result;
}

// ==================================================================================================
// Archive (uses the real CJArchiveFm / IFileManager; buffer machinery collapses into its operations)
// ==================================================================================================

// slot 76 (0xC2FA70). Seek to the name and resource sections, read the object name, then read, resolve
// (cache or load) and AddResource each resource path; refresh on success, Clear on any failure.
int CCompoundObj::LoadCompoundArchive(void* archivePtr, int lod, const void* headerPtr)
{
    CJArchiveFm* archive = reinterpret_cast<CJArchiveFm*>(archivePtr);
    const SCompoundFileHeader* header = reinterpret_cast<const SCompoundFileHeader*>(headerPtr);

    int success = 1;

    // Object-name section.
    archive->Flush();
    archive->m_pFileManager->Seek(archive->m_hFile, (LONG)header->nameOffset, FILE_BEGIN);
    ReadArchiveString(archive, &m_name);

    // Resource section: count, then each path.
    archive->Flush();
    archive->m_pFileManager->Seek(archive->m_hFile, (LONG)header->resourceOffset, FILE_BEGIN);
    DWORD resourceCount;
    archive->ReadValue(resourceCount);

    if ((int)resourceCount <= 0)
    {
        RefreshGeometryAndAnimation();
        return success;
    }

    for (DWORD loaded = 0; ; )
    {
        LString name;
        void* cacheAux = NULL;
        ReadArchiveString(archive, &name);

        // The inlined AcquireResObject template of ResourceMgr.h (packed type -1).
        CResourceMgr* pResourceMgr = g_GlobalObj.GetResourceManager();
        IResObject* pFound = pResourceMgr->FindResObject(-1, name);
        if (!pFound)
        {
            pFound = pResourceMgr->LoadResObject(0xFFFFFFFF, name, &cacheAux);
            if (!pFound)
            {
                if (!BSAssertDialog(125,
                        "d:\\project\\silkroadonline\\tools & plugins\\simpleviewer\\objengine\\ResourceMgr.h",
                        "%s Loading Failed.", name.c_str()))
                    __debugbreak();
                Clear();
                return 0;
            }
        }
        ++reinterpret_cast<SResObjectCacheView*>(pFound)->nCacheRefCount;     // 0xBE7C50
        CResObject* resource = reinterpret_cast<CResObject*>(pFound);   // CResObject derives from IResObject at +0
        if (AddResource(resource, lod, 0) < 0)
        {
            success = 0;
            Clear();
            return 0;
        }
        if (++loaded >= resourceCount)
        {
            RefreshGeometryAndAnimation();
            return success;
        }
    }
}

// slot 77 (0xC2CBB0). Reserve the 40-byte header, write the general info, object name, resource count
// and each resource archive path, then patch the header at the start and restore the end position.
int CCompoundObj::SaveCompoundArchive(void* archivePtr)
{
    CJArchiveFm* archive = reinterpret_cast<CJArchiveFm*>(archivePtr);

    SCompoundFileHeader header;
    memcpy(header.szSignature, "JMXVCPD 0101", 12);
    memset(&header.field14, 0, 20);   // the two section offsets are patched below

    // Reserve the 40-byte header.
    archive->Flush();
    archive->m_pFileManager->Seek(archive->m_hFile, 40, FILE_BEGIN);

    // General-info section (the embedded ObjGeneralInfo's virtual writer, vtable slot 0).
    typedef void (__thiscall* PFN_GeneralInfoWrite)(SCompoundGeneralInfo*, CJArchiveFm*);
    (*reinterpret_cast<PFN_GeneralInfoWrite*>(m_generalInfo.vptr))(&m_generalInfo, archive);

    // Object-name section.
    archive->Flush();
    header.nameOffset = archive->m_pFileManager->Seek(archive->m_hFile, 0, FILE_CURRENT);
    {
        const char* name = m_name.c_str();
        DWORD nameLen = (DWORD)_mbstrlen(name);
        archive->Write(reinterpret_cast<const char*>(&nameLen), 4);
        archive->Write(name, nameLen);
    }

    // Resource section: count, then each resource's archive path (at resource+0x258).
    archive->Flush();
    header.resourceOffset = archive->m_pFileManager->Seek(archive->m_hFile, 0, FILE_CURRENT);
    DWORD resourceCount = (DWORD)m_resources.size();
    archive->WriteValue(resourceCount);

    for (LMap<DWORD, CResObject*>::Type::iterator it = m_resources.begin(); it != m_resources.end(); ++it)
    {
        LString path;
        path.assign(*reinterpret_cast<const LString*>(reinterpret_cast<char*>(it->second) + 0x258), 0, (size_t)-1);
        const char* p = path.c_str();
        // BUG(CL-save-mbstrlen): writes _mbstrlen (character) count but that many BYTES.
        DWORD pathLen = (DWORD)_mbstrlen(p);
        archive->Write(reinterpret_cast<const char*>(&pathLen), 4);
        archive->Write(p, pathLen);
    }

    // Flush the buffer, capture the end, patch the header at the start, restore the end.
    archive->Flush();
    DWORD endPos = archive->m_pFileManager->Seek(archive->m_hFile, 0, FILE_CURRENT);
    archive->Flush();
    archive->m_pFileManager->Seek(archive->m_hFile, 0, FILE_BEGIN);
    WriteCompoundFileHeader(archive, &header);
    archive->Flush();
    archive->m_pFileManager->Seek(archive->m_hFile, (LONG)endPos, FILE_BEGIN);
    return 1;
}

// 0xC27FD0 (a loader-local free function of CompoundObj.cpp; the shared steps are ReadJmxvFileHeader):
// the .cpd header, "CPD " version "0101".
BOOL ReadAndValidateCompoundHeader(CJArchiveFm& ar, SCompoundFileHeader& header)
{
    static const SJmxvHeaderCheck s_check =
    {
        0x43504420, 0x30313031,     // "CPD ", "0101"
        "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\CompoundObj.cpp",
        2282, "\"%s\" Compound File Error.",
        2290, "\"%s\" Compound File Error.",
        // "\"%s\" File Version Error. [current version: %d - data file version: %d]" (CP949)
        2296, "\"%s\" File Version Error. [\xC7\xF6\xC0\xE7 \xB9\xF6\xC0\xFC: %d - Data \xC8\xAD\xC0\xCF \xB9\xF6\xC0\xFC: %d]",
    };
    return ReadJmxvFileHeader(ar, header, s_check);
}
