#include "CPFileManager.h"

#include <string.h>

#include "CAlloc.h"
#include "PackPath.h"

// CPFileManager_Space.cpp: free-space management of the pack container (part of CPFileManager.cpp,
// merged into it before the build). m_freeMap maps an extent size to the positions of the free
// extents of that size; AllocateSpace takes the best fit (the smallest size >= the request) and
// returns the rest. The map is rebuilt from the used extents (CAlloc) when marked dirty or older
// than 10 s; space appended at the end of the file is not entered (WriteRaw grows m_qwFileSize).

// 0x10007893
void CPFileManager::ClearFreeSpaceMap()
{
    m_bFreeMapDirty = TRUE;
    for (std::map<DWORD, std::list<unsigned __int64>*>::iterator it = m_freeMap.begin();
         it != m_freeMap.end(); ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_freeMap.clear();
}

// 0x1000A3AA
void CPFileManager::AddFreeSpace(DWORD cb, unsigned __int64 qwPos)
{
    std::list<unsigned __int64>* pPositions;
    std::map<DWORD, std::list<unsigned __int64>*>::iterator it = m_freeMap.find(cb);
    if (it == m_freeMap.end())
    {
        pPositions = new std::list<unsigned __int64>;
        m_freeMap[cb] = pPositions;
    }
    else
    {
        pPositions = it->second;
    }
    pPositions->push_back(qwPos);
}

// 0x1000AA05
void CPFileManager::EnumerateUsedSpace(CAlloc* pAlloc)
{
    pAlloc->Add(m_qwCurDirPos, PACK_DIR_BLOCK_SIZE, 2);

    // Every entry (also the empty ones) of the current directory, block by block.
    FM_FIND_HANDLE findHandle;
    FM_FIND_DATA findData;
    InitFindHandle(&findHandle, "*.*", &findData);
    while (findHandle.bFound)
    {
        if (findHandle.bChained)
            pAlloc->Add(findHandle.qwBlockStart, PACK_DIR_BLOCK_SIZE, 3);

        if (findData.byType == PACK_OBJ_DIRECTORY)
        {
            if (findData.szName[0] != '.')
            {
                if (SetCurrentDirectory(findData.szName))
                {
                    EnumerateUsedSpace(pAlloc);
                    if (!SetCurrentDirectory(".."))
                    {
                        // "Could not move to the parent folder."
                        const char* pszText = "\xbb\xf3\xc0\xa7 \xc6\xfa\xb4\xf5\xb8\xa6 \xc0\xcc\xb5\xbf \xc7\xcf\xc1\xf6 \xb8\xf8\xc7\xdf\xb4\xd9.";
                        if (m_pfnCallback == NULL || !m_pfnCallback(0, pszText, "false"))
                            MessageBoxA(m_hWnd, pszText, "false", 0);
                    }
                }
                else
                {
                    // "Could not move to the sub folder."
                    const char* pszText = "\xc7\xcf\xc0\xa7 \xc6\xfa\xb4\xf5\xb8\xa6 \xc0\xcc\xb5\xbf \xc7\xcf\xc1\xf6 \xb8\xf8\xc7\xdf\xb4\xd9.";
                    if (m_pfnCallback == NULL || !m_pfnCallback(0, pszText, "false"))
                        MessageBoxA(m_hWnd, pszText, "false", 0);
                }
            }
        }
        else if (findData.byType == PACK_OBJ_FILE && findData.dwSize != 0)
        {
            pAlloc->Add(findData.qwDataPos, findData.dwSize, 4);
        }
        FindNextFile(&findHandle, &findData);
    }
    FindClose(&findHandle);
}

// 0x1000AD2A
int CPFileManager::NewFileId()
{
    do
    {
        if ((DWORD)++m_nNextFileId >= 0x7FFFFFFF)
            m_nNextFileId = 1;
    }
    while (m_openFiles.find(m_nNextFileId) != m_openFiles.end());

    // Only nId is set here; OpenFile fills the rest (the original copies an uninitialised block).
    SOpenFile openFile;
    memset(&openFile, 0, sizeof(openFile));
    openFile.nId = m_nNextFileId;
    m_openFiles[m_nNextFileId] = openFile;
    return m_nNextFileId;
}

// 0x1000AD9D
void CPFileManager::RebuildFreeSpaceMap()
{
    ClearFreeSpaceMap();
    CAutoSavePath savePath(&m_qwCurDirPos);
    CAlloc alloc;
    alloc.Add(0, PACK_ROOT_DIR_POS, 1);     // the header
    ResetDirectory();
    EnumerateUsedSpace(&alloc);
    AlwaysTrue();

    // The gaps between consecutive used extents become free space.
    std::map<unsigned __int64, SAllocExtent>::iterator it = alloc.m_extents.begin();
    if (it != alloc.m_extents.end())
    {
        SAllocExtent prev = it->second;
        for (++it; it != alloc.m_extents.end(); ++it)
        {
            const SAllocExtent next = it->second;
            const unsigned __int64 qwPrevEnd = prev.qwPos + prev.dwSize;
            if ((__int64)qwPrevEnd < (__int64)next.qwPos)
                AddFreeSpace((DWORD)(next.qwPos - qwPrevEnd), qwPrevEnd);
            prev = next;
        }
    }

    m_bFreeMapDirty = FALSE;
    m_dwFreeMapTick = GetTickCount();
}

// 0x1000AEEA
unsigned __int64 CPFileManager::AllocateSpace(DWORD cb)
{
    unsigned __int64 qwPos = m_qwFileSize;
    if (cb == 0)
        return qwPos;

    if (GetTickCount() - m_dwFreeMapTick > 10000)
        m_bFreeMapDirty = TRUE;
    if (m_bFreeMapDirty)
        RebuildFreeSpaceMap();

    std::map<DWORD, std::list<unsigned __int64>*>::iterator it = m_freeMap.lower_bound(cb);
    if (it != m_freeMap.end())
    {
        const DWORD cbFree = it->first;
        std::list<unsigned __int64>* pPositions = it->second;
        qwPos = pPositions->front();
        pPositions->pop_front();
        if (pPositions->empty())
        {
            delete pPositions;
            m_freeMap.erase(it);
        }
        if (cbFree - cb)
            AddFreeSpace(cbFree - cb, qwPos + cb);
    }
    return qwPos;
}

// 0x1000B015
unsigned __int64 CPFileManager::AllocDirEntry(SPackObj* pOut)
{
    unsigned __int64 qwBlockStart = m_qwCurDirPos;
    unsigned __int64 qwCursor = m_qwCurDirPos;
    m_qwIoPos = qwCursor;

    SPackObj obj;
    memset(&obj, 0, sizeof(obj));
    for (;;)
    {
        (this->*m_pfnReadObj)(&obj);
        if (obj.byType == PACK_OBJ_EMPTY)
            break;

        qwCursor += sizeof(SPackObj);
        if ((__int64)(qwCursor - qwBlockStart) >= PACK_DIR_BLOCK_SIZE)
        {
            if (obj.qwNextChain)
            {
                qwBlockStart = obj.qwNextChain;
                qwCursor = obj.qwNextChain;
                m_qwIoPos = qwCursor;
            }
            else
            {
                // Every entry is used: a new zeroed block chained to the last entry.
                const unsigned __int64 qwNewBlock = AllocateSpace(PACK_DIR_BLOCK_SIZE);
                m_qwIoPos = qwCursor - sizeof(SPackObj);
                obj.qwNextChain = qwNewBlock;
                (this->*m_pfnWriteObj)(&obj);

                qwBlockStart = qwNewBlock;
                qwCursor = qwNewBlock;
                m_qwIoPos = qwNewBlock;
                SPackObj empty;
                memset(&empty, 0, sizeof(empty));
                for (int i = 0; i < PACK_DIR_ENTRIES; ++i)
                    (this->*m_pfnWriteObj)(&empty);
                m_qwIoPos = qwNewBlock;
            }
        }
    }

    memcpy(pOut, &obj, sizeof(SPackObj));
    return qwCursor;
}
