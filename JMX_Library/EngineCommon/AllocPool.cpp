#include "EngineCommon/AllocPool.h"

#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <strsafe.h>

#include "BSLib/BSDebug.h"

static const char s_szIMemoryFile[] = "d:\\work2005\\source\\jmx_library\\enginecommon\\IMemory.h";

// The guard bytes behind an object in debug mode (0xADD840).
static const BYTE s_abGuard[16] =
{
    0xCE, 0xCE, 0xCE, 0xCE, 0xCE, 0xCE, 0xCE, 0xCE,
    0xCE, 0xCE, 0xCE, 0xCE, 0xCE, 0xCE, 0xCE, 0xCE
};

// The assert texts are CP949 (Korean), kept byte for byte.
// "Memory overwritten(%s:0x%08X)"
static const char s_szGuardBroken[] =
    "\xB8\xDE\xB8\xF0\xB8\xAE\xB8\xA6 \xB9\xB6\xB0\xBA\xB4\xD9(%s:0x%08X)";
// "Pointer already freed.(%s:0x%08X)\n%s"
static const char s_szAlreadyFreed[] =
    "\xC0\xCC\xB9\xCC \xC7\xD8\xC1\xA6\xB5\xC8 \xC6\xF7\xC0\xCE\xC5\xCD \xC0\xCC\xB4\xD9."
    "(%s:0x%08X)\n%s";
// "Memory overwritten(%s:<flag>.. != <pm>..) near(<arg>.. != <near>..) Header(..) \n%s"
static const char s_szWrongPool[] =
    "\xB8\xDE\xB8\xF0\xB8\xAE \xB9\xB6\xB0\xBA\xB4\xD9(%s:<flag>0x%08X != <pm>0x%08X) "
    "\xB1\xD9\xBB\xE7(<arg>0x%08X != <near>0x%08X) Header(0x%08X) \n%s";
// "Pointer not found in this pool(%s:<flag>.. != <pm>..) near(..) Header(..) \n%s"
static const char s_szNotInPool[] =
    "\xC7\xF6\xC0\xE7 \xC7\xAE\xBF\xA1\xBC\xAD \xC3\xA3\xC0\xBB\xBC\xF6 \xBE\xF8\xB4\xC2 "
    "\xC6\xF7\xC0\xCE\xC5\xCD(%s:<flag>0x%08X != <pm>0x%08X) "
    "\xB1\xD9\xBB\xE7(<arg>0x%08X != <near>0x%08X) Header(0x%08X) \n%s";

// sub_9B26E0. The type name is stored with its most significant byte first ("NVM001" for
// 0x4E564D3030310000), then a terminator at +30.
CAllocPool::CAllocPool(DWORDLONG qwTypeName, int nObjSize, int nGrow)
{
    m_dw04 = 0;
    m_dw08 = 0;
    m_nAlloc = 0;
    m_dw10 = 0;
    m_nObjSize = 0;
    m_nStride = 0;
    m_nGrow = 0;
    m_nObjOffset = 0;
    m_nObjSize2 = 0;
    m_pLastBlock = NULL;
    m_pFirstBlock = NULL;
    m_nBlock = 0;
    m_pFreeTail = NULL;
    m_pFreeHead = NULL;
    m_nFree = 0;
    for (int i = 0; i < 8; ++i)
        m_chTypeName[i] = (char)(BYTE)(qwTypeName >> (56 - 8 * i));
    m_chTypeName[8] = 0;
    if (!m_chTypeName[0] && !BSAssertDialog(244, s_szIMemoryFile, "m_chTypeName[0]"))
        DebugBreak();
    m_nObjSize = nObjSize;
    m_nObjSize2 = nObjSize;
    m_bDebug = FALSE;
    m_nAlloc = 0;
    m_nStride = nObjSize + 8;
    m_nObjOffset = 0;
    m_nGrow = nGrow;
}

// The destructor of CAllocPool and of every CMemPool<T> / CInstPool<T> (0x9ACAA0, 0x9ACB70 ...;
// scalar deleting destructor 0x9B26B0): FreeAll.
CAllocPool::~CAllocPool()
{
    FreeAll();
}

void* CAllocPool::Alloc()
{
    DWORD* pItem = m_pFreeHead;
    if (pItem)
    {
        DWORD dwNext = pItem[0];
        m_pFreeHead = (DWORD*)dwNext;
        if (!dwNext)
            m_pFreeTail = (DWORD*)dwNext;
        --m_nFree;
    }
    else
    {
        Grow();
        pItem = m_pFreeHead;
        if (pItem)
        {
            DWORD dwNext = pItem[0];
            m_pFreeHead = (DWORD*)dwNext;
            if (!dwNext)
                m_pFreeTail = (DWORD*)dwNext;
            --m_nFree;
        }
    }
    ++m_nAlloc;
    pItem[1] = (DWORD)this;
    pItem[0] = 0;
    void* pObj = pItem + 2;
    if (m_bDebug)
        CheckGuard(pObj);
    return pObj;
}

