#include "CPFileManager.h"

#include <stdlib.h>
#include <string.h>

#include "FMExePath.h"
#include "FMInfo.h"
#include "PackPath.h"

// CPFileManager.cpp: the pack container itself (create / open / close, header, entry I/O through
// the page cache), the directory and find members and the small IFileManager slots. The message
// texts are the original cp949 bytes (Korean), written as escapes; the comments give the English.
// Every error is first offered to m_pfnCallback (nType 1 = error message, 0 = assertion); when
// there is no callback or it returns 0 a MessageBoxA owned by m_hWnd shows it.

// 0x1000BAF0
CPFileManager::CPFileManager()
{
    // m_qwCurDirPos, m_qwIoPos, m_qwFileSize, m_bFreeMapDirty, m_dwFreeMapTick and the entry
    // reader / writer stay uninitialised as in the original: CreateContainer / OpenContainer set
    // them before any use.
    m_pInfo = NULL;
    InitExePath();
    m_hFile = INVALID_HANDLE_VALUE;
    m_bWritable = 0;
    m_bWriteFileOpen = 0;
    m_pfnCallback = NULL;
    m_nNextFileId = 0;
    m_openFiles.clear();
    m_cache.m_pOwner = this;
    m_cache.SetLimit(10);
    m_hWnd = NULL;
    m_bLocked = 0;
}

// 0x1000BBB1 (FLIRT-misnamed ~SchedulerBase); scalar deleting destructor 0x1000BCA8 (slot 55).
CPFileManager::~CPFileManager()
{
    CloseContainer();
}

// 0x10003B31
int CPFileManager::GetType()
{
    return 1;
}

// 0x10003FED
BOOL CPFileManager::SetConfig(int nKey, int nValue)
{
    if (nKey != 1)
        return FALSE;
    m_cache.SetLimit(nValue);
    return TRUE;
}

// 0x1000400D
BOOL CPFileManager::GetConfig(int nKey, int* pnValue)
{
    if (nKey != 1)
        return FALSE;
    *pnValue = m_cache.m_nLimit;
    return TRUE;
}

// 0x10005BD6
BOOL CPFileManager::CreateContainer(const char* pszName, const char* pszKey)
{
    CloseContainer();
    m_hFile = ::CreateFileA(pszName, GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                            FILE_FLAG_RANDOM_ACCESS | FILE_ATTRIBUTE_ARCHIVE, NULL);
    if (m_hFile == INVALID_HANDLE_VALUE)
    {
        // "The pack file cannot be created."
        const char* pszText = "\xc6\xd1 \xc6\xc4\xc0\xcf\xc0\xbb \xb8\xb8\xb5\xe9\xbc\xf6 \xbe\xf8\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "", 0);
        return FALSE;
    }
    WriteNewHeader(pszKey);
    m_pInfo = RegisterFMInfo(pszName);
    m_bWritable = 1;
    m_bWriteFileOpen = 0;
    return TRUE;
}

// 0x10005C7A
BOOL CPFileManager::OpenContainer(const char* pszName, const char* pszKey, BYTE nMode)
{
    CloseContainer();
    if (nMode)
        m_hFile = ::CreateFileA(pszName, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                                FILE_FLAG_RANDOM_ACCESS | FILE_ATTRIBUTE_ARCHIVE, NULL);
    else
        m_hFile = ::CreateFileA(pszName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                FILE_FLAG_RANDOM_ACCESS | FILE_ATTRIBUTE_ARCHIVE, NULL);
    if (m_hFile == INVALID_HANDLE_VALUE)
    {
        // "The pack file cannot be opened." (the box caption is the container name)
        const char* pszText = "\xc6\xd1 \xc6\xc4\xc0\xcf\xc0\xbb \xbf\xad\xbc\xf6 \xbe\xf8\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, pszName, 0);
        return FALSE;
    }
    m_pInfo = RegisterFMInfo(pszName);
    if (!ReadHeader(pszKey))
    {
        CloseContainer();
        return FALSE;
    }
    m_bWritable = nMode;
    m_bWriteFileOpen = 0;
    return TRUE;
}

// 0x1000B1F2
BOOL CPFileManager::CloseContainer()
{
    ClearFreeSpaceMap();
    CloseAllFiles();
    m_cache.Clear();
    if (m_hFile != INVALID_HANDLE_VALUE)
    {
        UnregisterFMInfo(m_pInfo);
        m_pInfo = NULL;
        ::CloseHandle(m_hFile);
    }
    m_hFile = INVALID_HANDLE_VALUE;
    m_bLocked = 0;
    m_lockCache.clear();
    m_qwFileSize = 0;
    return TRUE;
}

// 0x1000402A
BOOL CPFileManager::IsOpen()
{
    return m_hFile != INVALID_HANDLE_VALUE;
}

// 0x10004037
const char* CPFileManager::GetExeDirectory()
{
    return g_szExeDir;
}

// 0x1000403D
const char* CPFileManager::GetExeFileName()
{
    return g_szExeName;
}

