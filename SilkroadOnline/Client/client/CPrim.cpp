#include "CPrim.h"
#include <string.h>   // memmove_s

// Foreign callees, resolved through the sro_client coverage index. None of the owning classes is
// ported yet, so each is declared as a named typed extern at its original address (house style). The
// signatures match the call-site decompilation; this translation unit compiles into the client lib
// (no link here), the real symbols resolve at the final client link.
extern void* CPoolAlloc_Deallocate(void* pBlock, unsigned int nBytes);   // 0x402AE0 CPoolAlloc::Deallocate
extern void  CAllocPool_CheckFree(void* pNode);                          // 0x4256E0 CAllocPool::CheckFree
extern int   CAllocPool_FreeAll(int a1);                                 // 0x425670 CAllocPool::FreeAll
extern void  CJArchiveFm_Refill(void* pLoader, unsigned int nNeed);      // 0x40EBA0 CJArchiveFm::Refill
extern void  CJArchiveFm_Write(void* pArchive, const void* pBuf, unsigned int nLen); // 0x40EE60 CJArchiveFm::Write
extern void* StringReplace(void* pStr, const void* pSrc, unsigned int nPos, unsigned int nLen); // 0x425BF0 basic_string::replace
extern int   PrimElement_GetType(void* pNode);                           // 0xBC4990 node->+0x04 format word
extern int*  AllocElements(size_t nCount);                               // 0xBC5F40 pooled vector<int> allocate
extern int*  AllocElementsGrow(size_t nCount);                           // 0xBC5FE0 pooled vector<int> allocate (grow path)
extern void  ThrowVectorTooLong();                                       // 0xBC65C0 throw length_error("vector<T> too long")
extern void  ThrowVectorTooLongGrow();                                   // 0xBC6640 throw length_error (grow path copy)
extern int   CreatePrimFormat0(int format, int a2);                      // 0xBC52B0
extern int   CreatePrimFormat1(int format, int a2);                      // 0xBC5320
extern int   CreatePrimFormat2(int format, int a2);                      // 0xBC5390

// Per-format child-node pools (globals at 0x1113208 / 0x1113260 / 0x11132B8). Only their addresses
// are taken; the layout accessed is the AllocPool view below.
extern char g_PrimNodePool0;   // 0x1113208
extern char g_PrimNodePool1;   // 0x1113260
extern char g_PrimNodePool2;   // 0x11132B8

extern "C" size_t __cdecl _mbstrlen(const char* s);   // 0xCC8378

namespace {

// Pool fields touched by the node-return helpers (offsets from the pool base).
struct AllocPool
{
    BYTE  _pad00[0x0C];
    int   liveCount;     // +0x0C  outstanding-allocation count (pool is freed when it drops to 0)
    BYTE  _pad10[0x34];  // +0x10..+0x43
    void* freeHead;      // +0x44  first node on the free list
    void* freeTail;      // +0x48  last node on the free list (its link slot receives the next node)
    int   freedCount;    // +0x4C  running count of returned nodes
};
C_ASSERT(offsetof(AllocPool, liveCount)  == 0x0C);
C_ASSERT(offsetof(AllocPool, freeHead)   == 0x44);
C_ASSERT(offsetof(AllocPool, freeTail)   == 0x48);
C_ASSERT(offsetof(AllocPool, freedCount) == 0x4C);

// Loader/stream view used by CheckFileSignature.
struct PrimLoader
{
    DWORD  _reserved00;
    void** reader;              // +0x04  reader object ([0] is its vtable)
    void*  context;             // +0x08  reader context handle
    BYTE   _reserved0C[0x14];   // +0x0C..+0x1F
    int*   cursor;              // +0x20  stream read cursor
    DWORD  streamEnd;           // +0x24  stream end address
};
C_ASSERT(offsetof(PrimLoader, reader)    == 0x04);
C_ASSERT(offsetof(PrimLoader, cursor)    == 0x20);
C_ASSERT(offsetof(PrimLoader, streamEnd) == 0x24);

// Reproduce the original's in-word signature byte-swap exactly (bit-for-bit).
inline DWORD SwapSignature(DWORD x)
{
    return (((x << 16) | (x & 0xFF00)) << 8) | (((x >> 16) | (x & 0xFF0000)) >> 8);
}

// Shared body of the three identical node-return copies (0xBC5BE0 / 0xBC5CE0 / 0xBC5DE0).
int* ReleaseNodeToPool(void* pPool, void*** pNode)
{
    AllocPool* pool = (AllocPool*)pPool;

    CAllocPool_CheckFree(pNode);                        // validate the block against the pool

    typedef void (__thiscall* FnNodeDtor)(void*, int);
    ((FnNodeDtor)(**pNode))(pNode, 0);                  // node's non-deleting destructor (flags 0)

    *pNode = (void**)0xFEEDFEEE;                        // free-list poison marker (-17891602)

    int* header = (int*)pNode - 2;                      // 2-dword allocation header precedes the node
    header[1] = 0;
    ++pool->freedCount;
    header[0] = 0;
    if (pool->freeHead)
        *(int**)pool->freeTail = header;                // link onto the current tail
    else
        pool->freeHead = header;
    pool->freeTail = header;

    if (pool->liveCount-- == 1)                         // last live node: release the whole pool
        return (int*)CAllocPool_FreeAll(0);
    return header;
}

} // namespace

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xBC6A00
CPrim::CPrim()
{
    // vptr installed by the compiler. Store order matches the original: name cap/len/buffer, the three
    // element-vector pointers, then m_formatType and m_dw04. The two proxy words are left untouched.
    m_name_cap = 15;
    m_name_len = 0;
    m_name_buf[0] = 0;
    m_elements.first = 0;
    m_elements.last  = 0;
    m_elements.end   = 0;
    m_formatType = 0xFFFF;
    m_dw04 = 0;
}