void CAllocPool::Grow()
{
    int nCount = m_nGrow;
    if (nCount == -1)
    {
        if (m_nBlock)
            nCount = m_nBlock > 10 ? 100 : 50;
        else
            nCount = 1;
    }
    DWORD dwBlock = (DWORD)malloc(nCount * m_nStride + 48);
    DWORD* pBlock = (DWORD*)dwBlock;
    pBlock[1] = nCount;
    pBlock[2] = dwBlock - (dwBlock & 0xFFFFFFF0) + 8;
    ++m_nBlock;
    pBlock[0] = 0;
    if (m_pFirstBlock)
        *m_pLastBlock = dwBlock;
    else
        m_pFirstBlock = pBlock;
    m_pLastBlock = pBlock;

    DWORD* pItem = (DWORD*)(pBlock[2] + dwBlock + 16);
    for (; nCount > 0; --nCount)
    {
        pItem[1] = 0;
        if (m_bDebug)
            memset((BYTE*)pItem + m_nObjSize + 8, 0xCE, 16);
        ++m_nFree;
        pItem[0] = 0;
        if (m_pFreeHead)
            *m_pFreeTail = (DWORD)pItem;
        else
            m_pFreeHead = pItem;
        m_pFreeTail = pItem;
        pItem = (DWORD*)((BYTE*)pItem + m_nStride);
    }
}

void CAllocPool::CheckGuard(void* pObj)
{
    if (m_bDebug && memcmp((BYTE*)pObj + m_nObjSize, s_abGuard, 16)
        && !BSAssertDialog(357, s_szIMemoryFile, s_szGuardBroken, m_chTypeName, pObj))
    {
        DebugBreak();
    }
}

BYTE* CAllocPool::FindItem(DWORD** ppBlock, const BYTE* pAddr)
{
    DWORD* pNext = m_pFirstBlock;
    *ppBlock = NULL;
    if (!pNext)
        return 0;
    DWORD* pBlock;
    DWORD nCount;
    for (;;)
    {
        pBlock = pNext;
        bool bAbove = (DWORD)pBlock <= (DWORD)pAddr;
        pNext = (DWORD*)pBlock[0];
        nCount = pBlock[1];
        if (bAbove && (DWORD)pAddr < (DWORD)pBlock + nCount * m_nStride + 48)
            break;
        if (!pNext)
            return 0;
    }
    *ppBlock = pBlock;
    DWORD dwItem = (DWORD)pBlock + pBlock[2] + 16;
    if ((int)nCount <= 0)
        return 0;
    for (int i = 0;;)
    {
        BYTE* pObj = (BYTE*)(m_nObjOffset + dwItem + 8);
        if (dwItem <= (DWORD)pAddr && (DWORD)pAddr < m_nStride + dwItem)
            return pObj;
        ++i;
        dwItem += m_nStride;
        if (i >= (int)nCount)
            return 0;
    }
}

void CAllocPool::CheckFree(void* pObj)
{
    DWORD* pItem = (DWORD*)pObj - 2;
    CAllocPool* pOwner = (CAllocPool*)pItem[1];
    if (pOwner != this)
    {
        char szDump[200];
        if (pOwner)
        {
            DWORD* pBlock;
            BYTE* pNear = FindItem(&pBlock, (const BYTE*)pItem);
            if (pNear)
            {
                DumpMemory(pNear, szDump, 200, "original memory dump\n", m_nObjSize);
                if (!BSAssertDialog(461, s_szIMemoryFile, s_szWrongPool, m_chTypeName, pItem[1],
                                    this, pObj, pNear, pBlock, szDump))
                {
                    __debugbreak();
                }
            }
            else
            {
                DumpMemory((const BYTE*)pObj, szDump, 200, "arg buff memory dump\n",
                           m_nObjSize);
                if (!BSAssertDialog(466, s_szIMemoryFile, s_szNotInPool, m_chTypeName,
                                    pItem[1], this, pObj, 0, pBlock, szDump))
                {
                    __debugbreak();
                }
            }
        }
        else
        {
            DumpMemory((const BYTE*)pObj, szDump, 200, "memory dump\n", m_nObjSize);
            if (!BSAssertDialog(451, s_szIMemoryFile, s_szAlreadyFreed, m_chTypeName, pObj,
                                szDump))
            {
                DebugBreak();
            }
        }
    }
    if (m_bDebug)
        CheckGuard(pObj);
}

