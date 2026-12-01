#include "ResourceMgr.h"
#include "ObjGeneralInfo.h"      // 0xBD48E0 ObjGeneralInfo::~ObjGeneralInfo is a ported class - real symbol

#include <new>
#include <stdlib.h>
#include <windows.h>

// ---------------------------------------------------------------------------------------------------------
// Deferred boundaries. These are the callees CResourceMgr reaches that belong to other classes / the
// library and are not ported in this wave (batch G4). Each is declared with the calling convention and the
// receiver its call site proves; the bodies arrive with their owners later. client_lib is compiled to a
// .lib with no exe link, so these stay unresolved for now. Addresses are the originals.
// ---------------------------------------------------------------------------------------------------------
// VC8 forbids __thiscall on a free function, so each deferred thiscall callee is kept as a function
// pointer of the exact __thiscall type (the first parameter is the ECX receiver). They are unresolved
// extern pointers; client_lib is a .lib with no exe link, so they resolve when their owners are ported.
extern "C" {
// mapped (docs/address-map.tsv): CPoolAlloc::Deallocate, BSAssertDialog, and the CRT invalid-parameter stub.
int  __cdecl    sub_402AE0(void* pBlock, unsigned nCapacityPlusOne);                 // CPoolAlloc::Deallocate
int  __cdecl    sub_49E490(int nLine, const char* pszFile, const char* pszFormat, ...); // BSAssertDialog
void __cdecl    _invalid_parameter_noinfo(void);

// release dispatchers (BEA480/BEA510/BEA580) and the stdcall acquisition cores.
int  __cdecl    sub_BEA480(int nMappedPointer);     // primitive release dispatcher
int  __cdecl    sub_BEA510(int nMappedPointer);     // resource release dispatcher
int  __cdecl    sub_BEA580(int nCompound);          // compound release dispatcher
int  __stdcall  sub_BEC690(int nPackedType, int nKey, int nContext, void* ppOut);  // AcquireCompoundObject core
int  __stdcall  sub_BEDBA0(int nPackedType, int nKey, int nOption, void* ppOut);   // AcquireResourceObject core
int  __stdcall  LoadDungeonFile(int nPackedType, int nKey, int nContext);          // 0xBEBEE0 free, named

// the acquisition / release adapters (receiver in ECX).
extern int  (__thiscall* sub_BEBBD0)(void* ppManagerLocal, int nResource);   // ReleaseResourceObject impl
extern int  (__thiscall* sub_BEBB20)(void* ppManagerLocal, int nPrimitive);  // ReleasePrimitive impl
// 0xBEA0E0 CMemPool<0x5330303037360000,CDungeonObj,1,1>::ReleaseConstructed (templated pool).
extern int  (__thiscall* CMemPool_CDungeonObj_ReleaseConstructed)(void* pPool, void* pDungeon);

// primitive pool factories: each is CMemPool<qwTag,CPrim<kind>,1000,1>::AllocateConstructed (templated
// pool - Alloc then placement-construct the primitive out of the global pool; receiver in ECX).
extern void* (__thiscall* CMemPool_CPrimMtrlSet_AllocateConstructed)(void* pPool);   // 0xBE8AB0 CMemPool<0x5330303036340000,CPrimMtrlSet,1000,1>
extern void* (__thiscall* CMemPool_CPrimMesh_AllocateConstructed)(void* pPool);      // 0xBE8B20 CMemPool<0x5330303036350000,CPrimMesh,1000,1>
extern void* (__thiscall* CMemPool_CPrimBranch_AllocateConstructed)(void* pPool);    // 0xBE8B90 CMemPool<0x5330303036360000,CPrimBranch,1000,1>
extern void* (__thiscall* CMemPool_CPrimAnimation_AllocateConstructed)(void* pPool); // 0xBE8C00 CMemPool<0x5330303036370000,CPrimAnimation,1000,1>
extern void* (__thiscall* CMemPool_CPrimTexture_AllocateConstructed)(void* pPool);   // 0xBE8C70 CMemPool<0x5330303036380000,CPrimTexture,1000,1>
extern void* (__thiscall* CMemPool_CPrimSound_AllocateConstructed)(void* pPool);     // 0xBE8CE0 CMemPool<0x5330303036390000,CPrimSound,1000,1>
extern int   (__thiscall* sub_BE8E90)(void* pPool, int a1, int a2);   // CCompChar factory
extern int   (__thiscall* sub_BE8F00)(void* pPool, int a1, int a2);   // CCompBldg factory
extern int   (__thiscall* sub_BE8F70)(void* pPool, int a1, int a2);   // CCompSimple factory

// foreign payload constructors / buffer initialisers / destructors.
extern void* (__thiscall* sub_BF7AC0)(void* pMem);      // CDxSound ctor
extern void* (__thiscall* sub_BC0750)(void* pMem);      // CFrustum ctor
extern void* (__thiscall* sub_C02650)(void* pMem);      // CVBDynamic ctor
extern void* (__thiscall* sub_C02710)(void* pMem);      // CVBStatic ctor
extern void* (__thiscall* CIBDynamicW_ctor)(void* pMem);  // 0xC1C880 CIBDynamicW::CIBDynamicW
extern void* (__thiscall* sub_C1C510)(void* pMem);      // CIBStaticW ctor
extern int   (__thiscall* CIBDynamicW_InitializeBuffer)(void* pWrapper, int nCountOption, int pDevice);  // 0xC1C3F0 CIBDynamicW::InitializeBuffer
extern int   (__thiscall* CIBStaticW_InitializeBuffer)(void* pWrapper, int nCountOption, int pDevice);   // 0xC1C420 CIBStaticW::InitializeBuffer
extern void  (__thiscall* sub_C1C8C0)(void* pWrapper);  // CIBDynamicW dtor
extern void  (__thiscall* sub_C1C550)(void* pWrapper);  // CIBStaticW dtor
// 0xBD48E0 ObjGeneralInfo::~ObjGeneralInfo is a ported class: called directly via its real symbol below
// (see ObjGeneralInfo.h), so no deferred thunk is declared for it.

// CGlobalObj accessors (device / file manager root) and animation helpers.
extern int   (__thiscall* sub_BC0FB0)(void* pRoot);     // device getter
extern int   (__thiscall* sub_BC1020)(void* pRoot);     // global manager getter (returns BCF590 receiver)
extern void  (__thiscall* sub_BC49B0)(void* pLocalContext);  // initialise the local context byte
extern int   (__thiscall* sub_BCF590)(void* pManager, int nKind, int nKey, void* pLocalContext, void* ppOut);
extern void  (__thiscall* sub_C02050)(void* pAnimation);     // initialise the animation

// narrow-string assign used to copy an ObjGeneralInfo name (library).
extern void  (__thiscall* sub_425BF0)(void* pDest, void* pSrc, int a2, int a3);

// Resource/primitive tree lifetime & traversal (the client's pooled VC8 std::map/set implementation).
// Transform A (remodel the two trees as real std::map/std::set so these thunks re-emit from the STL) is
// DECLINED here: the tree node layout IS std::map<std::string,void*> (SResTreeNode, 0x30 bytes), but Clear()
// walks the trees with the original's hand-inlined checked-iterator loop whose pointer aliasing cannot be
// re-expressed as std:: iteration without changing codegen. Matches the CEEGlobalData sibling, which keeps
// its RB-tree as a library control block too. Each keeps its sub_<ADDR> linkage symbol with its role noted.
extern void  (__thiscall* sub_BED010)(void* pTree);     // 0xBED010 lib:stl PrimitiveTreeConstruct
extern void  (__thiscall* sub_BED040)(void* pTree);     // PrimitiveTreeDestroy
extern void* (__thiscall* sub_BEA9C0)(void* pTree);     // AllocateResourceTreeNode (sentinel)
extern void  (__thiscall* sub_BE83C0)(void* pIterator); // ResourceIteratorIncrement
extern void  (__thiscall* sub_BC17E0)(void* pIterator); // PrimitiveIteratorIncrement
extern void  (__thiscall* sub_BEAE50)(void* pNode, void* pBlock);  // DestroyPrimitiveTreeSubtree
extern void  (__thiscall* sub_BEAEB0)(void* pNode, void* pBlock);  // DestroyResourceTreeSubtree
extern void  (__thiscall* sub_BEB850)(void* pTree, void* pOut, void* a2, void* a3, void* a4, void* a5);  // erase range

// global pool receivers and the CGlobalObj root (data boundaries).
int dword_11135D8, dword_1113630, dword_1113688, dword_11136E0, dword_1113738, dword_1113790;  // primitive pools 0..5
int dword_11138F0, dword_1113948, dword_11139A0;    // compound pools (char / building / simple)
int dword_11139F8;                                  // dungeon pool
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

// 0xBED5A0: base ctor, derived vptr, then the seven primitive caches (the original uses the eh vector
// constructor iterator over sub_BED010 / sub_BED040) and the resource cache sentinel (sub_BEA9C0),
// self-linked with _Isnil set and count 0. The tree bookkeeping DWORDs are left untouched, as in the
// original. The vptr stores are supplied by the compiler.
CResourceMgr::CResourceMgr()
{
    for (int i = 0; i < 7; ++i)
        sub_BED010(&m_primCache[i]);

    SResTreeNode* pHead = reinterpret_cast<SResTreeNode*>(sub_BEA9C0(&m_resCache));
    m_resCache.pHead = pHead;
    pHead->isnil  = 1;        // +2D mark the sentinel
    pHead->parent = pHead;    // +04 self-link
    pHead->left   = pHead;    // +00
    pHead->right  = pHead;    // +08
    m_resCache.nCount = 0;
}

// 0xBEB9E0 Clear: release every cached resource pointer (node +0x28) through the resource dispatcher, then
// every primitive through the primitive dispatcher, then free the node storage of each tree, keeping the
// self-linked sentinels. Returns the resource sentinel. The checked-iterator validation faults through the
// CRT invalid-parameter handler exactly as the original.
void* CResourceMgr::Clear()
{
    void** pThis = reinterpret_cast<void**>(this);

    // resource cache (+0x58): this + 22 dwords. Sentinel at [+23], first node *sentinel.
    void** pResTree = pThis + 22;
    void* pNode = *reinterpret_cast<void**>(*(pThis + 23));
    void* pSave = pNode;
    void** i = pResTree;
    for ( ; ; )
    {
        void* pLast = reinterpret_cast<void**>(pResTree)[1];
        if ( !i || i != pResTree )
            _invalid_parameter_noinfo();
        if ( pNode == pLast )
            break;
        if ( !i )
            _invalid_parameter_noinfo();
        if ( pNode == reinterpret_cast<void**>(i)[1] )
            _invalid_parameter_noinfo();
        sub_BEA510(reinterpret_cast<int>(reinterpret_cast<SResTreeNode*>(pNode)->mapped));  // node +0x28
        sub_BE83C0(&i);
        pNode = pSave;
    }

    // seven primitive caches (this + 2 .. +20, stride 3 dwords = 0x0C).
    void** pPrim = pThis + 2;
    int nRemaining = 7;
    do
    {
        void** pPrimHead = pPrim - 1;
        void* pCur = *reinterpret_cast<void**>(*pPrim);
        void** j = pPrimHead;
        for ( ; ; )
        {
            void* pFirst = *pPrim;
            if ( !j || j != pPrimHead )
                _invalid_parameter_noinfo();
            if ( pCur == pFirst )
                break;
            if ( !j )
                _invalid_parameter_noinfo();
            if ( pCur == reinterpret_cast<void**>(j)[1] )
                _invalid_parameter_noinfo();
            sub_BEA480(reinterpret_cast<int>(reinterpret_cast<SResTreeNode*>(pCur)->mapped));  // node +0x28
            sub_BC17E0(&j);
            pCur = *reinterpret_cast<void**>(*pPrim);
        }
        sub_BEAE50(pPrimHead, reinterpret_cast<void**>(*pPrim)[1]);
        reinterpret_cast<void**>(*pPrim)[1] = *pPrim;
        void* pH = *pPrim;
        pPrim[1] = 0;
        *reinterpret_cast<void**>(pH) = pH;
        pH = *pPrim;
        pPrim += 3;
        reinterpret_cast<void**>(pH)[2] = pH;
    }
    while ( --nRemaining );

    // resource cache node storage.
    void** pResHeadSlot = pResTree + 1;
    sub_BEAEB0(pResTree, reinterpret_cast<void**>(*pResHeadSlot)[1]);
    reinterpret_cast<void**>(*pResHeadSlot)[1] = *pResHeadSlot;
    void* result = *pResHeadSlot;
    pResTree[2] = 0;
    *reinterpret_cast<void**>(result) = result;
    reinterpret_cast<void**>(*pResHeadSlot)[2] = *pResHeadSlot;
    return result;
}

// 0xBED0F0 (scalar deleting thunk 0xBED640, compiler-emitted): clear the caches, erase the resource tree
// node storage, free its sentinel, destroy the seven primitive trees, then the base. The compiler supplies
// the vptr reset and the eh vector destructor iterator over sub_BED040.
CResourceMgr::~CResourceMgr()
{
    Clear();

    void* pIterOut;
    SResTreeNode* pHead = m_resCache.pHead;
    sub_BEB850(&m_resCache, &pIterOut, &m_resCache, pHead->left, &m_resCache, pHead);
    sub_402AE0(m_resCache.pHead, 48);
    m_resCache.pHead = 0;
    m_resCache.nCount = 0;

    for (int i = 0; i < 7; ++i)
        sub_BED040(&m_primCache[i]);
}

// ---------------------------------------------------------------------------------------------------------
// Manager helpers (non-virtual)
// ---------------------------------------------------------------------------------------------------------

// 0xBE7C90: the dungeon cache is disabled, so the lookup always misses.
int __stdcall FindDungeonCacheDisabled(int /*nPackedType*/, int /*nKey*/)
{
    return 0;
}

// 0xBE91D0: construct a primitive of signed-16 kind 0..5 from its global pool; any other kind is NULL.
void* __stdcall CreatePrimitiveByKind(short nKind)
{
    switch ( nKind )
    {
        case 0:  return CMemPool_CPrimMtrlSet_AllocateConstructed(&dword_11135D8);
        case 1:  return CMemPool_CPrimMesh_AllocateConstructed(&dword_1113630);
        case 2:  return CMemPool_CPrimBranch_AllocateConstructed(&dword_1113688);
        case 3:  return CMemPool_CPrimAnimation_AllocateConstructed(&dword_11136E0);
        case 4:  return CMemPool_CPrimTexture_AllocateConstructed(&dword_1113738);
        case 5:  return CMemPool_CPrimSound_AllocateConstructed(&dword_1113790);
        default: return 0;
    }
}

// 0xBE92B0: route a packed type to the compound pool factories. High word 2 or 3 selects the switch; the
// low word picks character (0), building (2) or simple (the rest). For high word 3 an out-of-range low
// word returns that signed low word, not zero (the movsx result is left in eax). a2 is spurious.
int __cdecl CreateCompoundByPackedType(int nPackedType, int a2)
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
            case 0:  result = sub_BE8E90(&dword_11138F0, nPackedType, a2); break;
            case 2:  result = sub_BE8F00(&dword_1113948, nPackedType, a2); break;
            default: result = sub_BE8F70(&dword_11139A0, nPackedType, a2); break;  // 1, 3, 4, 5, 6
        }
    }
    else if ( wHigh == 3 )
    {
        if ( wLow < 0 || wLow > 3 )
            return wLow;
        switch ( wLow )
        {
            case 0:  result = sub_BE8E90(&dword_11138F0, nPackedType, a2); break;
            case 2:  result = sub_BE8F00(&dword_1113948, nPackedType, a2); break;
            default: result = sub_BE8F70(&dword_11139A0, nPackedType, a2); break;  // 1, 3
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
        sub_425BF0(&og->name, pInfo + 2, 0, -1);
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
                sub_BEA580(reinterpret_cast<int>(pCompound));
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

// 1  0xBEA830
int CResourceMgr::DestroyDungeonObject(void* pDungeon)
{
    CMemPool_CDungeonObj_ReleaseConstructed(&dword_11139F8, pDungeon);
    return 0;
}

// 2  0xBEC7B0: pass the address of a manager-pointer local as the receiver to the release adapter.
int CResourceMgr::ReleaseResourceObject(void* pResource)
{
    void* pLocalMgr = this;
    return sub_BEBBD0(&pLocalMgr, reinterpret_cast<int>(pResource));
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
    int result = sub_BEDBA0(196607, reinterpret_cast<int>(pszKey), nOption, &pLocal);
    *ppOut = pLocal;
    return result;
}

// 5  0xBEC7F0
int CResourceMgr::AcquireCompoundObject(void* pszKey, int nContext, void** ppOut)
{
    void* pLocal = 0;
    int result = sub_BEC690(0x3FFFF, reinterpret_cast<int>(pszKey), nContext, &pLocal);
    *ppOut = pLocal;
    return result;
}

// 6  0xBEDC70: acquire animation kind 3 through the global manager, optionally initialise it.
void* CResourceMgr::AcquireAnimation(void* pszKey, int bInitialize)
{
    char localContext;
    sub_BC49B0(&localContext);
    void* pOut = 0;
    void* pManager = reinterpret_cast<void*>(sub_BC1020(&unk_1112FB0));
    if ( !sub_BCF590(pManager, 3, reinterpret_cast<int>(pszKey), &localContext, &pOut) )
        return 0;
    if ( !pOut )
        return 0;
    if ( bInitialize )
        sub_C02050(pOut);
    return pOut;
}

// 7  0xBEC7D0
int CResourceMgr::ReleasePrimitive(void* pPrim)
{
    void* pLocalMgr = this;
    return sub_BEBB20(&pLocalMgr, reinterpret_cast<int>(pPrim));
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
        return sub_BEA480(reinterpret_cast<int>(pInterface) - 56);
    return sub_BEA480(0);
}

// 11 0xBE7CC0
void* CResourceMgr::CreateDxSound()
{
    void* p = ::operator new(0xE8u);
    if ( p )
        return sub_BF7AC0(p);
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
        return sub_BC0750(p);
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
        pObj = reinterpret_cast<int*>(sub_C02650(pMem));
    int pDevice = sub_BC0FB0(&unk_1112FB0);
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
        pObj = reinterpret_cast<int*>(sub_C02710(pMem));
    int pDevice = sub_BC0FB0(&unk_1112FB0);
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
    int pDevice = sub_BC0FB0(&unk_1112FB0);
    return CIBDynamicW_InitializeBuffer(pObj, nCountOption, pDevice) != 0 ? pObj : 0;
}

// 20 0xBE8720
int CResourceMgr::DestroyDynamicIndexBuffer(void* pWrapper)
{
    if ( pWrapper )
    {
        sub_C1C8C0(pWrapper);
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
        pObj = sub_C1C510(pMem);
    int pDevice = sub_BC0FB0(&unk_1112FB0);
    return CIBStaticW_InitializeBuffer(pObj, nCountOption, pDevice) != 0 ? pObj : 0;
}

// 22 0xBE8740
int CResourceMgr::DestroyStaticIndexBuffer(void* pWrapper)
{
    if ( pWrapper )
    {
        sub_C1C550(pWrapper);
        free(pWrapper);
    }
    return 0;
}

// 23 0xBEA640
int CResourceMgr::DestroyCompoundObject(void* pCompound)
{
    return sub_BEA580(reinterpret_cast<int>(pCompound));
}
