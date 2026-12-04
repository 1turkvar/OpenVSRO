#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

#include "IResourceMgr.h"
#include "BSLib/PoolStl.h"   // LMap / LString : the client's pooled (allocator_nonthread) std::map / string

// Container remodel (2026-12-02): the seven primitive caches and the resource cache are now REAL pooled
// std::map members (LMap over std::allocator_nonthread). Each proved to be std::map<std::string, void*>:
// a 0x30-byte red-black node (links +0x00/+0x04/+0x08, key string +0x0C, mapped resource/primitive pointer
// +0x28, colour +0x2C, nil sentinel +0x2D). Under this toolchain (_SECURE_SCL=1) a std::map control block
// is 12 bytes, so the eight maps land at exactly the offsets the original object uses (+0x04 .. +0x64) and
// the library tree/iterator/sentinel thunks the prior pass kept are gone. See ResourceMgr.cpp.

// CResourceMgr (RTTI .?AVCResourceMgr@@, vftable 0xE0B88C): the primitive / compound / resource manager.
// Reconstructed occupied extent 0x64. Seven primitive caches (material sets, meshes, branches, animations,
// textures, sounds, and a seventh bucket the factory never fills) and one resource-object cache. Member
// names ours. The seven primitive caches match factory kinds 0..5 plus one unused.
class CResourceMgr : public IResourceMgr
{
public:
    // Each cache maps a narrow resource key (LString, pooled) to the cached resource / primitive pointer.
    typedef LMap<LString, void*>::Type ResourceCache;

    CResourceMgr();                                                             // 0xBED5A0
    virtual ~CResourceMgr();                                                    // 0xBED0F0 (scalar 0xBED640)

    // 0xBEB9E0: release every cached resource and primitive through the type dispatchers, then empty every
    // cache (the original keeps the map sentinels and returns the resource sentinel; no repo caller uses the
    // return, so this returns NULL). Not the destructor.
    void* Clear();
    // 0xBEA840 (index NotifyAllRegisteredObjects, unported): every object of the registration map
    // (0x0111414C) gets its slot 64 then its slot 27 call (CGlobalObj::SetOption19C).
    void NotifyAllRegisteredObjects();

    // --- vtable overrides, in slot order (bodies at the listed addresses) ---
    virtual void* CreateCompoundFromResource(void* pResource, int nOption);     // 0  0xBEC340
    virtual int   DestroyDungeonObject(void* pDungeon);                         // 1  0xBEA830
    virtual int   ReleaseResourceObject(void* pResource);                       // 2  0xBEC7B0
    virtual int   AcquireDungeonObject(void* pszKey, int nContext, void** ppOut); // 3 0xBEC820
    virtual int   AcquireResourceObject(void* pszKey, int nOption, void** ppOut); // 4 0xBEDC40
    virtual int   AcquireCompoundObject(void* pszKey, int nContext, void** ppOut); // 5 0xBEC7F0
    virtual void* AcquireAnimation(void* pszKey, int bInitialize);              // 6  0xBEDC70
    virtual int   ReleasePrimitive(void* pPrim);                               // 7  0xBEC7D0
    virtual void* CreateCompoundByType(int nPackedType);                       // 8  0xBE9330
    virtual void* CreateSoundInterface();                                      // 9  0xBE9340
    virtual int   DestroySoundInterface(void* pInterface);                     // 10 0xBEA610
    virtual void* CreateDxSound();                                             // 11 0xBE7CC0
    virtual int   DestroyDxSound(void* pDxSound);                              // 12 0xBE7D30
    virtual void* CreateFrustum();                                             // 13 0xBE7D50
    virtual int   DestroyFrustum(void* pFrustum);                              // 14 0xBE7DC0
    virtual void* CreateDynamicVertexBuffer(int nDesc, int nCountOption, int nFormat); // 15 0xBE7DE0
    virtual int   DestroyDynamicVertexBuffer(void* pInterface);                // 16 0xBE7F40
    virtual void* CreateStaticVertexBuffer(int nDesc, int nCountOption, int nFormat);  // 17 0xBE7E90
    virtual int   DestroyStaticVertexBuffer(void* pInterface);                 // 18 0xBE7F60
    virtual void* CreateDynamicIndexBuffer(const UINT* pnCount);               // 19 0xBE7F80
    virtual int   DestroyDynamicIndexBuffer(void* pWrapper);                   // 20 0xBE8720
    virtual void* CreateStaticIndexBuffer(const UINT* pnCount);                // 21 0xBE8020
    virtual int   DestroyStaticIndexBuffer(void* pWrapper);                    // 22 0xBE8740
    virtual int   DestroyCompoundObject(void* pCompound);                      // 23 0xBEA640

public:
    ResourceCache m_primCache[7];       // +04 primitive caches (kinds 0..5 plus one unused)
    ResourceCache m_resCache;           // +58 resource-object cache
};

C_ASSERT(offsetof(CResourceMgr, m_primCache) == 0x04);
C_ASSERT(offsetof(CResourceMgr, m_resCache)  == 0x58);
C_ASSERT(sizeof(CResourceMgr) == 0x64);

// 0xBE91D0 CreatePrimitiveByKind: construct a primitive of signed-16 kind 0..5 from its global pool (an
// invalid kind returns NULL). The incoming receiver is ignored; each case selects the pool global.
void* __stdcall CreatePrimitiveByKind(short nKind);

// 0xBE92B0 CreateCompoundByPackedType: route a packed type DWORD (high word 2 or 3, low word selects
// character / building / simple) to the compound pool factories. A cdecl free helper.
int __cdecl CreateCompoundByPackedType(int nPackedType, int nSpurious);

// 0xBEC720 AcquireDungeonByType: the disabled-cache lookup (always misses) then the dungeon file loader;
// on failure it asserts unless the low type word is 5, and always zeroes the output. A stdcall free helper.
int __stdcall AcquireDungeonByType(int nPackedType, int nKey, int nContext, void** ppOut);

// 0xBE7C90 FindDungeonCacheDisabled: the always-miss dungeon cache lookup (returns 0). stdcall, ignored
// receiver.
int __stdcall FindDungeonCacheDisabled(int nPackedType, int nKey);
