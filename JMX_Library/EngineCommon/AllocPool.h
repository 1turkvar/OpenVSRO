#pragma once

#include <winsock2.h>
#include <windows.h>

#include <new>

// AllocPool.h: the object pools of the engine library (jmx_library\enginecommon\IMemory.h).
// CAllocPool (vftable "CAllocPool", 0x50 bytes) hands out fixed-size items from blocks it
// mallocs; an item is a two-DWORD header (next free item, owning pool) followed by the object.
// CMemPool<T> (one vftable per T, e.g. CMemPool<SNavCallBack2> 0xD67F50 and
// CMemPool<SNavCallBack> 0xD67FA0 of the region manager) is the typed pool on top of it.

class CAllocPool
{
public:
    // sub_9B26E0 (pool in esi): the type name (8 characters, most significant byte first, must
    // not be empty), the object size and the items per block (-1: 1 / 50 / 100 by the block
    // count). The navigation pools pass "NVM001" .. "NVM006" (0x4E564D3030310000 ...).
    CAllocPool(DWORDLONG qwTypeName, int nObjSize, int nGrow);
    // FreeAll (CAllocPool::scalar_deleting_dtor 0x9B26B0; the typed pools' destructors such as
    // 0x9ACAA0 / 0x9ACB70 only reset the vftable first).
    virtual ~CAllocPool();                                                      // 0

    // sub_996DB0 (pool in eax): an item from the free list (one more block when it is empty);
    // the in-use count goes up, the header gets the pool; the guard is checked in debug mode.
    // A failed malloc in Grow leaves the free list empty and the header write crashes.
    void* Alloc();
    // sub_996E10 (pool in esi): mallocs a block of m_nGrow items (+48 bytes for the block
    // header and the 16-byte alignment) and puts its items on the free list (guard 0xCE x16
    // behind each object in debug mode). eax: the address after the last item; the only caller
    // ignores it.
    void Grow();
    // sub_996EE0 (pool in eax, object in ebx): debug mode only, the 16 guard bytes behind the
    // object must still be 0xCE (assert 357).
    void CheckGuard(void* pObj);
    // sub_997100 (out in eax, pool in ecx, address in esi): the block holding the address
    // (*ppBlock, NULL when none) and the object of the item it falls into (0 when none).
    BYTE* FindItem(DWORD** ppBlock, const BYTE* pAddr);
    // sub_996FB0 (object in ecx, pool in edi): the item header must name this pool. A cleared
    // header asserts "already freed" (451); another pool asserts with a dump of the item found
    // near the address (461) or of the address itself (466). Then the guard (debug mode).
    void CheckFree(void* pObj);
    // 0x996D70 (pool in edi; "_free_wrap" in IDA): frees every block and clears the counters.
    void FreeAll();
    // The asserts of CInstPool<T>::Free (inline there) for an instance not marked in use: a
    // cleared mark asserts "already freed" (783) with a dump of the object; another value
    // asserts with a dump of the item found near the instance's header (793) or of the object
    // itself (798). nObjSize: the dumped size (sizeof(T)).
    void ReportBadInstanceFree(void* pObj, int nObjSize);

    // sub_997180 (data in ecx, text in edx): pszHeader, then " %02X" per byte with a line
    // break after every 16th, as long as the text fits into cchOut.
    static void DumpMemory(const BYTE* pData, char* pszOut, size_t cchOut, const char* pszHeader,
                           int nCount);

protected:
    // The tail of every typed Delete (inline): the object is poisoned (0xFEEEFEEE), its item
    // goes back to the free list, and the last item in use frees all blocks.
    void PushFree(void* pObj);
    // The same without the poisoning (inline in CInstPool<T>::~CInstPool, sub_9AE300).
    void ReleaseItem(void* pObj);

public:
    DWORD   m_dw04;             // +04
    DWORD   m_dw08;             // +08
    int     m_nAlloc;           // +0C items in use
    DWORD   m_dw10;             // +10
    int     m_nObjSize;         // +14 also the offset of the debug guard
    int     m_nStride;          // +18 object size + 8
    int     m_nGrow;            // +1C items per block, -1 automatic
    int     m_nObjOffset;       // +20 0
    int     m_nObjSize2;        // +24
    char    m_chTypeName[12];   // +28
    BOOL    m_bDebug;           // +34 guard bytes behind the objects
    DWORD*  m_pFirstBlock;      // +38 block: next, item count, offset of the first item - 16
    DWORD*  m_pLastBlock;       // +3C
    int     m_nBlock;           // +40
    DWORD*  m_pFreeHead;        // +44 item: next, owning pool, object
    DWORD*  m_pFreeTail;        // +48
    int     m_nFree;            // +4C
};

C_ASSERT(FIELD_OFFSET(CAllocPool, m_chTypeName) == 0x28);
C_ASSERT(FIELD_OFFSET(CAllocPool, m_nFree) == 0x4C);
C_ASSERT(sizeof(CAllocPool) == 0x50);

template <class T>
class CMemPool : public CAllocPool
{
public:
    CMemPool(DWORDLONG qwTypeName, int nGrow) : CAllocPool(qwTypeName, sizeof(T), nGrow) {}
    virtual ~CMemPool() {}