// 0x10004043
LARGE_INTEGER* CPFileManager::GetCurrentDirectoryPos(LARGE_INTEGER* pPos)
{
    pPos->QuadPart = m_qwCurDirPos;
    return pPos;
}

// 0x1000405B
BOOL CPFileManager::SetCurrentDirectoryPos(LARGE_INTEGER pos)
{
    m_qwCurDirPos = pos.QuadPart;
    return TRUE;
}

// 0x1000B899
BOOL CPFileManager::CreateDirectory(const char* pszName)
{
    if (!m_bWritable)
    {
        // "Opened in read mode: CreateDirectory is not possible."
        const char* pszText = "\xc0\xd0\xb1\xe2 \xb8\xf0\xb5\xe5\xb7\xce \xbf\xc0\xc7\xc2 \xc7\xcf\xb8\xe9 CreateDirectory \xc7\xd2\xbc\xf6 \xbe\xf8\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "", 0);
        return FALSE;
    }
    if (strlen(pszName) >= PACK_NAME_MAX)
        return FALSE;
    if (pszName[0] == '.')
    {
        // ". characters cannot make a folder."
        const char* pszText = ". \xb9\xae\xc0\xda\xb4\xc2 \xc6\xfa\xb4\xf5 \xb8\xb8\xb5\xe9\xbc\xf6 \xbe\xf8\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "", 0);
        return FALSE;
    }

    FM_FIND_HANDLE findHandle;
    FM_FIND_DATA findData;
    FindFirstFile(&findHandle, pszName, &findData);
    FindClose(&findHandle);
    if (findHandle.bFound)
    {
        // "A folder of the same name already exists."
        const char* pszText = "\xb0\xb0\xc0\xba \xc0\xcc\xb8\xa7\xc0\xc7 \xc6\xfa\xb4\xf5\xb0\xa1 \xc0\xcc\xb9\xcc \xc1\xb8\xc0\xe7 \xc7\xd1\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "", 0);
        return FALSE;
    }

    // The free entry keeps its qwNextChain (it may be the last entry of its block).
    SPackObj obj;
    memset(&obj, 0, sizeof(obj));
    const unsigned __int64 qwEntryPos = AllocDirEntry(&obj);
    if (qwEntryPos == 0)
        return FALSE;

    FILETIME ftNow;
    GetSystemTimeAsFileTime(&ftNow);
    obj.ftCreate = ftNow;
    obj.ftModify = ftNow;
    obj.byType = PACK_OBJ_DIRECTORY;
    const unsigned __int64 qwBlockPos = AllocateSpace(PACK_DIR_BLOCK_SIZE);
    strcpy(obj.szName, pszName);
    m_qwIoPos = qwEntryPos;
    obj.qwPos = qwBlockPos;
    (this->*m_pfnWriteObj)(&obj);

    // The new block: ".", ".." and 18 empty entries.
    obj.qwNextChain = 0;
    m_qwIoPos = qwBlockPos;
    strcpy(obj.szName, ".");
    obj.qwPos = qwBlockPos;
    (this->*m_pfnWriteObj)(&obj);
    strcpy(obj.szName, "..");
    obj.qwPos = m_qwCurDirPos;
    (this->*m_pfnWriteObj)(&obj);
    memset(&obj, 0, sizeof(obj));
    for (int i = 0; i < PACK_DIR_ENTRIES - 2; ++i)
        (this->*m_pfnWriteObj)(&obj);
    return TRUE;
}

