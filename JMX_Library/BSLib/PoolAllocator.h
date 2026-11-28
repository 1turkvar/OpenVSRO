#pragma once

#include <windows.h>
#include <stddef.h>
#include <new>

// Pooled small-block allocator behind the launcher's STL containers. Only the containers'
// allocation helpers call it; plain new / delete stay with the CRT's operator new (0x453625).
// It is the SGI / STLport node allocator: requests up to 128 bytes come from 16 free lists of
// 8-byte size classes, refilled 20 objects at a time from chunks taken with malloc and guarded
// by a spin lock; larger requests go to malloc / free directly. The chunks are counted and all
// of them are freed when the number of live small blocks drops back to 0.
// The game client (sro_client) links the same pool for all of its containers, without the spin
// lock (SRO_CLIENT, see PoolAllocator.cpp): Allocate 0x401ED0, Deallocate 0x402AE0.
class CPoolAlloc
{
public:
    enum
    {
        ALIGN       = 8,
        MAX_BYTES   = 128,
        NFREELISTS  = MAX_BYTES / ALIGN,
        REFILL_OBJS = 20
    };

    // 0x4031f0
    static void* Allocate(size_t cb);
    // 0x406020
    static void Deallocate(void* p, size_t cb);

private:
    union FreeObj
    {
        FreeObj*    pNext;
        char        aData[1];
    };

    // Holds the spin lock for the scope; the original releases it from an unwind handler.
    struct CLockGuard
    {
        CLockGuard();
        // 0x406420
        ~CLockGuard();
    };

    // 0x406430
    static void SpinLock(volatile LONG* pLock);
    // 0x405710: called with the size rounded up to the class size.
    static void* Refill(size_t cb);
    // 0x405780: carves nObjs objects of cb bytes; lowers nObjs when only fewer fit.
    static char* ChunkAlloc(size_t cb, int& nObjs);

    static size_t FreeListIndex(size_t cb)
    {
        return (cb + ALIGN - 1) / ALIGN;
    }

    static size_t RoundUp(size_t cb)
    {
        return (cb + ALIGN - 1) & ~(size_t)(ALIGN - 1);
    }

    // Spin tuning shared by every lock of this kind.
    static unsigned s_nSpinMax;         // 0x4b6f6c (30)
    static unsigned s_nLastSpins;       // 0x50cfe8

    // Free list heads indexed by (cb + 7) / 8. Slot 0 (0x50cfec) only serves zero-byte requests;
    // slots 1..16 (0x50cff0) are the size classes 8..128.
    static FreeObj* volatile s_apFreeList[NFREELISTS + 1];
    static char*    s_pStartFree;       // 0x50d030
    static char*    s_pEndFree;         // 0x50d034
    static size_t   s_cbHeapSize;       // 0x50d038
    static FreeObj* s_pChunks;          // 0x50d03c  every chunk, linked through its first dword
    static size_t   s_nAllocCount;      // 0x50d040  live small blocks
    static volatile LONG s_lLock;       // 0x50d044
};

// std-compatible allocator over CPoolAlloc. allocate follows the checks of the library's
// _Allocate (a count of 0 still asks the pool for 0 bytes); deallocate passes the byte size.
template <class T>
class CPoolAllocator
{
public:
    typedef T               value_type;
    typedef T*              pointer;
    typedef const T*        const_pointer;
    typedef T&              reference;
    typedef const T&        const_reference;
    typedef size_t          size_type;
    typedef ptrdiff_t       difference_type;

    template <class U>
    struct rebind
    {
        typedef CPoolAllocator<U> other;
    };

    CPoolAllocator() throw()
    {
    }

    CPoolAllocator(const CPoolAllocator&) throw()
    {
    }

    template <class U>
    CPoolAllocator(const CPoolAllocator<U>&) throw()
    {
    }

    template <class U>
    CPoolAllocator& operator=(const CPoolAllocator<U>&)
    {
        return *this;
    }

    pointer address(reference r) const
    {
        return &r;
    }

    const_pointer address(const_reference r) const
    {
        return &r;
    }

    // Instances such as 0x411c70, 0x432cd0, 0x447b60, 0x450470.
    pointer allocate(size_type n)
    {
        if (n <= 0)
        {
            n = 0;
        }
        else if (((size_t)-1) / n < sizeof(T))
        {
            throw std::bad_alloc(NULL);
        }
        return static_cast<pointer>(CPoolAlloc::Allocate(n * sizeof(T)));
    }

    pointer allocate(size_type n, const void*)
    {
        return allocate(n);
    }

    // Instances such as 0x403ec0.
    void deallocate(pointer p, size_type n)
    {
        CPoolAlloc::Deallocate(p, n * sizeof(T));
    }

    void construct(pointer p, const T& val)
    {
        ::new (static_cast<void*>(p)) T(val);
    }

    void destroy(pointer p)
    {
        p->~T();
    }

    size_t max_size() const throw()
    {
        size_t n = (size_t)-1 / sizeof(T);
        return 0 < n ? n : 1;
    }
};

template <class T, class U>
inline bool operator==(const CPoolAllocator<T>&, const CPoolAllocator<U>&) throw()
{
    return true;
}

template <class T, class U>
inline bool operator!=(const CPoolAllocator<T>&, const CPoolAllocator<U>&) throw()
{
    return false;
}

// The framework's own containers (BSLib/BSAlloc.h) allocate through the pool as well. Every
// object of the launcher link, the framework libraries included, is compiled with
// /DBS_CONTAINER_ALLOCATOR_HEADER=<BSLib/PoolAllocator.h> so that all of them see the same
// container types.
#ifndef BS_CONTAINER_ALLOCATOR_HEADER
#error The launcher and the client are built with BS_CONTAINER_ALLOCATOR_HEADER (see BSLib/BSAlloc.h).
#endif
#define BS_CONTAINER_ALLOCATOR CPoolAllocator
