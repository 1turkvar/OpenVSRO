#include "BSLib/PoolAllocator.h"

#include <stdlib.h>

unsigned CPoolAlloc::s_nSpinMax = 30;
unsigned CPoolAlloc::s_nLastSpins = 0;

CPoolAlloc::FreeObj* volatile CPoolAlloc::s_apFreeList[CPoolAlloc::NFREELISTS + 1] = { NULL };
char* CPoolAlloc::s_pStartFree = NULL;
char* CPoolAlloc::s_pEndFree = NULL;
size_t CPoolAlloc::s_cbHeapSize = 0;
CPoolAlloc::FreeObj* CPoolAlloc::s_pChunks = NULL;
size_t CPoolAlloc::s_nAllocCount = 0;
volatile LONG CPoolAlloc::s_lLock = 0;

namespace
{
    enum
    {
        SPIN_HIGH_MAX   = 1000,
        SPIN_LOW_MAX    = 30
    };
}

// SRO_CLIENT: the game client's copy of the pool (sro_client 0x401ED0 Allocate, 0x4021B0 Refill,
// 0x402220 ChunkAlloc, 0x402AE0 Deallocate) takes no lock; the rest of the code is the same.
CPoolAlloc::CLockGuard::CLockGuard()
{
#ifndef SRO_CLIENT
    SpinLock(&s_lLock);
#endif
}

CPoolAlloc::CLockGuard::~CLockGuard()
{
#ifndef SRO_CLIENT
    s_lLock = 0;
#endif
}

void CPoolAlloc::SpinLock(volatile LONG* pLock)
{
    if (InterlockedExchange(pLock, 1) == 0)
    {
        return;
    }

    unsigned nSpinMax = s_nSpinMax;
    unsigned nLastSpins = s_nLastSpins;
    volatile unsigned nJunk = 17;
    for (unsigned i = 0; i < nSpinMax; ++i)
    {
        if (i < nLastSpins / 2 || *pLock != 0)
        {
            // Burns a little time without touching the lock.
            nJunk *= nJunk;
            nJunk *= nJunk;
            nJunk *= nJunk;
            nJunk *= nJunk;
            continue;
        }
        if (InterlockedExchange(pLock, 1) == 0)
        {
            // Spinning worked: spin longer next time.
            s_nLastSpins = i;
            s_nSpinMax = SPIN_HIGH_MAX;
            return;
        }
    }

    // Probably scheduled against the holder: sleep with a growing delay.
    s_nSpinMax = SPIN_LOW_MAX;
    for (int i = 0; ; ++i)
    {
        int nLogNsec = i + 6;
        if (nLogNsec > 27)
        {
            nLogNsec = 27;
        }
        if (InterlockedExchange(pLock, 1) == 0)
        {
            return;
        }
        if (nLogNsec <= 20)
        {
            Sleep(0);
        }
        else
        {
            Sleep(1 << (nLogNsec - 20));
        }
    }
}

void* CPoolAlloc::Allocate(size_t cb)
{
    if (cb > MAX_BYTES)
    {
        return malloc(cb);
    }

    // BUG(LD-040): cb == 0 uses slot 0, which Refill fills with the start of the free region.
    FreeObj* volatile* ppList = s_apFreeList + FreeListIndex(cb);
    CLockGuard guard;
    FreeObj* pResult = *ppList;
    if (pResult == NULL)
    {
        pResult = static_cast<FreeObj*>(Refill(RoundUp(cb)));
    }
    else
    {
        *ppList = pResult->pNext;
    }
    if (pResult != NULL)
    {
        ++s_nAllocCount;
    }
    return pResult;
}