// The texts of CInstPool<T>::Free (0xB43138 / 0xB43190): as above without the "<flag>" part.
// "Memory overwritten(%s:<pm>..) near(<arg>.. != <near>..) Header(..) \n%s"
static const char s_szInstWrongPool[] =
    "\xB8\xDE\xB8\xF0\xB8\xAE \xB9\xB6\xB0\xBA\xB4\xD9(%s:<pm>0x%08X) "
    "\xB1\xD9\xBB\xE7(<arg>0x%08X != <near>0x%08X) Header(0x%08X) \n%s";
// "Pointer not found in this pool(%s:<pm>..) near(..) Header(..) \n%s"
static const char s_szInstNotInPool[] =
    "\xC7\xF6\xC0\xE7 \xC7\xAE\xBF\xA1\xBC\xAD \xC3\xA3\xC0\xBB\xBC\xF6 \xBE\xF8\xB4\xC2 "
    "\xC6\xF7\xC0\xCE\xC5\xCD(%s:<pm>0x%08X) "
    "\xB1\xD9\xBB\xE7(<arg>0x%08X != <near>0x%08X) Header(0x%08X) \n%s";

// Inline in CInstPool<T>::Free (0x98E9A0). The item (12-byte header) is searched in the blocks.
void CAllocPool::ReportBadInstanceFree(void* pObj, int nObjSize)
{
    BYTE* pItem = (BYTE*)pObj - 12;
    char szDump[200];
    BOOL bOk;
    if (pItem[4] == 0)
    {
        DumpMemory((const BYTE*)pObj, szDump, 200, "memory dump\n", nObjSize);
        bOk = BSAssertDialog(783, s_szIMemoryFile, s_szAlreadyFreed, m_chTypeName, pObj, szDump);
    }
    else
    {
        DWORD* pBlock;
        BYTE* pNear = FindItem(&pBlock, pItem);
        if (pNear)
        {
            DumpMemory(pNear, szDump, 200, "original memory dump\n", nObjSize);
            bOk = BSAssertDialog(793, s_szIMemoryFile, s_szInstWrongPool, m_chTypeName, this,
                                 pObj, pNear, pBlock, szDump);
        }
        else
        {
            DumpMemory((const BYTE*)pObj, szDump, 200, "arg buff memory dump\n", nObjSize);
            bOk = BSAssertDialog(798, s_szIMemoryFile, s_szInstNotInPool, m_chTypeName, this,
                                 pObj, 0, pBlock, szDump);
        }
    }
    if (!bOk)
        DebugBreak();
}

void CAllocPool::FreeAll()
{
    DWORD* pBlock = m_pFirstBlock;
    while (pBlock)
    {
        DWORD* pFree = pBlock;
        pBlock = (DWORD*)pBlock[0];
        free(pFree);
    }
    m_pLastBlock = NULL;
    m_pFirstBlock = NULL;
    m_nBlock = 0;
    m_pFreeTail = NULL;
    m_pFreeHead = NULL;
    m_nFree = 0;
    m_nAlloc = 0;
    m_dw08 = 0;
}

void CAllocPool::PushFree(void* pObj)
{
    *(DWORD*)pObj = 0xFEEEFEEE;
    DWORD* pItem = (DWORD*)pObj - 2;
    pItem[1] = 0;
    ++m_nFree;
    pItem[0] = 0;
    if (m_pFreeHead)
        *m_pFreeTail = (DWORD)pItem;
    else
        m_pFreeHead = pItem;
    m_pFreeTail = pItem;
    if (--m_nAlloc == 0)
        FreeAll();
}

// Inline in sub_9AE300 (CInstPool<T>::~CInstPool): PushFree without the poisoning.
void CAllocPool::ReleaseItem(void* pObj)
{
    DWORD* pItem = (DWORD*)pObj - 2;
    pItem[1] = 0;
    ++m_nFree;
    pItem[0] = 0;
    if (m_pFreeHead)
        *m_pFreeTail = (DWORD)pItem;
    else
        m_pFreeHead = pItem;
    m_pFreeTail = pItem;
    if (--m_nAlloc == 0)
        FreeAll();
}

void CAllocPool::DumpMemory(const BYTE* pData, char* pszOut, size_t cchOut,
                            const char* pszHeader, int nCount)
{
    if (cchOut >= STRSAFE_MAX_CCH)
        return;
    if (pszHeader)
    {
        if (strlen(pszHeader) + 1 > cchOut)
        {
            *pszOut = 0;
            return;
        }
        StringCchCopyA(pszOut, cchOut, pszHeader);
    }
    else
    {
        *pszOut = 0;
    }
    for (int i = 0; i < nCount; ++i)
    {
        char szByte[128];
        sprintf_s(szByte, 0x80, " %02X", pData[i]);
        if (i % 16 == 15)
            StringCchCatA(szByte, 0x80, "\n");
        if (strlen(szByte) + strlen(pszOut) + 1 > cchOut)
            break;
        StringCchCatA(pszOut, cchOut, szByte);
    }
}