// 0xBC63F0 (scalar deleting destructor thunk 0xBC64A0)
CPrim::~CPrim()
{
    // The vftable reinstall at entry and the trailing IPrim-vptr store are the compiler-emitted base
    // destructor sequence. EAX in the original is the last sized-deallocator residue; a direct destructor
    // call discards it (the scalar deleting thunk sets EAX = this), so it is not reproduced.
    ClearElements();
    if (m_elements.first)
        CPoolAlloc_Deallocate(m_elements.first,
                              (unsigned int)((char*)m_elements.end - (char*)m_elements.first));
    m_elements.first = 0;
    m_elements.last  = 0;
    m_elements.end   = 0;
    if (m_name_cap >= 0x10)
        CPoolAlloc_Deallocate(*(void**)m_name_buf, m_name_cap + 1);
    m_name_cap = 15;
    m_name_len = 0;
    m_name_buf[0] = 0;
}

// ------------------------------------------------------------------------------------------------
// Virtuals
// ------------------------------------------------------------------------------------------------

// 0xBC65A0 (vtable slot 1)
int CPrim::OnQueryName(void* pNarrowString, int /*a2*/)
{
    // Assign the empty string into the narrow string handed in (the base has no name) and accept.
    StringReplace(pNarrowString, 0, 0, (unsigned int)-1);
    return 1;
}

// 0xBC6320 (vtable slot 2)
void CPrim::ClearElements()
{
    for (int* it = m_elements.first; it != m_elements.last; ++it)
        ReleaseElement(*it);
    // The original then runs an erase of [first,last) whose move count is 0; it only collapses the
    // live range to the front (capacity is kept).
    m_elements.last = m_elements.first;
}

// 0xBC64C0 (vtable slot 3)
int CPrim::WriteNameToArchive(void* pArchive, int /*a2*/)
{
    // Write the name's mbcs length (4 bytes) followed by its bytes. The original first materializes a
    // throwaway std::string copy of the name via GetName()+assign; that copy is behaviourally inert, so
    // it is dropped and the name is read in place.
    const char* name = (m_name_cap >= 0x10) ? *(const char**)m_name_buf : m_name_buf;
    size_t length = _mbstrlen(name);
    CJArchiveFm_Write(pArchive, &length, 4);
    CJArchiveFm_Write(pArchive, name, (unsigned int)length);
    return 1;
}

