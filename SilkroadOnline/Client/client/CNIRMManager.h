#pragma once

#include <windows.h>
#include <stddef.h>

// CNIRMManager (RTTI .?AVCNIRMManager@@, vftable 0xE19148). Root class, no base. sizeof==0x34.
// It owns a VC8 list-backed open-hash container (embedded at +0x04) whose mapped values are a
// two-more-level nested hash/list of resource records. The exact STL template spelling is not proven
// by RTTI (G27), so the container and its nodes are modelled as faithful NAMED structs whose field
// offsets exactly match the binary: the generated loads/stores are byte-identical to raw pointer
// arithmetic, the names only make the three-level teardown readable. The one virtual slot is the
// scalar deleting destructor.

// --- resource record: only its separately-owned pointer at +0xF4 is touched here ---
struct SNIRMResRecord
{
    BYTE  reserved_00[0xF4];     // +0x00  record body (not interpreted by this batch)
    void* ownedPtr;              // +0xF4  separately-owned pointer, freed before the record
};
C_ASSERT(offsetof(SNIRMResRecord, ownedPtr) == 0xF4);

// --- 12-byte leaf node: one resource-record pointer in a circular doubly-linked list ---
struct SNIRMLeafNode
{
    SNIRMLeafNode* next;         // +0x00
    SNIRMLeafNode* prev;         // +0x04
    SNIRMResRecord* record;      // +0x08
};
C_ASSERT(sizeof(SNIRMLeafNode) == 0x0C);

// --- leaf holder: a mid-level mapped value; owns the circular leaf list ---
struct SNIRMLeafList
{
    DWORD          field_00;     // +0x00
    SNIRMLeafNode* sentinel;     // +0x04  circular-list sentinel node; sentinel->next is the first leaf
    DWORD          count;        // +0x08
};

// --- 40-byte hash element node: a doubly-linked list node that OWNS its narrow-string key and holds
//     the mapped value. This is both the element node the teardown iterates and the "key node" it frees. ---
struct SNIRMHashNode
{
    SNIRMHashNode* next;          // +0x00
    SNIRMHashNode* prev;          // +0x04
    DWORD          field_08;      // +0x08
    BYTE           keyBuf[0x10];  // +0x0C  key SSO buffer / heap-pointer union (heap ptr at +0x0C when keyCap>=0x10)
    DWORD          keyLen;        // +0x1C
    DWORD          keyCap;        // +0x20
    DWORD          value;         // +0x24  mapped value (block ptr at outer level, leaf-holder ptr at mid level)
};
C_ASSERT(sizeof(SNIRMHashNode) == 0x28);
C_ASSERT(offsetof(SNIRMHashNode, value) == 0x24);

// --- the list-backed open-hash container itself (one per level) ---
struct SNIRMHash
{
    void*          allocator;    // +0x00  hash/compare/alloc functor state (DestroyHashStorage target)
    SNIRMHashNode* listCtrl;     // +0x04
    SNIRMHashNode* listEnd;      // +0x08  element-list sentinel; listEnd->next is the first element
    DWORD          count;        // +0x0C  element count
    void*          bucketPrefix; // +0x10  bucket-vector prefix
    DWORD          bucketSize;   // +0x14
    DWORD          bucketCap;    // +0x18
    DWORD          field_1C;     // +0x1C
    DWORD          flagA;        // +0x20  reset to 1
    DWORD          flagB;        // +0x24  reset to 1
};
C_ASSERT(sizeof(SNIRMHash) == 0x28);

// --- an intermediate block: a bare hash (no vptr) mapping keys -> leaf holders ---
struct SNIRMBlock
{
    SNIRMHash hash;              // +0x00
};

class CNIRMManager
{
public:
    // 0x48E850: reset the vptr, tear down every owned resource, then destroy the outer hash container
    // storage. Returns this (the original leaves it in EAX via the container-destroy tail call).
    virtual ~CNIRMManager();                                    // vslot 0 is the scalar deleting thunk 0x48E800

public:
    // 0x48E8B0: free every owned resource record across the three nested container levels and reset
    // each level's list/bucket state. Returns this. (Original passes this on the stack and returns it.)
    void* ClearOwnedResources();

public:
    // +0x00 vptr.
    SNIRMHash m_hash;                // +0x04  owns the manager-level key->block hash
    DWORD     m_dw2C;                // +0x2C  handle/setting, zero in the inline ctor
    BYTE      m_mode;                // +0x30  mode flag, inline ctor sets 1
    BYTE      m_pad31[3];            // +0x31  uninterpreted tail
};

C_ASSERT(sizeof(CNIRMManager) == 0x34);
C_ASSERT(offsetof(CNIRMManager, m_hash) == 0x04);
C_ASSERT(offsetof(CNIRMManager, m_dw2C) == 0x2C);
C_ASSERT(offsetof(CNIRMManager, m_mode) == 0x30);