void CPoolAlloc::Deallocate(void* p, size_t cb)
{
    if (cb > MAX_BYTES)
    {
        free(p);
        return;
    }

    FreeObj* volatile* ppList = s_apFreeList + FreeListIndex(cb);
    CLockGuard guard;
    if (--s_nAllocCount == 0)
    {
        // No small block is live any more: give every chunk back and start over.
        FreeObj* pChunk = s_pChunks;
        while (pChunk != NULL)
        {
            FreeObj* pNext = pChunk->pNext;
            free(pChunk);
            pChunk = pNext;
        }
        s_pChunks = NULL;
        for (int i = 1; i <= NFREELISTS; ++i)
        {
            s_apFreeList[i] = NULL;
        }
        s_pStartFree = NULL;
        s_pEndFree = NULL;
        s_cbHeapSize = 0;
    }
    else
    {
        FreeObj* pObj = static_cast<FreeObj*>(p);
        pObj->pNext = *ppList;
        *ppList = pObj;
    }
}

void* CPoolAlloc::Refill(size_t cb)
{
    int nObjs = REFILL_OBJS;
    char* pChunk = ChunkAlloc(cb, nObjs);
    if (nObjs == 1)
    {
        return pChunk;
    }

    // The first object goes to the caller, the others onto the free list.
    FreeObj* pNext = reinterpret_cast<FreeObj*>(pChunk + cb);
    s_apFreeList[FreeListIndex(cb)] = pNext;
    for (int i = 1; ; ++i)
    {
        FreeObj* pCur = pNext;
        pNext = reinterpret_cast<FreeObj*>(reinterpret_cast<char*>(pNext) + cb);
        if (nObjs - 1 == i)
        {
            pCur->pNext = NULL;
            break;
        }
        pCur->pNext = pNext;
    }
    return pChunk;
}

char* CPoolAlloc::ChunkAlloc(size_t cb, int& nObjs)
{
    size_t cbTotal = cb * nObjs;
    size_t cbLeft = s_pEndFree - s_pStartFree;
    while (cbLeft < cbTotal)
    {
        if (cbLeft >= cb)
        {
            // Hand out as many whole objects as are left.
            nObjs = (int)(cbLeft / cb);
            cbTotal = cb * nObjs;
            char* pResult = s_pStartFree;
            s_pStartFree += cbTotal;
            return pResult;
        }

        size_t cbToGet = 2 * cbTotal + RoundUp(s_cbHeapSize >> 4);
        if (cbLeft > 0)
        {
            // Keep the remainder of the old chunk on its free list.
            FreeObj* volatile* ppList = s_apFreeList + FreeListIndex(cbLeft);
            reinterpret_cast<FreeObj*>(s_pStartFree)->pNext = *ppList;
            *ppList = reinterpret_cast<FreeObj*>(s_pStartFree);
        }

        FreeObj* pNewChunk = static_cast<FreeObj*>(malloc(cbToGet + sizeof(FreeObj)));
        s_pStartFree = reinterpret_cast<char*>(pNewChunk);
        char* pStart;
        if (pNewChunk != NULL)
        {
            pNewChunk->pNext = s_pChunks;
            s_pChunks = pNewChunk;
            pStart = reinterpret_cast<char*>(pNewChunk) + sizeof(FreeObj);
        }
        else
        {
            // Out of memory: use a free block of this or a larger class as the new region.
            FreeObj* pFound = NULL;
            size_t cbFound = 0;
            for (size_t i = cb; i <= MAX_BYTES; i += ALIGN)
            {
                FreeObj* volatile* ppList = s_apFreeList + FreeListIndex(i);
                FreeObj* p = *ppList;
                if (p != NULL)
                {
                    *ppList = p->pNext;
                    pFound = p;
                    cbFound = i;
                    break;
                }
            }
            if (pFound != NULL)
            {
                s_pEndFree = reinterpret_cast<char*>(pFound) + cbFound;
                s_pStartFree = reinterpret_cast<char*>(pFound);
                cbLeft = s_pEndFree - s_pStartFree;
                continue;
            }

            s_pEndFree = NULL;
            // BUG(LD-041): this block is not put on the chunk list and NULL is not checked.
            pStart = static_cast<char*>(malloc(cbToGet));
        }
        s_cbHeapSize += cbToGet;
        s_pEndFree = pStart + cbToGet;
        s_pStartFree = pStart;
        cbLeft = s_pEndFree - s_pStartFree;
    }

    char* pResult = s_pStartFree;
    s_pStartFree += cbTotal;
    return pResult;
}
