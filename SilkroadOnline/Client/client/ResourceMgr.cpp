#include "ResourceMgr.h"
#include "ObjGeneralInfo.h"          // 0xBD48E0 ObjGeneralInfo::~ObjGeneralInfo is a ported class - real symbol

#include "EngineCommon/MemPool.h"    // CMemPool<tag,T,count,flag> : the engine's typed object pool

#include <new>
#include <stdlib.h>
#include <windows.h>

// ---------------------------------------------------------------------------------------------------------
// Memory pools (EngineCommon CMemPool template)
// ---------------------------------------------------------------------------------------------------------
// The six primitive caches and the dungeon cache are global CMemPool objects (the engine's typed object
// pool: Alloc + placement-new on New(), CheckFree + destruct + PushFree on Delete()). Each pool's element
// class is NOT ported in this wave, so the classes are forward-declared and the pools are declared with
// their real CMemPool<tag,T,count,flag> type; the pool globals are defined with their element wave. The
// tag is the pool's 8-char type name as a qword ("S00064" .. "S00069" for the primitives, "S00076" for the
// dungeon). These typed globals replace the opaque dword_* pool receivers the prior pass used.
class CPrimMtrlSet;
class CPrimMesh;
class CPrimBranch;
class CPrimAnimation;
class CPrimTexture;
class CPrimSound;
class CDungeonObj;

typedef CMemPool<0x5330303036340000ui64, CPrimMtrlSet,   1000, 1> CPrimMtrlSetPool;    // "S00064"
typedef CMemPool<0x5330303036350000ui64, CPrimMesh,      1000, 1> CPrimMeshPool;       // "S00065"
typedef CMemPool<0x5330303036360000ui64, CPrimBranch,    1000, 1> CPrimBranchPool;     // "S00066"
typedef CMemPool<0x5330303036370000ui64, CPrimAnimation, 1000, 1> CPrimAnimationPool;  // "S00067"
typedef CMemPool<0x5330303036380000ui64, CPrimTexture,   1000, 1> CPrimTexturePool;    // "S00068"
typedef CMemPool<0x5330303036390000ui64, CPrimSound,     1000, 1> CPrimSoundPool;      // "S00069"
typedef CMemPool<0x5330303037360000ui64, CDungeonObj,    1,    1> CDungeonObjPool;      // "S00076"

extern CPrimMtrlSetPool   g_poolPrimMtrlSet;    // 0x11135D8
extern CPrimMeshPool      g_poolPrimMesh;       // 0x1113630
extern CPrimBranchPool    g_poolPrimBranch;     // 0x1113688
extern CPrimAnimationPool g_poolPrimAnimation;  // 0x11136E0
extern CPrimTexturePool   g_poolPrimTexture;    // 0x1113738
extern CPrimSoundPool     g_poolPrimSound;      // 0x1113790
extern CDungeonObjPool    g_poolDungeonObj;     // 0x11139F8

// pool.New() (Alloc + placement-construct the element) and pool.Delete(p) (CheckFree + destruct + PushFree)
// cannot be emitted here: their template bodies need the COMPLETE element type, and every element class is
// still unported. Until the elements port, each pool's compiled member is reached as an unresolved extern
// (receiver = the pool global); client_lib is a .lib with no exe link, so these stay unresolved for now.
// When a CPrim*/CDungeonObj ports, its call below collapses to g_pool<X>.New() / g_pool<X>.Delete(p).
extern "C" {
extern void* (__thiscall* AllocPrimMtrlSet)(CPrimMtrlSetPool* pPool);       // 0xBE8AB0 == g_poolPrimMtrlSet.New()
extern void* (__thiscall* AllocPrimMesh)(CPrimMeshPool* pPool);            // 0xBE8B20 == g_poolPrimMesh.New()
extern void* (__thiscall* AllocPrimBranch)(CPrimBranchPool* pPool);        // 0xBE8B90 == g_poolPrimBranch.New()
extern void* (__thiscall* AllocPrimAnimation)(CPrimAnimationPool* pPool);  // 0xBE8C00 == g_poolPrimAnimation.New()
extern void* (__thiscall* AllocPrimTexture)(CPrimTexturePool* pPool);      // 0xBE8C70 == g_poolPrimTexture.New()
extern void* (__thiscall* AllocPrimSound)(CPrimSoundPool* pPool);          // 0xBE8CE0 == g_poolPrimSound.New()
extern void  (__thiscall* FreeDungeonObj)(CDungeonObjPool* pPool, CDungeonObj* pObj);  // 0xBEA0E0 == g_poolDungeonObj.Delete(p)
}