// 0x10005D3B
BOOL CPFileManager::RemoveDirectory(const char* pszName)
{
    if (!m_bWritable)
    {
        // "Opened in write mode... RemoveDirectory is not possible." (sic: shown for read mode)
        const char* pszText = "\xbe\xb2\xb1\xe2 \xb8\xf0\xb5\xe5\xb7\xce \xbf\xc0\xc7\xc2 \xc7\xcf\xb8\xe9 RemoveDirectory \xc7\xd2\xbc\xf6 \xbe\xf8\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "", 0);
        return FALSE;
    }
    if (pszName[0] == '.')
        return FALSE;

    CAutoSavePath savePath(&m_qwCurDirPos);
    if (strcmp("*.*", pszName) == 0)
        return DeleteDirectoryContents();

    FM_FIND_HANDLE findHandle;
    FM_FIND_DATA findData;
    FindFirstFile(&findHandle, pszName, &findData);
    FindClose(&findHandle);
    if (!findHandle.bFound)
    {
        // "Tried to remove a folder that does not exist."
        const char* pszText = "\xc1\xb8\xc0\xe7 \xc7\xcf\xc1\xf6 \xbe\xca\xb4\xc2 \xc6\xfa\xb4\xf5\xb8\xa6 \xc1\xf6\xbf\xef\xb7\xc1\xb0\xed \xbd\xc3\xb5\xb5 \xc7\xdf\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "", 0);
        return FALSE;
    }
    if (!SetCurrentDirectory(pszName))
    {
        // "Moving into the sub folder failed."
        const char* pszText = "\xc7\xcf\xc0\xa7 \xc6\xfa\xb4\xf5\xb7\xce \xc0\xcc\xb5\xbf \xbd\xc7\xc6\xd0.";
        if (m_pfnCallback == NULL || !m_pfnCallback(0, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "false", 0);
        return FALSE;
    }

    const BOOL bResult = DeleteDirectoryContents();
    if (bResult == TRUE)
    {
        // The directory's entry cleared; its blocks are not returned to the free-space map.
        SPackObj obj;
        memset(&obj, 0, sizeof(obj));
        m_qwIoPos = findData.qwEntryPos;
        (this->*m_pfnReadObj)(&obj);
        const unsigned __int64 qwNextChain = obj.qwNextChain;
        memset(&obj, 0, sizeof(obj));
        obj.qwNextChain = qwNextChain;
        m_qwIoPos = findData.qwEntryPos;
        (this->*m_pfnWriteObj)(&obj);
    }
    return bResult;
}

// 0x10004075
BOOL CPFileManager::ResetDirectory()
{
    m_qwCurDirPos = PACK_ROOT_DIR_POS;
    return TRUE;
}

// 0x1000408A
BOOL CPFileManager::SetCurrentDirectory(const char* pszName)
{
    if (m_bLocked)
    {
        // "Folder LOCK is not set but SetCurrentDirectory was tried." (sic: shown while locked)
        const char* pszText = "\xc6\xfa\xb4\xf5 LOCK \xc0\xcc \xb0\xc9\xb7\xc1 \xc0\xd6\xc1\xf6 \xbe\xca\xb4\xc2\xb5\xa5 SetCurrentDirectory \xbd\xc3\xb5\xb5 \xc7\xdf\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "", 0);
        return FALSE;
    }

    const unsigned __int64 qwSavedPos = m_qwCurDirPos;
    const char* pszRest = pszName;
    char szToken[MAX_PATH];
    for (;;)
    {
        NextPathToken(&pszRest, szToken);
        if (strlen(pszRest) == 0 && strlen(szToken) == 0)
            return TRUE;
        if (strlen(szToken) == 0)
            continue;
        if (_stricmp("Z:\\", szToken) == 0)
        {
            m_qwCurDirPos = PACK_ROOT_DIR_POS;
            continue;
        }

        FM_FIND_HANDLE findHandle;
        FM_FIND_DATA findData;
        FindFirstFile(&findHandle, szToken, &findData);
        FindClose(&findHandle);
        if (!findHandle.bFound || findData.byType != PACK_OBJ_DIRECTORY)
            break;
        m_qwCurDirPos = findData.qwDataPos;
    }

    m_qwCurDirPos = qwSavedPos;
    // "Changing the folder failed."
    const char* pszText = "\xc6\xfa\xb4\xf5 \xba\xaf\xb0\xe6 \xbd\xc7\xc6\xd0 \xc7\xdf\xb4\xd9.";
    if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
        MessageBoxA(m_hWnd, pszText, "", 0);
    return FALSE;
}

// 0x10004249
DWORD CPFileManager::GetCurrentDirectory(DWORD cchOut, char* pszOut)
{
    const unsigned __int64 qwSavedPos = m_qwCurDirPos;
    char szPath[MAX_PATH];
    char szTemp[MAX_PATH];
    szPath[0] = 0;

    // Up through the ".." entries; in each parent the entry whose block is the child's gives the
    // next name (prepended).
    for (;;)
    {
        const unsigned __int64 qwChildPos = m_qwCurDirPos;
        if (qwChildPos == PACK_ROOT_DIR_POS)
            break;
        if (!SetCurrentDirectory(".."))
            break;

        FM_FIND_HANDLE findHandle;
        FM_FIND_DATA findData;
        FindFirstFile(&findHandle, "*.*", &findData);
        while (findHandle.bFound)
        {
            if (findData.byType == PACK_OBJ_DIRECTORY && findData.qwDataPos == qwChildPos)
            {
                strcpy(szTemp, findData.szName);
                strcat(szTemp, "\\");
                strcat(szTemp, szPath);
                strcpy(szPath, szTemp);
                break;
            }
            FindNextFile(&findHandle, &findData);
        }
        FindClose(&findHandle);
    }

    strcpy(szTemp, "Z:\\");
    strcat(szTemp, szPath);
    strcpy(szPath, szTemp);

    DWORD cchPath = 0;
    if (strlen(szPath) >= cchOut)
    {
        if (cchOut)
            pszOut[0] = 0;
    }
    else
    {
        strcpy(pszOut, szPath);
        cchPath = (DWORD)strlen(szPath);
    }
    m_qwCurDirPos = qwSavedPos;
    return cchPath;
}

// 0x10004468
DWORD CPFileManager::GetDirectoryPath(DWORD cchOut, char* pszOut)
{
    const unsigned __int64 qwSavedPos = m_qwCurDirPos;
    char szPath[MAX_PATH];
    char szTemp[MAX_PATH + 1];
    szPath[0] = 0;

    // As GetCurrentDirectory, without the "Z:\" prefix.
    unsigned __int64 qwChildPos = m_qwCurDirPos;
    if (qwChildPos != PACK_ROOT_DIR_POS)
    {
        while (SetCurrentDirectory(".."))
        {
            FM_FIND_HANDLE findHandle;
            FM_FIND_DATA findData;
            FindFirstFile(&findHandle, "*.*", &findData);
            while (findHandle.bFound)
            {
                if (findData.byType == PACK_OBJ_DIRECTORY && findData.qwDataPos == qwChildPos)
                {
                    strcpy(szTemp, findData.szName);
                    strcat(szTemp, "\\");
                    strcat(szTemp, szPath);
                    strcpy(szPath, szTemp);
                    break;
                }
                FindNextFile(&findHandle, &findData);
            }
            FindClose(&findHandle);
            qwChildPos = m_qwCurDirPos;
            if (qwChildPos == PACK_ROOT_DIR_POS)
                break;
        }
    }

    DWORD cchPath = 0;
    if (strlen(szPath) >= cchOut)
    {
        if (cchOut)
            pszOut[0] = 0;
    }
    else
    {
        strcpy(pszOut, szPath);
        cchPath = (DWORD)strlen(szPath);
    }
    m_qwCurDirPos = qwSavedPos;
    return cchPath;
}

// 0x1000464A
BOOL CPFileManager::MakeDirectoryPath(const char* pszPath)
{
    const char* pszRest = pszPath;
    char szToken[MAX_PATH];
    const char* pszText = NULL;
    for (;;)
    {
        NextPathToken(&pszRest, szToken);
        if (strlen(pszRest) == 0 && strlen(szToken) == 0)
            return TRUE;
        if (strlen(szToken) == 0)
            continue;
        if (_stricmp("Z:\\", szToken) == 0)
        {
            m_qwCurDirPos = PACK_ROOT_DIR_POS;
            continue;
        }

        FM_FIND_HANDLE findHandle;
        FM_FIND_DATA findData;
        FindFirstFile(&findHandle, szToken, &findData);
        FindClose(&findHandle);
        if (findHandle.bFound)
        {
            if (findData.byType == PACK_OBJ_DIRECTORY)
            {
                m_qwCurDirPos = findData.qwDataPos;
                continue;
            }
            if (findData.byType != PACK_OBJ_FILE)
            {
                // "Of the same name ... did." (sic: the original text is cut)
                pszText = "\xb0\xb0\xc0\xba \xc0\xcc\xb8\xa7\xc0\xc7  \xc7\xdf\xb4\xd9.";
                break;
            }
            // A file stands where the directory goes: deleted first.
            if (!DeleteFile(szToken))
            {
                // "A file where the folder is to be made could not be deleted."
                pszText = "\xc6\xfa\xb4\xf5\xb7\xce \xb8\xb8\xb5\xe9\xbe\xee\xc1\xfa \xc6\xc4\xc0\xcf\xc0\xcc \xc0\xd6\xbe\xee\xbc\xad \xc1\xf6\xbf\xef\xb7\xc1\xb0\xed \xc7\xcf\xb4\xc2\xb5\xa5 \xbd\xc7\xc6\xd0.";
                break;
            }
        }
        if (!CreateDirectory(szToken))
        {
            // "Creating the folder failed."
            pszText = "\xc6\xfa\xb4\xf5 \xbb\xfd\xbc\xba \xbd\xc7\xc6\xd0.";
            break;
        }
        if (!SetCurrentDirectory(szToken))
        {
            // "Moving into the new folder failed!"
            pszText = "\xb8\xb8\xb5\xe7 \xc6\xfa\xb4\xf5\xb7\xce \xc0\xcc\xb5\xbf \xbd\xc7\xc6\xd0!";
            break;
        }
    }

    if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
        MessageBoxA(m_hWnd, pszText, "", 0);
    return FALSE;
}

// 0x1000484C
BOOL CPFileManager::SetRootDirectory(const char* pszPath)
{
    strcpy(m_szRootDir, pszPath);
    return TRUE;
}

// 0x10004868
BOOL CPFileManager::GetRootDirectory(char* pszOut)
{
    strcpy(pszOut, m_szRootDir);
    return TRUE;
}

// 0x1000490A
FM_FIND_HANDLE* CPFileManager::FindFirstFile(FM_FIND_HANDLE* pHandle, const char* pszPattern,
                                             FM_FIND_DATA* pData)
{
    pHandle->bFound = 1;
    pHandle->bMatchAll = 0;
    pHandle->qwDirPos = m_qwCurDirPos;
    pHandle->qwBlockStart = m_qwCurDirPos;
    pHandle->qwCursor = m_qwCurDirPos;
    strcpy(pHandle->szPattern, pszPattern);
    ParseFindPattern(pHandle->szPattern, &pHandle->pattern);
    FindNextFile(pHandle, pData);
    return pHandle;
}

// 0x10004884
FM_FIND_HANDLE* CPFileManager::InitFindHandle(FM_FIND_HANDLE* pHandle, const char* pszPattern,
                                              FM_FIND_DATA* pData)
{
    pHandle->bFound = 1;
    pHandle->bMatchAll = 1;
    pHandle->qwDirPos = m_qwCurDirPos;
    pHandle->qwBlockStart = m_qwCurDirPos;
    pHandle->qwCursor = m_qwCurDirPos;
    strcpy(pHandle->szPattern, pszPattern);
    ParseFindPattern(pHandle->szPattern, &pHandle->pattern);
    FindNextFile(pHandle, pData);
    return pHandle;
}

// 0x10005F89
BOOL CPFileManager::FindNextFile(FM_FIND_HANDLE* pHandle, FM_FIND_DATA* pData)
{
    pHandle->bChained = 0;
    if (!pHandle->bFound)
    {
        // "Tried again a search that has already ended."
        const char* pszText = "\xc0\xcc\xb9\xcc \xb3\xa1\xc0\xcc\xb3\xad \xb0\xcb\xbb\xf6\xc0\xbb \xb4\xd9\xbd\xc3 \xbd\xc3\xb5\xb5 \xc7\xdf\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "", 0);
        return FALSE;
    }
    pHandle->bFound = 0;
    if ((__int64)(pHandle->qwCursor - pHandle->qwBlockStart) >= PACK_DIR_BLOCK_SIZE)
        return FALSE;

    m_qwIoPos = pHandle->qwCursor;
    SPackObj obj;
    memset(&obj, 0, sizeof(obj));
    do
    {
        (this->*m_pfnReadObj)(&obj);
        if (obj.byType != PACK_OBJ_EMPTY)
        {
            SFindPattern entryName;
            ParseFindPattern(obj.szName, &entryName);
            if (MatchFindPattern(&pHandle->pattern, &entryName) == 0)
                pHandle->bFound = 1;
        }
        if (pHandle->bMatchAll)
            pHandle->bFound = 1;
        if (pHandle->bFound)
        {
            strcpy(pData->szName, obj.szName);
            pData->dwSize = obj.dwSize;
            pData->ftCreate = obj.ftCreate;
            pData->ftModify = obj.ftModify;
            pData->qwDataPos = obj.qwPos;
            pData->qwEntryPos = m_qwIoPos - sizeof(SPackObj);
            pData->byType = obj.byType;
        }

        // Past the last entry of the block: on to the next block of the directory.
        pHandle->qwCursor += sizeof(SPackObj);
        if ((__int64)(pHandle->qwCursor - pHandle->qwBlockStart) >= PACK_DIR_BLOCK_SIZE)
        {
            if (obj.qwNextChain == 0)
                return pHandle->bFound;
            pHandle->qwBlockStart = obj.qwNextChain;
            pHandle->qwCursor = obj.qwNextChain;
            pHandle->bChained = 1;
            m_qwIoPos = obj.qwNextChain;
        }
    }
    while (!pHandle->bFound);
    return pHandle->bFound;
}

// 0x10004990
BOOL CPFileManager::FindClose(FM_FIND_HANDLE* pHandle)
{
    return TRUE;
}

// 0x10003F21
BOOL CPFileManager::DeleteDirectoryContents()
{
    FM_FIND_HANDLE findHandle;
    FM_FIND_DATA findData;
    FindFirstFile(&findHandle, "*.*", &findData);
    while (findHandle.bFound)
    {
        if (findData.byType == PACK_OBJ_DIRECTORY)
        {
            if (findData.szName[0] != '.' && !RemoveDirectory(findData.szName))
            {
                FindClose(&findHandle);
                return FALSE;
            }
        }
        else if (findData.byType == PACK_OBJ_FILE && !DeleteFile(findData.szName))
        {
            FindClose(&findHandle);
            return FALSE;
        }
        FindNextFile(&findHandle, &findData);
    }
    FindClose(&findHandle);
    return TRUE;
}

// 0x10010804
HWND CPFileManager::GetHwnd()
{
    return m_hWnd;
}

// 0x1001080B
HWND CPFileManager::SetHwnd(HWND hWnd)
{
    m_hWnd = hWnd;
    return hWnd;
}

// 0x10010818
PFN_FM_CALLBACK CPFileManager::SetCallback(PFN_FM_CALLBACK pfnCallback)
{
    m_pfnCallback = pfnCallback;
    return pfnCallback;
}

// 0x10004996
int __cdecl CPFileManager::SilentCallback(int nType, const char* pszText, const char* pszCaption)
{
    return nType == 1;
}

// 0x100049A4
int CPFileManager::Access(const char* pszName, int nMode)
{
    const PFN_FM_CALLBACK pfnSaved = m_pfnCallback;
    SetCallback(&CPFileManager::SilentCallback);

    HANDLE hFile = INVALID_HANDLE_VALUE;
    switch (nMode)
    {
    case 0:
    case 2:
        hFile = Open(pszName, GENERIC_READ, 0);
        break;
    case 4:
        hFile = Open(pszName, GENERIC_WRITE, 0);
        break;
    case 6:
        hFile = Open(pszName, GENERIC_READ | GENERIC_WRITE, 0);
        break;
    }
    if (hFile != INVALID_HANDLE_VALUE)
        Close(hFile);

    m_pfnCallback = pfnSaved;
    return hFile != INVALID_HANDLE_VALUE ? 0 : -1;
}

// 0x100110FD
BOOL CPFileManager::RefreshCurrentDirectory()
{
    if (!IsOpen() || GetOpenFileCount())
        return FALSE;
    char szPath[MAX_PATH + 4];
    GetCurrentDirectory(MAX_PATH, szPath);
    SetCurrentDirectory(szPath);
    return TRUE;
}

// 0x1001115C
int CPFileManager::OptionStub(DWORD dwOption)
{
    return 0;
}

// --- header ----------------------------------------------------------------------------------

// 0x1000588D
BOOL CPFileManager::WriteNewHeader(const char* pszKey)
{
    ResetIoPos();
    memset(&m_header, 0, sizeof(m_header));
    strcpy(m_header.szSignature, "JoyMax File Manager!\n");
    m_header.dwVersion = PACK_VERSION;
    if (pszKey && strlen(pszKey))
    {
        m_header.bEncrypted = 1;
        m_blowFish.Initialize((const BYTE*)pszKey, (int)strlen(pszKey));
        BYTE abCheck[16];
        m_blowFish.Encode((const BYTE*)"Joymax Pak File", abCheck, sizeof(abCheck));
        memcpy(m_header.abKeyCheck, abCheck, sizeof(m_header.abKeyCheck));
        m_pfnReadObj = &CPFileManager::ReadObjEncrypted;
        m_pfnWriteObj = &CPFileManager::WriteObjEncrypted;
    }
    else
    {
        m_pfnReadObj = &CPFileManager::ReadObjPlain;
        m_pfnWriteObj = &CPFileManager::WriteObjPlain;
    }
    DWORD cbWritten;
    WriteRaw(&m_header, sizeof(m_header), &cbWritten);

    // The root block right after the header: "." and 19 empty entries.
    SPackObj obj;
    memset(&obj, 0, sizeof(obj));
    FILETIME ftNow;
    GetSystemTimeAsFileTime(&ftNow);
    obj.ftCreate = ftNow;
    obj.ftModify = ftNow;
    obj.byType = PACK_OBJ_DIRECTORY;
    strcpy(obj.szName, ".");
    obj.qwPos = PACK_ROOT_DIR_POS;
    (this->*m_pfnWriteObj)(&obj);
    memset(&obj, 0, sizeof(obj));
    for (int i = 0; i < PACK_DIR_ENTRIES - 1; ++i)
        (this->*m_pfnWriteObj)(&obj);

    ResetDirectory();
    return TRUE;
}

// 0x10005A01
BOOL CPFileManager::ReadHeader(const char* pszKey)
{
    ResetIoPos();
    memset(&m_header, 0, sizeof(m_header));
    DWORD cbRead;
    ReadRaw(&m_header, sizeof(m_header), &cbRead);

    const char* pszText = NULL;
    if (_stricmp("JoyMax File Manager!\n", m_header.szSignature) != 0)
    {
        // "The file ID is wrong, cannot open."
        pszText = "\xc6\xc4\xc0\xcf ID\xb0\xa1 \xc6\xb2\xb7\xc1\xbc\xad \xbf\xad\xbc\xf6 \xbe\xf8\xb4\xd9.";
    }
    else if (m_header.dwVersion != PACK_VERSION)
    {
        // "The file Version is wrong, cannot open."
        pszText = "\xc6\xc4\xc0\xcf Version\xb0\xa1 \xc6\xb2\xb7\xc1\xbc\xad \xbf\xad\xbc\xf6 \xbe\xf8\xb4\xd9.";
    }
    else if (m_header.bEncrypted)
    {
        if (pszKey == NULL || strlen(pszKey) == 0)
        {
            // "A password is needed."
            pszText = "\xbe\xcf\xc8\xa3\xb0\xa1 \xc7\xca\xbf\xe4 \xc7\xd5\xb4\xcf\xb4\xd9.";
        }
        else
        {
            m_blowFish.Initialize((const BYTE*)pszKey, (int)strlen(pszKey));
            BYTE abCheck[16];
            m_blowFish.Encode((const BYTE*)"Joymax Pak File", abCheck, sizeof(abCheck));
            if (memcmp(m_header.abKeyCheck, abCheck, sizeof(m_header.abKeyCheck)) != 0)
            {
                // "The password is wrong."
                pszText = "\xbe\xcf\xc8\xa3\xb0\xa1 \xc6\xb2\xb8\xb3\xb4\xcf\xb4\xd9.";
            }
            else
            {
                m_pfnReadObj = &CPFileManager::ReadObjEncrypted;
                m_pfnWriteObj = &CPFileManager::WriteObjEncrypted;
            }
        }
    }
    else
    {
        m_pfnReadObj = &CPFileManager::ReadObjPlain;
        m_pfnWriteObj = &CPFileManager::WriteObjPlain;
    }
    if (pszText)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, pszText, "false"))
            MessageBoxA(m_hWnd, pszText, "", 0);
        return FALSE;
    }

    ResetDirectory();
    ULARGE_INTEGER fileSize;
    fileSize.LowPart = ::GetFileSize(m_hFile, &fileSize.HighPart);
    m_qwFileSize = fileSize.QuadPart;
    return TRUE;
}