// 0xBC4A80 (vtable slot 4)
int CPrim::OnValidate(int /*a1*/, int /*a2*/)
{
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Header verification
// ------------------------------------------------------------------------------------------------

// 0xBC5690
bool CPrim::CheckFileSignature(void* pLoader)
{
    PrimLoader* ldr = (PrimLoader*)pLoader;

    char path[1024];
    void** readerObj  = ldr->reader;
    void** readerVtbl = (void**)readerObj[0];
    typedef void (__thiscall* FnGetPath)(void*, void*, char*, int);
    typedef int  (__thiscall* FnRemaining)(void*, void*, int);
    ((FnGetPath)readerVtbl[34])(readerObj, ldr->context, path, 1024);          // reader vtable +0x88
    if ((unsigned int)((FnRemaining)readerVtbl[35])(readerObj, ldr->context, 0) < 0xC)
        return false;                                                          // fewer than 12 header bytes

    if ((DWORD)(ldr->cursor) + 12 > ldr->streamEnd)
        CJArchiveFm_Refill(pLoader, (DWORD)(ldr->cursor) + 12 - ldr->streamEnd);

    int* src = ldr->cursor;
    DWORD signature = (DWORD)src[1];
    DWORD version   = (DWORD)src[2];
    ldr->cursor = src + 3;

    DWORD wantSignature, wantVersion;
    switch (m_formatType & 0xFFFF)
    {
    case 0: wantSignature = 0x424D5420; wantVersion = 0x30313032; break;
    case 1: wantSignature = 0x424D5320; wantVersion = 0x30313130; break;
    case 2: wantSignature = 0x42534B20; wantVersion = 0x30313031; break;
    case 3: wantSignature = 0x42414E20; wantVersion = 0x30313032; break;
    default:
        return true;   // base 0xFFFF: no format bound, always accepts
    }

    // BUG(CL-PRIM-VER): on a signature or version mismatch the original pops a BSAssertDialog and
    // __debugbreak per format (objengine\Prim.cpp lines 191/207/217/227/237/248), and the version path
    // first calls ReadBigEndianField(header). In retail those dialogs are suppressed; the net result is
    // the pass/fail returned here, so the assert side effects are not reproduced.
    return SwapSignature(signature) == wantSignature
        && SwapSignature(version)   == wantVersion;
}

// ------------------------------------------------------------------------------------------------
// Free dispatch helpers (Prim.obj, index owner = CPrim)
// ------------------------------------------------------------------------------------------------

// 0xBC60E0
int CPrim::ReleaseElement(int hElement)
{
    void* node = (void*)hElement;
    int format = PrimElement_GetType(node);
    switch (format)
    {
    case 0: return (int)ReturnToNodePool0(&g_PrimNodePool0, (void***)node);
    case 1: return (int)ReturnToNodePool1(&g_PrimNodePool1, (void***)node);
    case 2: return (int)ReturnToNodePool2(&g_PrimNodePool2, (void***)node);
    default:
        if (node)
        {
            typedef int (__thiscall* FnDeletingDtor)(void*, int);
            return ((FnDeletingDtor)(*(void***)node)[0])(node, 1);   // virtual scalar-deleting destructor
        }
        return format - 2;   // residue of the original's (type-1-1) fallthrough
    }
}

// 0xBC5650
int CPrim::CreatePrimByFormat(int format, int a2)
{
    switch ((short)format)
    {
    case 0: return CreatePrimFormat0(format, a2);
    case 1: return CreatePrimFormat1(format, a2);
    case 2: return CreatePrimFormat2(format, a2);
    default: return 0;
    }
}

// 0xBC5BE0 / 0xBC5CE0 / 0xBC5DE0
int* CPrim::ReturnToNodePool0(void* pPool, void*** pNode) { return ReleaseNodeToPool(pPool, pNode); }
int* CPrim::ReturnToNodePool1(void* pPool, void*** pNode) { return ReleaseNodeToPool(pPool, pNode); }
int* CPrim::ReturnToNodePool2(void* pPool, void*** pNode) { return ReleaseNodeToPool(pPool, pNode); }

// 0x446D50
int CPrim::ReadBigEndianField(int pHeader)
{
    // Byte-level big-endian decode of the 32-bit field at +0x08 (byte arithmetic is inherent here).
    unsigned int  w   = *(const unsigned int*)(pHeader + 8);
    unsigned char b9  = *(const unsigned char*)(pHeader + 9);
    unsigned char b10 = *(const unsigned char*)(pHeader + 10);
    return (int)((w >> 24) | ((b10 | (((w << 8) | b9) << 8)) << 8));
}

// ------------------------------------------------------------------------------------------------
// Hand-ported std::vector<int> template instantiations (Prim.obj)
// ------------------------------------------------------------------------------------------------

// 0xBC68E0
int* CPrim::InitElementVector(ElementVector* vec)
{
    vec->first = 0;
    vec->last  = 0;
    vec->end   = 0;
    return (int*)vec;
}

// 0xBC6980 (emitted duplicate of InitElementVector)
int* CPrim::InitElementVectorDup(ElementVector* vec)
{
    vec->first = 0;
    vec->last  = 0;
    vec->end   = 0;
    return (int*)vec;
}

// 0xBC66C0
bool CPrim::AllocateElements(ElementVector* vec, size_t count)
{
    vec->first = 0;
    vec->last  = 0;
    vec->end   = 0;
    if (!count)
        return false;
    if (count > 0x3FFFFFFF)
        ThrowVectorTooLong();
    int* buf = AllocElements(count);
    vec->first = buf;
    vec->last  = buf;
    vec->end   = buf + count;
    return true;
}

// 0xBC55A0
int* CPrim::FillRange(int* first, int* last, const int* value)
{
    for (; first != last; ++first)
        *first = *value;
    return first;
}

// 0xBC63C0
int* CPrim::FillN(int* dst, int count, const int* value)
{
    int* p = dst;
    for (int n = count; n; --n)
        *p++ = *value;
    return dst + count;
}

// 0xBC62B0
int* CPrim::CopyBlock(int* source, int* sourceEnd, int* dst)
{
    int n = (int)(sourceEnd - source);
    if (n)
        memmove_s(dst, 4 * (size_t)n, source, 4 * (size_t)n);
    return dst + n;
}

// 0xBC55C0
int* CPrim::MoveBlockToEnd(int* source, int* sourceEnd, int* dstEnd)
{
    int  n   = (int)(sourceEnd - source);
    int* dst = dstEnd - n;
    if (n > 0)
        memmove_s(dst, 4 * (size_t)n, source, 4 * (size_t)n);
    return dst;
}

// 0xBC6130
int CPrim::RemoveFirstMatch(ElementVector* vec, int value)
{
    // The vector lives inside a host object (at host+0x1C in the original callers); the proxy/first/last
    // layout is identical to ElementVector. The original's checked-iterator guards are debug-only secure
    // SCL asserts and are dropped.
    for (int* cur = vec->first; cur != vec->last; ++cur)
    {
        if (*cur == value)
        {
            int tail = (int)(vec->last - (cur + 1));
            if (tail > 0)
                memmove_s(cur, 4 * (size_t)tail, cur + 1, 4 * (size_t)tail);
            --vec->last;
            break;
        }
    }
    return vec->first ? (int)(vec->last - vec->first) : 0;
}

// 0xBC6200
int* CPrim::EraseToFront(ElementVector* vec)
{
    // The original erases the entire live range [first,last) through the erase helper 0xBC5EA0; because
    // the move source is `last`, nothing is relocated and the range simply collapses to the front.
    vec->last = vec->first;
    return vec->first;
}

// 0xBC6710
int* CPrim::InsertN(ElementVector* vec, int* /*posArg*/, int* source, unsigned int count, int* pValue)
{
    int* result = pValue;
    int  value  = *pValue;
    int* first  = vec->first;
    unsigned int capacity = first ? (unsigned int)(vec->end - first) : 0;

    if (count)
    {
        int used = first ? (int)(vec->last - first) : 0;
        if (0x3FFFFFFF - used < (int)count)
            ThrowVectorTooLongGrow();
        used = first ? (int)(vec->last - first) : 0;

        if (capacity >= count + (unsigned int)used)
        {
            int* last = vec->last;
            if ((int)(last - source) >= (int)count)
            {
                // Enough elements after the insertion point: shift the tail up by `count`.
                int* shiftFrom = last - count;
                vec->last = CopyBlock(last - count, last, last);
                MoveBlockToEnd(source, shiftFrom, last);
                return FillRange(source, source + count, &value);
            }
            else
            {
                CopyBlock(source, last, source + count);
                FillN(vec->last, (int)count - (int)(vec->last - source), &value);
                vec->last += count;
                return FillRange(source, vec->last - count, &value);
            }
        }
        else
        {
            // Reallocate with 1.5x growth (clamped to the required size).
            unsigned int grow = (0x3FFFFFFF - (capacity >> 1) >= capacity)
                                    ? (capacity >> 1) + capacity : 0;
            int used2 = first ? (int)(vec->last - first) : 0;
            if (grow < count + (unsigned int)used2)
                grow = count + used2;

            int* newBuf   = AllocElementsGrow(grow);
            int* afterOld = CopyBlock(vec->first, source, newBuf);       // head
            int* afterNew = FillN(afterOld, count, &value);             // inserted copies
            CopyBlock(source, vec->last, afterNew);                     // tail

            int newUsed = (vec->first ? (int)(vec->last - vec->first) : 0) + count;
            if (vec->first)
                CPoolAlloc_Deallocate(vec->first,
                                      (unsigned int)((char*)vec->end - (char*)vec->first));
            result     = newBuf + grow;
            vec->first = newBuf;
            vec->end   = newBuf + grow;
            vec->last  = newBuf + newUsed;
        }
    }
    return result;
}

// 0xBC68F0
unsigned int** CPrim::InsertOne(ElementVector* vec, unsigned int** pOutIter, int* pos,
                                int* value, int* a5)
{
    int index = 0;
    if (vec->first && (vec->last - vec->first) != 0)
        index = (int)(value - vec->first);

    InsertN(vec, pos, value, 1u, a5);

    pOutIter[1] = (unsigned int*)(vec->first + index);
    pOutIter[0] = (unsigned int*)vec;
    return pOutIter;
}