    // An object from the pool, constructed (NULL when Alloc returned NULL).
    T* New()
    {
        void* p = Alloc();
        return p ? new (p) T : NULL;
    }
    // A raw object (the pool of a POD type does not construct it).
    T* AllocRaw() { return static_cast<T*>(Alloc()); }
    // CheckFree, the destructor, then back to the free list.
    void Delete(T* p)
    {
        CheckFree(p);
        p->~T();
        PushFree(p);
    }
    // CheckFree, then back to the free list (no destructor).
    void FreeRaw(T* p)
    {
        CheckFree(p);
        PushFree(p);
    }
};

// ---------------------------------------------------------------------------------------------
// CInstPool<T> (IMemory.h; vftables CInstPool<CRTNavMeshTerrain> 0xB43AC4 and
// CInstPool<CRTNavMeshObj> 0xB43ACC, the pool 0xD67E50 of the object meshes): a CAllocPool of
// items holding one T behind a 12-byte header; freed instances are not destroyed but reset and
// kept on a list of their own for reuse (their vftable saved in the header, the object
// poisoned). The pools themselves are defined in NavMesh_new\MapLoader.cpp (static constructors
// 0x9AC3F0 / 0x9AC5C0).
template <class T>
class CInstPool : public CAllocPool
{
public:
    struct Item
    {
        Item*   pNext;      // +00 the next freed instance
        BYTE    byInUse;    // +04 1 while handed out
        BYTE    ab05[3];    // +05
        DWORD   dwVftable;  // +08 the vftable of the freed instance
    };

    // 0x9AC5F1 (inline in the static constructor): items of the header and the object, the
    // object at +0C.
    CInstPool(DWORDLONG qwTypeName, int nGrow)
        : CAllocPool(qwTypeName, sizeof(Item) + sizeof(T), nGrow)
    {
        m_pInstTail = NULL;
        m_pInstHead = NULL;
        m_nInst = 0;
        m_nObjOffset = sizeof(Item);
        m_nObjSize2 = sizeof(T);
    }

    // CInstPool<CRTNavMeshTerrain>::Alloc (sub_9AC4F0) / CInstPool<CRTNavMeshObj>::Alloc
    // (sub_9AC6D0): a freed instance is taken first (its vftable restored when the object is
    // still poisoned; the guard checked in debug mode), else a new item is constructed; both
    // are marked in use, then T::ResetForPool(1).
    T* Alloc()
    {
        Item* pItem = m_pInstHead;
        T* p;
        if (pItem)
        {
            Item* pNext = pItem->pNext;
            m_pInstHead = pNext;
            if (!pNext)
                m_pInstTail = pNext;
            --m_nInst;
            p = reinterpret_cast<T*>(pItem + 1);
            DWORD* pdwVftable = reinterpret_cast<DWORD*>(p);
            if (*pdwVftable == 0xFEEEFEEE)
                *pdwVftable = pItem->dwVftable;
            if (m_bDebug)
                CheckGuard(pItem);
            pItem->byInUse = 1;
            pItem->pNext = NULL;
        }
        else
        {
            // CAllocPool::Alloc never returns NULL (a failed block crashes there).
            pItem = static_cast<Item*>(CAllocPool::Alloc());
            pItem->byInUse = 1;
            pItem->pNext = NULL;
            p = new (pItem + 1) T;
        }
        p->ResetForPool(1);
        return p;
    }

    // CInstPool<CRTNavMeshObj>::Free (0x98E9A0) / CInstPool<CRTNavMeshTerrain>::Free
    // (sub_98E820), __thiscall on the object: an instance not
    // marked in use asserts; then the mark is cleared, the object is reset (T::ResetForPool(0)),
    // its item checked against the pool and appended to the freed instances.
    void Free(T* p)
    {
        Item* pItem = reinterpret_cast<Item*>(reinterpret_cast<BYTE*>(p) - sizeof(Item));
        if (pItem->byInUse != 1)
            ReportBadInstanceFree(p, sizeof(T));
        pItem->byInUse = 0;
        p->ResetForPool(0);
        CheckFree(pItem);
        ++m_nInst;
        pItem->pNext = NULL;
        if (m_pInstHead)
            m_pInstTail->pNext = pItem;
        else
            m_pInstHead = pItem;
        m_pInstTail = pItem;
        pItem->dwVftable = *reinterpret_cast<DWORD*>(p);
        *reinterpret_cast<DWORD*>(p) = 0xFEEEFEEE;
    }

    // CInstPool<CRTNavMeshTerrain>::dtor (0x9AC480) / CInstPool<CRTNavMeshObj>::dtor (0x9AC660;
    // slot 0 0x9ACDF0 / 0x9ACE10), the body sub_9AE300 (pool in eax): every freed instance
    // (CheckFree of its item first) gets its vftable back and is destroyed (slot 0 with 0), its
    // item goes back to the free list (the last item in use frees all blocks); then the list
    // is empty and the base destructor frees the blocks (FreeAll).
    virtual ~CInstPool()
    {
        Item* pItem = m_pInstHead;
        while (pItem)
        {
            Item* pCur = pItem;
            pItem = pItem->pNext;
            CheckFree(pCur);
            T* p = reinterpret_cast<T*>(pCur + 1);
            *reinterpret_cast<DWORD*>(p) = pCur->dwVftable;
            p->~T();
            ReleaseItem(pCur);
        }
        m_pInstTail = NULL;
        m_pInstHead = NULL;
        m_nInst = 0;
    }

public:
    Item*   m_pInstHead;    // +50
    Item*   m_pInstTail;    // +54
    int     m_nInst;        // +58 freed instances
};