// --- directory entries -----------------------------------------------------------------------

// 0x10005665
void CPFileManager::ReadObjPlain(SPackObj* pObj)
{
    DWORD cbRead = 0;
    ReadRaw(pObj, sizeof(SPackObj), &cbRead);
    if (cbRead != sizeof(SPackObj))
    {
        // "Could not read a pack object's size."
        const char* pszText = "\xc6\xd1 \xbf\xc0\xba\xea\xc1\xa7\xc6\xae \xc5\xa9\xb1\xe2 \xb8\xb8\xc5\xad \xc0\xd0\xc1\xf6 \xb8\xf8\xc7\xdf\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(0, pszText, "dwRead == sizeof(SPackObj)"))
            MessageBoxA(m_hWnd, pszText, "dwRead == sizeof(SPackObj)", 0);
    }
}

// 0x100056C9
void CPFileManager::WriteObjPlain(const SPackObj* pObj)
{
    DWORD cbWritten = 0;
    WriteRaw(pObj, sizeof(SPackObj), &cbWritten);
    if (cbWritten != sizeof(SPackObj))
    {
        // "Could not write a pack object's size."
        const char* pszText = "\xc6\xd1 \xbf\xc0\xba\xea\xc1\xa7\xc6\xae \xc5\xa9\xb1\xe2 \xb8\xb8\xc5\xad \xbe\xb2\xc1\xf6 \xb8\xf8\xc7\xdf\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(0, pszText, "dwWrite == sizeof(SPackObj)"))
            MessageBoxA(m_hWnd, pszText, "dwWrite == sizeof(SPackObj)", 0);
    }
}