// ---------------------------------------------------------------------------------------------------------
// Deferred boundaries. These are the callees CResourceMgr reaches that belong to other classes / the
// library and are not ported in this wave (batch G4). Each is declared with the calling convention and the
// receiver its call site proves; the bodies arrive with their owners later. client_lib is compiled to a
// .lib with no exe link, so these stay unresolved for now. Identifiers are the coverage-index names where
// one exists; a '?' owner is noted inline. VC8 forbids __thiscall on a free function, so each deferred
// thiscall callee is kept as a function pointer of the exact __thiscall type (the first parameter is the
// ECX receiver).
// ---------------------------------------------------------------------------------------------------------
extern "C" {
// mapped (docs/address-map.tsv): CPoolAlloc::Deallocate, BSAssertDialog, and the narrow-string assign.
int  __cdecl    sub_402AE0(void* pBlock, unsigned nCapacityPlusOne);                 // 0x402AE0 CPoolAlloc::Deallocate
int  __cdecl    sub_49E490(int nLine, const char* pszFile, const char* pszFormat, ...); // 0x49E490 BSAssertDialog

// resource release dispatchers (free; take the mapped resource / primitive pointer).
int  __cdecl    DestroyResourceByType(int pMapped);         // 0xBEA480 primitive-cache release dispatcher
int  __cdecl    DestroyResourceByVirtualType(int pMapped);  // 0xBEA510 resource-cache release dispatcher
int  __cdecl    DestroyResourceByKind(int pCompound);       // 0xBEA580 compound release dispatcher

// stdcall acquisition cores.
int  __stdcall  LoadResourceFind(int nPackedType, int nKey, int nContext, void* ppOut);  // 0xBEC690 AcquireCompoundObject core
int  __stdcall  LoadResourceAcquireB(int nPackedType, int nKey, int nOption, void* ppOut); // 0xBEDBA0 AcquireResourceObject core
int  __stdcall  LoadDungeonFile(int nPackedType, int nKey, int nContext);                // 0xBEBEE0 free, named

// the acquisition / release adapters (receiver in ECX; coverage owner '?').
extern int  (__thiscall* ReleaseResourceRef)(void* ppManagerLocal, int nResource);    // 0xBEBBD0 ReleaseResourceObject impl
extern int  (__thiscall* ReleaseResourceEntry)(void* ppManagerLocal, int nPrimitive); // 0xBEBB20 ReleasePrimitive impl

// compound object factories (receiver = the compound pool global; take the packed type).
extern int  (__thiscall* CreateResourceObjectA)(void* pPool, int nPackedType, int nSpurious);  // 0xBE8E90 character
extern int  (__thiscall* CreateResourceObjectB)(void* pPool, int nPackedType, int nSpurious);  // 0xBE8F00 building
extern int  (__thiscall* CreateResourceObjectC)(void* pPool, int nPackedType, int nSpurious);  // 0xBE8F70 simple

// foreign payload constructors / buffer initialisers / destructors.
extern void* (__thiscall* CDxSound_ctor)(void* pMem);       // 0xBF7AC0 CDxSound ctor (index labels 0xBF7AC0 generically)
extern void* (__thiscall* CFrustum_ctor)(void* pMem);       // 0xBC0750 CFrustum::CFrustum
extern void* (__thiscall* CVBDynamic_ctor)(void* pMem);     // 0xC02650 CVBDynamic::CVBDynamic
extern void* (__thiscall* CVBStatic_ctor)(void* pMem);      // 0xC02710 CVBStatic::CVBStatic
extern void* (__thiscall* CIBDynamicW_ctor)(void* pMem);    // 0xC1C880 CIBDynamicW::CIBDynamicW
extern void* (__thiscall* CIBStaticW_ctor)(void* pMem);     // 0xC1C510 CIBStaticW::CIBStaticW
extern int   (__thiscall* CIBDynamicW_InitializeBuffer)(void* pWrapper, int nCountOption, int pDevice);  // 0xC1C3F0
extern int   (__thiscall* CIBStaticW_InitializeBuffer)(void* pWrapper, int nCountOption, int pDevice);   // 0xC1C420
extern void  (__thiscall* CIBDynamicW_dtor)(void* pWrapper);  // 0xC1C8C0 CIBDynamicW::~CIBDynamicW
extern void  (__thiscall* CIBStaticW_dtor)(void* pWrapper);   // 0xC1C550 CIBStaticW::~CIBStaticW
// 0xBD48E0 ObjGeneralInfo::~ObjGeneralInfo is a ported class: called directly via its real symbol below
// (see ObjGeneralInfo.h), so no deferred thunk is declared for it.

// CGlobalObj accessors (device / file manager root) and animation helpers (coverage owner '?').
extern int   (__thiscall* GetMemberAtOffset488)(void* pRoot);  // 0xBC0FB0 device getter
extern int   (__thiscall* GetMemberAtOffset28)(void* pRoot);   // 0xBC1020 global manager getter (returns BCF590 receiver)
extern void  (__thiscall* ReturnThis)(void* pLocalContext);    // 0xBC49B0 lib:crt - initialise the local context byte
extern int   (__thiscall* LoadResourceAcquireA)(void* pManager, int nKind, int nKey, void* pLocalContext, void* ppOut);  // 0xBCF590
extern void  (__thiscall* IsResourceReady)(void* pAnimation);  // 0xC02050 initialise the animation (owner '?')

// narrow-string assign used to copy an ObjGeneralInfo name (library).
extern void  (__thiscall* StringAssignSubstring)(void* pDest, void* pSrc, int a2, int a3);  // 0x425BF0 lib:stl

// compound pool receivers (char / building / simple) and the CGlobalObj root (data boundaries). The
// compound factories above are not plain New()s, so their pools stay opaque receiver globals here.
int dword_11138F0, dword_1113948, dword_11139A0;    // compound pools (char / building / simple)
unsigned char unk_1112FB0;                          // CGlobalObj root (device / file manager)
void* g_pObjGeneralInfoVftable;                     // ObjGeneralInfo vftable boundary (0xE0B430)
}

