#pragma once

#include <windows.h>

#include "IResourceMgr.h"

// A node of the client's pooled VC8 std::map/set red-black tree (0x30 bytes). The three links come first,
// then the narrow key string, then the mapped resource/primitive pointer, the colour, and the is-nil
// sentinel marker. The tree bodies (insert/lookup/erase) live in the library, so this is modelled as a
// typed node with named fields rather than a real std::map member - see the transform-A note at the top of
// ResourceMgr.cpp for why the trees are kept as library control blocks.
struct SResTreeNode
{
    SResTreeNode* left;         // +00
    SResTreeNode* parent;       // +04
    SResTreeNode* right;        // +08
    unsigned char key[0x1C];    // +0C narrow key string (VC8 std::string)
    void*         mapped;       // +28 mapped resource / primitive pointer
    unsigned char color;        // +2C
    unsigned char isnil;        // +2D 1 on the sentinel / head node
    unsigned char pad[2];       // +2E
};
C_ASSERT(FIELD_OFFSET(SResTreeNode, mapped) == 0x28);
C_ASSERT(FIELD_OFFSET(SResTreeNode, isnil)  == 0x2D);
C_ASSERT(sizeof(SResTreeNode) == 0x30);

// The 12-byte control block each resource cache embeds (the client's pooled std::map header: an opaque
// allocator/comparator bookkeeping DWORD, the sentinel/head node pointer, and the element count). It is a
// library object, not a CResourceMgr-owned type; the manager holds eight of them.
struct SResTreeHeader
{
    void*         pBookkeeping; // +00 allocator/comparator bookkeeping (not initialised by the ctor)
    SResTreeNode* pHead;        // +04 sentinel / head node
    unsigned      nCount;       // +08 element count
};

// CResourceMgr (RTTI .?AVCResourceMgr@@, vftable 0xE0B88C): the primitive / compound / resource manager.
// Reconstructed occupied extent 0x64. Seven primitive caches (material sets, meshes, branches, animations,
// textures, sounds, and a seventh constructed bucket the factory never fills) and one resource-object
// cache. Member names ours. The seven primitive caches match factory kinds 0..5 plus one unused.
class CResourceMgr : public IResourceMgr
{
public:
    CResourceMgr();                                                             // 0xBED5A0
    virtual ~CResourceMgr();                                                    // 0xBED0F0 (scalar 0xBED640)

    // 0xBEB9E0: release every cached resource and primitive and erase every node, keeping the sentinels.
    // Returns the resource cache sentinel. Not the destructor.
    void* Clear();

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
    virtual void* CreateDynamicIndexBuffer(int nCountOption);                  // 19 0xBE7F80
    virtual int   DestroyDynamicIndexBuffer(void* pWrapper);                   // 20 0xBE8720
    virtual void* CreateStaticIndexBuffer(int nCountOption);                   // 21 0xBE8020
    virtual int   DestroyStaticIndexBuffer(void* pWrapper);                    // 22 0xBE8740
    virtual int   DestroyCompoundObject(void* pCompound);                      // 23 0xBEA640

public:
    SResTreeHeader  m_primCache[7];     // +04 primitive caches (kinds 0..5 plus one unused)
    SResTreeHeader  m_resCache;         // +58 resource-object cache
};

C_ASSERT(FIELD_OFFSET(CResourceMgr, m_primCache) == 0x04);
C_ASSERT(FIELD_OFFSET(CResourceMgr, m_resCache) == 0x58);
C_ASSERT(sizeof(CResourceMgr) == 0x64);

// 0xBE91D0 CreatePrimitiveByKind: construct a primitive of signed-16 kind 0..5 from its global pool (an
// invalid kind returns NULL). The incoming receiver is ignored; each case sets the pool global as ECX.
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