// 0x1000572D
void CPFileManager::ReadObjEncrypted(SPackObj* pObj)
{
    BYTE abCipher[sizeof(SPackObj)];
    memset(abCipher, 0, sizeof(abCipher));
    DWORD cbRead = 0;
    ReadRaw(abCipher, sizeof(abCipher), &cbRead);
    m_blowFish.Decode(abCipher, (BYTE*)pObj, sizeof(abCipher));
    if (cbRead != sizeof(SPackObj))
    {
        // "Could not read a pack object's size."
        const char* pszText = "\xc6\xd1 \xbf\xc0\xba\xea\xc1\xa7\xc6\xae \xc5\xa9\xb1\xe2 \xb8\xb8\xc5\xad \xc0\xd0\xc1\xf6 \xb8\xf8\xc7\xdf\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(0, pszText, "dwRead == sizeof(SPackObj)"))
            MessageBoxA(m_hWnd, pszText, "dwRead == sizeof(SPackObj)", 0);
    }
}

// 0x100057DD
void CPFileManager::WriteObjEncrypted(const SPackObj* pObj)
{
    BYTE abCipher[sizeof(SPackObj)];
    memset(abCipher, 0, sizeof(abCipher));
    m_blowFish.Encode((const BYTE*)pObj, abCipher, sizeof(abCipher));
    DWORD cbWritten = 0;
    WriteRaw(abCipher, sizeof(abCipher), &cbWritten);
    if (cbWritten != sizeof(SPackObj))
    {
        // "Could not write a pack object's size."
        const char* pszText = "\xc6\xd1 \xbf\xc0\xba\xea\xc1\xa7\xc6\xae \xc5\xa9\xb1\xe2 \xb8\xb8\xc5\xad \xbe\xb2\xc1\xf6 \xb8\xf8\xc7\xdf\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(0, pszText, "dwWrite == sizeof(SPackObj)"))
            MessageBoxA(m_hWnd, pszText, "dwWrite == sizeof(SPackObj)", 0);
    }
}