// Call the N-th (byte-offset) virtual of a raw object: slot at *(*(void**)p + off).
template <class Fn> static Fn VSlot(void* p, unsigned off)
{
    return reinterpret_cast<Fn>(*reinterpret_cast<void**>(*reinterpret_cast<char**>(p) + off));
}

// ---------------------------------------------------------------------------------------------------------
// Lifetime
// ---------------------------------------------------------------------------------------------------------

// 0xBED5A0: base ctor then the eight pooled std::map members self-construct empty (each builds its own
// self-linked, nil-marked sentinel with count 0 - exactly what the original's inlined tree constructors
// did). The derived vptr store is supplied by the compiler.
CResourceMgr::CResourceMgr()
{
}

// 0xBEB9E0 Clear: release every cached resource pointer (node +0x28) through the resource dispatcher, then
// every primitive through the primitive dispatcher, then empty every cache, keeping the map sentinels. The
// original walks the resource cache first (without clearing it), then releases and clears each primitive
// cache, then clears the resource cache; the visible effect is identical. Returns NULL (the original
// returned the resource sentinel, which no repo caller consumes).
void* CResourceMgr::Clear()
{
    for (ResourceCache::iterator it = m_resCache.begin(); it != m_resCache.end(); ++it)
        DestroyResourceByVirtualType(reinterpret_cast<int>(it->second));

    for (int i = 0; i < 7; ++i)
    {
        for (ResourceCache::iterator it = m_primCache[i].begin(); it != m_primCache[i].end(); ++it)
            DestroyResourceByType(reinterpret_cast<int>(it->second));
        m_primCache[i].clear();
    }

    m_resCache.clear();
    return 0;
}

// 0xBED0F0 (scalar deleting thunk 0xBED640, compiler-emitted): release and empty the caches, then the eight
// pooled std::map members free their own node storage and sentinels in the implicit member destructors.
CResourceMgr::~CResourceMgr()
{
    Clear();
}