// --- raw I/O through the page cache ----------------------------------------------------------

// 0x10003B35
void CPFileManager::WriteCachePage(SCachePage* pPage)
{
    LARGE_INTEGER pagePos;
    pagePos.QuadPart = (__int64)(DWORD)pPage->nIndex << CACHE_PAGE_SHIFT;
    ::SetFilePointer(m_hFile, (LONG)pagePos.LowPart, &pagePos.HighPart, FILE_BEGIN);
    DWORD cbWritten;
    ::WriteFile(m_hFile, pPage->abData, CACHE_PAGE_SIZE, &cbWritten, NULL);
    if (cbWritten != CACHE_PAGE_SIZE)
    {
        // "Could not save to the file."
        const char* pszText = "\xc6\xc4\xc0\xcf\xbf\xa1 \xc0\xfa\xc0\xe5 \xc7\xcf\xc1\xf6 \xb8\xf8\xc7\xdf\xbd\xc0\xb4\xcf\xb4\xd9.";
        if (m_pfnCallback == NULL || !m_pfnCallback(0, pszText, "PAGE_SIZE == NumberOfBytesWritten"))
            MessageBoxA(m_hWnd, pszText, "PAGE_SIZE == NumberOfBytesWritten", 0);
    }
}

// 0x10003BC7
BOOL CPFileManager::ReadRaw(void* pBuffer, DWORD cb, DWORD* pcbRead)
{
    // Signed 64-bit arithmetic as the original (__alldiv / __allrem): for cb == 0 at position 0
    // the last byte is -1, which truncates to page 0 and an empty copy.
    const __int64 qwLast = (__int64)m_qwIoPos + cb - 1;
    const DWORD nLastPage = (DWORD)(qwLast / CACHE_PAGE_SIZE);
    const int nLastOffset = (int)(qwLast % CACHE_PAGE_SIZE);
    int nOffset = (int)((__int64)m_qwIoPos % CACHE_PAGE_SIZE);
    BYTE* pOut = (BYTE*)pBuffer;
    DWORD cbDone = 0;

    for (DWORD nPage = (DWORD)((__int64)m_qwIoPos / CACHE_PAGE_SIZE); nPage <= nLastPage; ++nPage)
    {
        SCachePage* pPage = m_cache.FindPage((int)nPage);
        if (pPage == NULL)
        {
            pPage = m_cache.AcquirePage((int)nPage);
            LARGE_INTEGER pagePos;
            pagePos.QuadPart = (__int64)nPage << CACHE_PAGE_SHIFT;
            ::SetFilePointer(m_hFile, (LONG)pagePos.LowPart, &pagePos.HighPart, FILE_BEGIN);
            DWORD cbRead;
            ::ReadFile(m_hFile, pPage->abData, CACHE_PAGE_SIZE, &cbRead, NULL);
            if (cbRead != CACHE_PAGE_SIZE)
            {
                // "Part of the pack file cannot be read."
                const char* pszText = "\xc6\xd1\xc6\xc4\xc0\xcf \xc0\xcf\xba\xce\xb8\xa6 \xc0\xd0\xc0\xbb\xbc\xf6 \xbe\xf8\xb4\xd9.";
                if (m_pfnCallback == NULL || !m_pfnCallback(0, pszText, "false"))
                    MessageBoxA(m_hWnd, pszText, "false", 0);
                return FALSE;
            }
        }
        const DWORD cbCopy = (nPage == nLastPage) ? (DWORD)(nLastOffset - nOffset + 1)
                                                  : (DWORD)(CACHE_PAGE_SIZE - nOffset);
        memcpy(pOut, pPage->abData + nOffset, cbCopy);
        pOut += cbCopy;
        cbDone += cbCopy;
        nOffset = 0;
    }

    *pcbRead = cbDone;
    m_qwIoPos += cbDone;
    return TRUE;
}

// 0x10003D66
BOOL CPFileManager::WriteRaw(const void* pBuffer, DWORD cb, DWORD* pcbWritten)
{
    // As ReadRaw; a page read short (past the end of the file) is used as it is.
    const __int64 qwLast = (__int64)m_qwIoPos + cb - 1;
    const DWORD nLastPage = (DWORD)(qwLast / CACHE_PAGE_SIZE);
    const int nLastOffset = (int)(qwLast % CACHE_PAGE_SIZE);
    int nOffset = (int)((__int64)m_qwIoPos % CACHE_PAGE_SIZE);
    const BYTE* pIn = (const BYTE*)pBuffer;
    DWORD cbDone = 0;

    for (DWORD nPage = (DWORD)((__int64)m_qwIoPos / CACHE_PAGE_SIZE); nPage <= nLastPage; ++nPage)
    {
        SCachePage* pPage = m_cache.FindPage((int)nPage);
        if (pPage == NULL)
        {
            pPage = m_cache.AcquirePage((int)nPage);
            LARGE_INTEGER pagePos;
            pagePos.QuadPart = (__int64)nPage << CACHE_PAGE_SHIFT;
            ::SetFilePointer(m_hFile, (LONG)pagePos.LowPart, &pagePos.HighPart, FILE_BEGIN);
            DWORD cbRead;
            ::ReadFile(m_hFile, pPage->abData, CACHE_PAGE_SIZE, &cbRead, NULL);
        }
        pPage->bDirty = 1;
        const DWORD cbCopy = (nPage == nLastPage) ? (DWORD)(nLastOffset - nOffset + 1)
                                                  : (DWORD)(CACHE_PAGE_SIZE - nOffset);
        memcpy(pPage->abData + nOffset, pIn, cbCopy);
        pIn += cbCopy;
        cbDone += cbCopy;
        nOffset = 0;
    }

    *pcbWritten = cbDone;
    m_qwIoPos += cbDone;
    if (m_qwFileSize <= m_qwIoPos)
        m_qwFileSize = m_qwIoPos;
    return TRUE;
}

// 0x10003F12
void CPFileManager::ResetIoPos()
{
    m_qwIoPos = 0;
}