// ---------------------------------------------------------------------------------------------------------
// Manager helpers (non-virtual)
// ---------------------------------------------------------------------------------------------------------

// 0xBE7C90: the dungeon cache is disabled, so the lookup always misses.
int __stdcall FindDungeonCacheDisabled(int /*nPackedType*/, int /*nKey*/)
{
    return 0;
}

// 0xBE91D0: construct a primitive of signed-16 kind 0..5 from its global pool; any other kind is NULL. Each
// case is the pool's New() (Alloc + construct), reached through its deferred thunk until the element ports.
void* __stdcall CreatePrimitiveByKind(short nKind)
{
    switch ( nKind )
    {
        case 0:  return AllocPrimMtrlSet(&g_poolPrimMtrlSet);
        case 1:  return AllocPrimMesh(&g_poolPrimMesh);
        case 2:  return AllocPrimBranch(&g_poolPrimBranch);
        case 3:  return AllocPrimAnimation(&g_poolPrimAnimation);
        case 4:  return AllocPrimTexture(&g_poolPrimTexture);
        case 5:  return AllocPrimSound(&g_poolPrimSound);
        default: return 0;
    }
}

// 0xBE92B0: route a packed type to the compound pool factories. High word 2 or 3 selects the switch; the
// low word picks character (0), building (2) or simple (the rest). For high word 3 an out-of-range low
// word returns that signed low word, not zero (the movsx result is left in eax). nSpurious is unused.
int __cdecl CreateCompoundByPackedType(int nPackedType, int nSpurious)
{
    int result = 0;
    unsigned short wHigh = static_cast<unsigned short>(static_cast<unsigned int>(nPackedType) >> 16);
    short wLow = static_cast<short>(nPackedType);
    if ( wHigh == 2 )
    {
        if ( wLow < 0 || wLow > 6 )
            return 0;
        switch ( wLow )
        {
            case 0:  result = CreateResourceObjectA(&dword_11138F0, nPackedType, nSpurious); break;
            case 2:  result = CreateResourceObjectB(&dword_1113948, nPackedType, nSpurious); break;
            default: result = CreateResourceObjectC(&dword_11139A0, nPackedType, nSpurious); break;  // 1, 3, 4, 5, 6
        }
    }
    else if ( wHigh == 3 )
    {
        if ( wLow < 0 || wLow > 3 )
            return wLow;
        switch ( wLow )
        {
            case 0:  result = CreateResourceObjectA(&dword_11138F0, nPackedType, nSpurious); break;
            case 2:  result = CreateResourceObjectB(&dword_1113948, nPackedType, nSpurious); break;
            default: result = CreateResourceObjectC(&dword_11139A0, nPackedType, nSpurious); break;  // 1, 3
        }
    }
    return result;
}

// 0xBEC720: disabled-cache miss then the dungeon loader; a load failure asserts unless the low type word
// is 5, and the output is always zeroed on failure.
int __stdcall AcquireDungeonByType(int nPackedType, int nKey, int nContext, void** ppOut)
{
    void* pResult = reinterpret_cast<void*>(FindDungeonCacheDisabled(nPackedType, nKey));
    if ( pResult || (pResult = reinterpret_cast<void*>(LoadDungeonFile(nPackedType, nKey, nContext))) != 0 )
    {
        *ppOut = pResult;
        return 1;
    }
    if ( static_cast<unsigned short>(nPackedType) == 5 )
    {
        *ppOut = 0;
        return 0;
    }
    const char* pszName;
    if ( *reinterpret_cast<unsigned*>(nKey + 24) < 0x10u )
        pszName = reinterpret_cast<const char*>(nKey + 4);
    else
        pszName = *reinterpret_cast<const char**>(nKey + 4);
    if ( !static_cast<unsigned char>(sub_49E490(
             125,
             "d:\\project\\silkroadonline\\tools & plugins\\simpleviewer\\objengine\\ResourceMgr.h",
             "%s Loading Failed.",
             pszName)) )
        __debugbreak();
    *ppOut = 0;
    return 0;
}

// ---------------------------------------------------------------------------------------------------------
// vtable slot 0: create a compound object from a resource object.
// ---------------------------------------------------------------------------------------------------------

// 0xBEC340: build an ObjGeneralInfo on the stack (from the resource's +8 virtual when a resource is given,
// else a default type 0x30003), allocate the compound through the factory, initialise it (+0xA4), and for a
// resource attach it (+0x10C) / update (+0x6C). The ObjGeneralInfo temp is foreign (its real type is ported
// with its owner); only the stack layout is reproduced here.
// BUG(CL-0969): on the +0xA4 initialisation failure the created compound leaks - only the temporary string
// is freed and 0 is returned (00BEC416..00BEC436). The later +0x10C failure releases correctly.
void* CResourceMgr::CreateCompoundFromResource(void* pResource, int nOption)
{
    // The stack temporary is an ObjGeneralInfo. The original inlines its constructor (no call to the real
    // ctor at 0xBD47C0), so the raw storage is kept and aliased through a typed pointer: the field stores
    // below are the inlined ctor, in the original's store order. g_pObjGeneralInfoVftable is the vftable
    // boundary global the original stores verbatim (the ObjGeneralInfo vftable at 0xE0B430).
    unsigned char ogStorage[sizeof(ObjGeneralInfo)];
    ObjGeneralInfo* og = reinterpret_cast<ObjGeneralInfo*>(ogStorage);
    *reinterpret_cast<void**>(og) = &g_pObjGeneralInfoVftable;
    og->name.capacity    = 15;      // empty small-string: capacity 15
    og->name.size        = 0;       // size 0
    og->name.inlineBuf[0] = 0;      // inline string first byte
    og->packedType       = 0x2FFFF; // 196607 (overwritten below)
    og->fieldA           = -1;
    og->fieldB           = -1;

    int nType;
    if ( pResource )
    {
        int* pInfo = reinterpret_cast<int*>(VSlot<void* (__thiscall*)(void*)>(pResource, 8)(pResource));
        og->packedType = pInfo[1];
        StringAssignSubstring(&og->name, pInfo + 2, 0, -1);
        og->fieldA = pInfo[9];
        og->fieldB = pInfo[10];
        nType = *reinterpret_cast<unsigned short*>(reinterpret_cast<char*>(pResource) + 0x10) | 0x30000;
    }
    else
    {
        nType = 196611;     // 0x30003
    }
    og->packedType = nType;

    void* pCompound = reinterpret_cast<void*>(CreateCompoundByPackedType(nType, 0));
    if ( VSlot<int (__thiscall*)(void*, void*)>(pCompound, 0xA4)(pCompound, og) )
    {
        if ( pResource )
        {
            if ( !VSlot<int (__thiscall*)(void*, void*, int, int)>(pCompound, 0x10C)(pCompound, pResource, nOption, 0) )
            {
                DestroyResourceByKind(reinterpret_cast<int>(pCompound));
                og->~ObjGeneralInfo();      // 0xBD48E0 - real ported destructor (direct call)
                return 0;
            }
            VSlot<void (__thiscall*)(void*)>(pCompound, 0x6C)(pCompound);
        }
        if ( og->name.capacity >= 0x10u )   // inlined destructor tail: free a heap-allocated name
            sub_402AE0(og->name.heapPtr, og->name.capacity + 1);
        return pCompound;
    }
    if ( og->name.capacity >= 0x10u )       // inlined destructor tail: free a heap-allocated name
        sub_402AE0(og->name.heapPtr, og->name.capacity + 1);
    return 0;
}

// ---------------------------------------------------------------------------------------------------------
// vtable slots 1..23 (the receiver is ignored in most; kept as thiscall members as the vtable has them).
// ---------------------------------------------------------------------------------------------------------

// 1  0xBEA830: release a dungeon object back to its pool (CDungeonObj pool Delete).
int CResourceMgr::DestroyDungeonObject(void* pDungeon)
{
    FreeDungeonObj(&g_poolDungeonObj, static_cast<CDungeonObj*>(pDungeon));
    return 0;
}

// 2  0xBEC7B0: pass the address of a manager-pointer local as the receiver to the release adapter.
int CResourceMgr::ReleaseResourceObject(void* pResource)
{
    void* pLocalMgr = this;
    return ReleaseResourceRef(&pLocalMgr, reinterpret_cast<int>(pResource));
}

// 3  0xBEC820
int CResourceMgr::AcquireDungeonObject(void* pszKey, int nContext, void** ppOut)
{
    void* pLocal = 0;
    int result = AcquireDungeonByType(327679, reinterpret_cast<int>(pszKey), nContext, &pLocal);
    *ppOut = pLocal;
    return result;
}

// 4  0xBEDC40
int CResourceMgr::AcquireResourceObject(void* pszKey, int nOption, void** ppOut)
{
    void* pLocal = 0;
    int result = LoadResourceAcquireB(196607, reinterpret_cast<int>(pszKey), nOption, &pLocal);
    *ppOut = pLocal;
    return result;
}

// 5  0xBEC7F0
int CResourceMgr::AcquireCompoundObject(void* pszKey, int nContext, void** ppOut)
{
    void* pLocal = 0;
    int result = LoadResourceFind(0x3FFFF, reinterpret_cast<int>(pszKey), nContext, &pLocal);
    *ppOut = pLocal;
    return result;
}

// 6  0xBEDC70: acquire animation kind 3 through the global manager, optionally initialise it.
void* CResourceMgr::AcquireAnimation(void* pszKey, int bInitialize)
{
    char localContext;
    ReturnThis(&localContext);
    void* pOut = 0;
    void* pManager = reinterpret_cast<void*>(GetMemberAtOffset28(&unk_1112FB0));
    if ( !LoadResourceAcquireA(pManager, 3, reinterpret_cast<int>(pszKey), &localContext, &pOut) )
        return 0;
    if ( !pOut )
        return 0;
    if ( bInitialize )
        IsResourceReady(pOut);
    return pOut;
}

// 7  0xBEC7D0
int CResourceMgr::ReleasePrimitive(void* pPrim)
{
    void* pLocalMgr = this;
    return ReleaseResourceEntry(&pLocalMgr, reinterpret_cast<int>(pPrim));
}

// 8  0xBE9330
void* CResourceMgr::CreateCompoundByType(int nPackedType)
{
    return reinterpret_cast<void*>(CreateCompoundByPackedType(nPackedType, 0));
}

// 9  0xBE9340: the sound primitive's secondary interface (payload + 0x38).
void* CResourceMgr::CreateSoundInterface()
{
    void* p = CreatePrimitiveByKind(5);
    if ( p )
        return reinterpret_cast<char*>(p) + 0x38;
    return 0;
}

// 10 0xBEA610: adjust a sound interface back to its primitive base (-0x38) and release it.
int CResourceMgr::DestroySoundInterface(void* pInterface)
{
    if ( pInterface )
        return DestroyResourceByType(reinterpret_cast<int>(pInterface) - 56);
    return DestroyResourceByType(0);
}

// 11 0xBE7CC0
void* CResourceMgr::CreateDxSound()
{
    void* p = ::operator new(0xE8u);
    if ( p )
        return CDxSound_ctor(p);
    return 0;
}

// 12 0xBE7D30: non-null tail-calls the payload's deleting destructor; the null path leaves eax untouched in
// the original (reproduced here as 0).
int CResourceMgr::DestroyDxSound(void* pDxSound)
{
    if ( pDxSound )
        return VSlot<int (__thiscall*)(void*, int)>(pDxSound, 0)(pDxSound, 1);
    return 0;
}

// 13 0xBE7D50
void* CResourceMgr::CreateFrustum()
{
    void* p = ::operator new(0xCCu);
    if ( p )
        return CFrustum_ctor(p);
    return 0;
}

// 14 0xBE7DC0
int CResourceMgr::DestroyFrustum(void* pFrustum)
{
    if ( pFrustum )
        return VSlot<int (__thiscall*)(void*, int)>(pFrustum, 0)(pFrustum, 1);
    return 0;
}

// 15 0xBE7DE0: allocate a CVBDynamic, get the device, let its +8 virtual build; return the IVBDynamic at
// payload + 0x18 on success.
// BUG(CL-0970): a failed initialisation returns 0 without destroying the allocated object; a null
// allocation is still used as the receiver.
void* CResourceMgr::CreateDynamicVertexBuffer(int nDesc, int nCountOption, int nFormat)
{
    void* pMem = ::operator new(0x40u);
    int* pObj = 0;
    if ( pMem )
        pObj = reinterpret_cast<int*>(CVBDynamic_ctor(pMem));
    int pDevice = GetMemberAtOffset488(&unk_1112FB0);
    int r = VSlot<int (__thiscall*)(int*, int*, int, int*, int)>(pObj, 8)(pObj, &nDesc, nCountOption, &nFormat, pDevice);
    if ( r )
        return pObj + 6;
    return 0;
}

// 16 0xBE7F40: destroy a dynamic vertex buffer secondary interface (adjust back 0x18; guard the 0 / 0x18
// sentinel values).
int CResourceMgr::DestroyDynamicVertexBuffer(void* pInterface)
{
    int result = reinterpret_cast<int>(pInterface);
    if ( pInterface && result != 24 )
    {
        void* pBase = reinterpret_cast<char*>(pInterface) - 0x18;
        return VSlot<int (__thiscall*)(void*, int)>(pBase, 0)(pBase, 1);
    }
    return result;
}

// 17 0xBE7E90
void* CResourceMgr::CreateStaticVertexBuffer(int nDesc, int nCountOption, int nFormat)
{
    void* pMem = ::operator new(0x40u);
    int* pObj = 0;
    if ( pMem )
        pObj = reinterpret_cast<int*>(CVBStatic_ctor(pMem));
    int pDevice = GetMemberAtOffset488(&unk_1112FB0);
    int r = VSlot<int (__thiscall*)(int*, int*, int, int*, int)>(pObj, 8)(pObj, &nDesc, nCountOption, &nFormat, pDevice);
    if ( r )
        return pObj + 6;
    return 0;
}

// 18 0xBE7F60
int CResourceMgr::DestroyStaticVertexBuffer(void* pInterface)
{
    int result = reinterpret_cast<int>(pInterface);
    if ( pInterface && result != 24 )
    {
        void* pBase = reinterpret_cast<char*>(pInterface) - 0x18;
        return VSlot<int (__thiscall*)(void*, int)>(pBase, 0)(pBase, 1);
    }
    return result;
}

// 19 0xBE7F80: allocate a CIBDynamicW wrapper, get the device, initialise; return the wrapper or 0.
// BUG(CL-0971): a failed initialisation returns 0 without destroying the allocated wrapper; a null
// allocation is still used as the receiver.
void* CResourceMgr::CreateDynamicIndexBuffer(int nCountOption)
{
    void* pMem = ::operator new(0x30u);
    void* pObj = 0;
    if ( pMem )
        pObj = CIBDynamicW_ctor(pMem);
    int pDevice = GetMemberAtOffset488(&unk_1112FB0);
    return CIBDynamicW_InitializeBuffer(pObj, nCountOption, pDevice) != 0 ? pObj : 0;
}

// 20 0xBE8720
int CResourceMgr::DestroyDynamicIndexBuffer(void* pWrapper)
{
    if ( pWrapper )
    {
        CIBDynamicW_dtor(pWrapper);
        free(pWrapper);
    }
    return 0;
}

// 21 0xBE8020
void* CResourceMgr::CreateStaticIndexBuffer(int nCountOption)
{
    void* pMem = ::operator new(0x34u);
    void* pObj = 0;
    if ( pMem )
        pObj = CIBStaticW_ctor(pMem);
    int pDevice = GetMemberAtOffset488(&unk_1112FB0);
    return CIBStaticW_InitializeBuffer(pObj, nCountOption, pDevice) != 0 ? pObj : 0;
}

// 22 0xBE8740
int CResourceMgr::DestroyStaticIndexBuffer(void* pWrapper)
{
    if ( pWrapper )
    {
        CIBStaticW_dtor(pWrapper);
        free(pWrapper);
    }
    return 0;
}

// 23 0xBEA640
int CResourceMgr::DestroyCompoundObject(void* pCompound)
{
    return DestroyResourceByKind(reinterpret_cast<int>(pCompound));
}
