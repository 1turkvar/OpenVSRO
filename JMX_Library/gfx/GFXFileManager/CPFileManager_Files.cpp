#include "CPFileManager.h"

#include <string.h>

#include "GFXFileManager/JArchiveFm.h"
#include "FMExePath.h"
#include "PackPath.h"
#include "SFMInfo.h"

// CPFileManager_Files.cpp: the open-file operations of CPFileManager (slots 7-19 and 34-38, OpenFile,
// OpenArchiveInternal). A file handle is the id of its SOpenFile in m_openFiles (NewFileId); every
// entry read / write goes through m_qwIoPos and m_pfnReadObj / m_pfnWriteObj. The message texts are
// the original's CP949 (Korean) texts, kept byte for byte; the English meaning is in the comment.
// Temporary part file: the operator merges it into CPFileManager.cpp.

// The message box caption of most texts (0x100322B1, an empty string).
static const char s_szFilesNoCaption[] = "";

// 0x100327AC: "(%s) a file that is open cannot be deleted."
static const char s_szFilesDeleteOpen[] =
    "(%s)\xC0\xCC\xB9\xCC \xBF\xAD\xB7\xC1 \xC0\xD6\xB4\xC2 \xC6\xC4\xC0\xCF\xC0\xBA "
    "\xC1\xF6\xBF\xEF\xBC\xF6 \xBE\xF8\xBD\xC0\xB4\xCF\xB4\xD9.";
// 0x100327D8: "(%s) tried to delete a file that does not exist."
static const char s_szFilesDeleteMissing[] =
    "(%s)\xBE\xF8\xB4\xC2 \xC6\xC4\xC0\xCF\xC0\xBB \xC1\xF6\xBF\xEC\xB7\xC1\xB0\xED "
    "\xC7\xD5\xB4\xCF\xB4\xD9.";
// 0x100327FC: "opened in read mode: no DeleteFile."
static const char s_szFilesDeleteReadOnly[] =
    "\xC0\xD0\xB1\xE2 \xB8\xF0\xB5\xE5\xB7\xCE \xBF\xC0\xC7\xC2 \xC7\xCF\xB8\xE9 DeleteFile "
    "\xC7\xD2\xBC\xF6 \xBE\xF8\xB4\xD9.";
// 0x10032834: "the object to close does not exist."
static const char s_szFilesCloseUnknown[] =
    "\xB4\xDD\xB1\xE2 \xBD\xC3\xB5\xB5\xC7\xD1 \xB0\xB4\xC3\xBC\xB0\xA1 \xC1\xB8\xC0\xE7 "
    "\xC7\xCF\xC1\xF6 \xBE\xCA\xBD\xC0\xB4\xCF\xB4\xD9.";
// 0x1003285C: "file read failed! The file seems to be damaged."
static const char s_szFilesReadFailed[] =
    "\xC6\xC4\xC0\xCF\xC0\xD0\xB1\xE2 \xBD\xC7\xC6\xD0! \xC6\xC4\xC0\xCF\xC0\xCC "
    "\xBC\xD5\xBB\xF3 \xB5\xC8\xB5\xED\xC7\xCF\xB4\xD9.";
// 0x10032884: "invalid file object."
static const char s_szFilesBadHandle[] =
    "\xC0\xAF\xC8\xBF\xC7\xCF\xC1\xF6 \xBE\xCA\xC0\xBA \xC6\xC4\xC0\xCF \xB0\xB4\xC3\xBC "
    "\xC0\xCC\xB4\xD9.";
// 0x100328A4: "file write failed! The file seems to be damaged."
static const char s_szFilesWriteFailed[] =
    "\xC6\xC4\xC0\xCF\xBE\xB2\xB1\xE2 \xBD\xC7\xC6\xD0! \xC6\xC4\xC0\xCF\xC0\xCC "
    "\xBC\xD5\xBB\xF3 \xB5\xC8\xB5\xED\xC7\xCF\xB4\xD9.";
// 0x100328CC: "write attempted without opening in write mode."
static const char s_szFilesWriteReadHandle[] =
    "\xBE\xB2\xB1\xE2 \xB8\xF0\xB5\xE5\xB7\xCE \xBF\xAD\xC1\xF6 \xBE\xCA\xB0\xED\xBC\xAD "
    "\xBE\xB2\xB1\xE2 \xBD\xC3\xB5\xB5.";
// 0x100328F0: "the file pointer went past the end."
static const char s_szFilesSeekPastEnd[] =
    "\xC6\xC4\xC0\xCF \xC6\xF7\xC0\xCE\xC5\xCD\xB0\xA1 \xB3\xA1 \xC0\xA7\xC4\xA1\xB8\xA6 "
    "\xB9\xFE\xBE\xEE \xB3\xB5\xB4\xD9.";
// 0x10032914: "the file pointer went before the start."
static const char s_szFilesSeekBeforeStart[] =
    "\xC6\xC4\xC0\xCF \xC6\xF7\xC0\xCE\xC5\xCD\xB0\xA1 \xBD\xC3\xC0\xDB \xC0\xA7\xC4\xA1\xB8\xA6 "
    "\xB9\xFE\xBE\xEE \xB3\xB5\xB4\xD9.";
// 0x1003293C: "dwMoveMethod is an unknown value."
static const char s_szFilesSeekBadMethod[] =
    "dwMoveMethod \xB0\xA1 \xBE\xCB\xB7\xC1\xC1\xF6\xC1\xF6 \xBE\xCA\xC0\xBA \xB0\xAA\xC0\xCC"
    "\xB4\xD9.";
// 0x10032994: "deleting the existing file failed."
static const char s_szFilesReplaceFailed[] =
    "\xC0\xCC\xB9\xCC \xC1\xB8\xC0\xE7 \xC7\xCF\xB4\xC2 \xC6\xC4\xC0\xCF \xBB\xE8\xC1\xA6 "
    "\xBD\xC7\xC6\xD0.";
// 0x100329B4: "a folder cannot be turned into a file."
static const char s_szFilesFolderToFile[] =
    "\xC6\xFA\xB4\xF5\xB8\xA6 \xC6\xC4\xC0\xCF\xB7\xCE \xC0\xFC\xC8\xAF \xC7\xD2\xBC\xF6\xB4\xC2 "
    "\xBE\xF8\xB4\xD9.";
// 0x100329D4: "opened in read mode: no CreateWriteFile."
static const char s_szFilesCreateReadOnly[] =
    "\xC0\xD0\xB1\xE2 \xB8\xF0\xB5\xE5\xB7\xCE \xBF\xC0\xC7\xC2 \xC7\xCF\xB8\xE9 CreateWriteFile "
    "\xC7\xD2\xBC\xF6 \xBE\xF8\xB4\xD9.";
// 0x10032A50: "tried to open something that is not a file."
static const char s_szFilesNotAFile[] =
    "\xC6\xC4\xC0\xCF\xC0\xCC \xBE\xC6\xB4\xD1\xB5\xA5 \xBF\xAD\xB7\xC1\xB0\xED \xBD\xC3\xB5\xB5 "
    "\xC7\xDF\xB4\xD9.";
// 0x10032A70: "the folder does not exist."
static const char s_szFilesNoFolder[] =
    "\xC6\xFA\xB4\xF5\xB0\xA1 \xC1\xB8\xC0\xE7 \xC7\xCF\xC1\xF6 \xBE\xCA\xB4\xC2\xB4\xD9.";
// 0x10032A8C: "the file name is too long."
static const char s_szFilesNameTooLong[] =
    "\xC6\xC4\xC0\xCF \xC0\xCC\xB8\xA7\xC0\xCC \xB3\xCA\xB9\xAB \xB1\xE6\xB4\xD9.";
// 0x10032AA4: "the same name already exists."
static const char s_szFilesNameExists[] =
    "\xC0\xCC\xB9\xCC \xB0\xB0\xC0\xBA \xC0\xCC\xB8\xA7\xC0\xCC \xC1\xB8\xC0\xE7 \xC7\xD1\xB4\xD9.";
// 0x10032AC0: "only one write file is supported."
static const char s_szFilesOneWriteFile[] =
    "\xBE\xB2\xB1\xE2 \xC6\xC4\xC0\xCF\xC0\xBA 1\xB0\xB3\xB8\xB8 \xC1\xF6\xBF\xF8 "
    "\xC7\xD5\xB4\xCF\xB4\xD9.";
// 0x10032AE0: "write attempted on a pack opened in read mode."
static const char s_szFilesPackReadOnly[] =
    "\xC6\xD1\xC0\xBB \xC0\xD0\xB1\xE2 \xB8\xF0\xB5\xE5\xB7\xCE \xBF\xAD\xB0\xED\xBC\xAD "
    "\xBE\xB2\xB1\xE2 \xBD\xC3\xB5\xB5.";

// The id of an open-file handle (the key of m_openFiles).
static int FilesHandleToId(HANDLE hFile)
{
    return (int)(INT_PTR)hFile;
}

static HANDLE FilesIdToHandle(int nId)
{
    return (HANDLE)(INT_PTR)nId;
}

// 0x10007921
BOOL CPFileManager::CloseAllFiles()
{
    // Close erases the file from the map; a file Close refuses stays and is tried again.
    while (m_openFiles.begin() != m_openFiles.end())
        Close(FilesIdToHandle(m_openFiles.begin()->second.nId));
    return TRUE;
}

// 0x100069D4
int CPFileManager::GetOpenFileCount()
{
    return (int)m_openFiles.size();
}

// 0x1000B260
HANDLE CPFileManager::OpenFindData(FM_FIND_DATA* pData)
{
    // Original: the id is taken (inserted into m_openFiles) before the type is checked, so a
    // refused record leaves an unused entry behind.
    int nId = NewFileId();
    if (pData->byType != PACK_OBJ_FILE)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesNotAFile, "false"))
            MessageBoxA(m_hWnd, s_szFilesNotAFile, s_szFilesNoCaption, 0);
        return INVALID_HANDLE_VALUE;
    }

    // Original: neither qwDirPos is set nor m_pInfo->nOpenFiles counted (Close decrements it).
    SOpenFile& file = m_openFiles[nId];
    file.bWrite = 0;
    file.qwEntryPos = pData->qwEntryPos;
    file.qwDataPos = pData->qwDataPos;
    file.dwSize = pData->dwSize;
    file.qwCursor = pData->qwDataPos;
    file.dwCapacity = pData->dwSize;
    return FilesIdToHandle(nId);
}

// 0x1000BC5D
BOOL CPFileManager::OpenArchive(CJArchiveFm* pArchive, const char* pszName, DWORD dwAccess,
                                DWORD dwSize)
{
    return OpenArchiveInternal(pArchive, std::string(pszName), dwAccess, dwSize);
}

// 0x1000BC16
HANDLE CPFileManager::Open(const char* pszName, DWORD dwAccess, DWORD dwSize)
{
    return OpenFile(std::string(pszName), dwAccess, dwSize);
}

// 0x1000BBAA
HANDLE CPFileManager::OpenStub()
{
    return INVALID_HANDLE_VALUE;
}

// 0x1000BBAE
int CPFileManager::QueryStub()
{
    return 0;
}

// 0x100069DB
BOOL CPFileManager::CreateWriteArchive(CJArchiveFm* pArchive, const char* pszName, DWORD dwSize)
{
    pArchive->m_bOwnHandle = true;
    pArchive->m_pFileManager = this;
    pArchive->m_bWrite = true;
    HANDLE hFile = CreateWriteFile(pszName, dwSize);
    pArchive->m_hFile = hFile;
    pArchive->m_pCur = pArchive->m_bWrite ? pArchive->m_abBuffer : pArchive->m_pEnd;
    return hFile != INVALID_HANDLE_VALUE;
}

// 0x10008D6B
HANDLE CPFileManager::CreateWriteFile(const char* pszName, DWORD dwSize)
{
    if (!m_bWritable)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesCreateReadOnly, "false"))
            MessageBoxA(m_hWnd, s_szFilesCreateReadOnly, s_szFilesNoCaption, 0);
        return NULL;
    }

    // The current directory is put back on every way out.
    CAutoSavePath savePath(&m_qwCurDirPos);

    char szDir[MAX_PATH];
    char szFile[MAX_PATH];
    SplitFullPath(pszName, szDir, szFile);
    if (!MakeDirectoryPath(szDir))
        return NULL;
    if (szFile[0] == '\0')
        return INVALID_HANDLE_VALUE;

    FM_FIND_HANDLE findHandle;
    FM_FIND_DATA findData;
    FindFirstFile(&findHandle, szFile, &findData);
    FindClose(&findHandle);
    if (findHandle.bFound)
    {
        if (findData.byType == PACK_OBJ_DIRECTORY)
        {
            if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesFolderToFile, "false"))
                MessageBoxA(m_hWnd, s_szFilesFolderToFile, s_szFilesNoCaption, 0);
            return INVALID_HANDLE_VALUE;
        }
        if (findData.byType == PACK_OBJ_FILE && !DeleteFile(szFile))
        {
            if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesReplaceFailed, "false"))
                MessageBoxA(m_hWnd, s_szFilesReplaceFailed, s_szFilesNoCaption, 0);
            return INVALID_HANDLE_VALUE;
        }
    }
    return Open(szFile, GENERIC_WRITE, dwSize);
}

// 0x10007988
BOOL CPFileManager::DeleteFile(const char* pszName)
{
    if (!m_bWritable)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesDeleteReadOnly, "false"))
            MessageBoxA(m_hWnd, s_szFilesDeleteReadOnly, s_szFilesNoCaption, 0);
        return FALSE;
    }

    char szText[256];
    FM_FIND_HANDLE findHandle;
    FM_FIND_DATA findData;
    FindFirstFile(&findHandle, pszName, &findData);
    FindClose(&findHandle);
    if (findHandle.bFound)
    {
        stdext::hash_map<int, SOpenFile>::iterator it;
        for (it = m_openFiles.begin(); it != m_openFiles.end(); ++it)
        {
            if (it->second.qwEntryPos == findData.qwEntryPos)
                break;
        }
        if (it == m_openFiles.end())
        {
            // The entry cleared except its chain link (the last entry of a block keeps the
            // next block). Original: the file's data space is not returned to the free map.
            SPackObj obj;
            memset(&obj, 0, sizeof(obj));
            m_qwIoPos = findData.qwEntryPos;
            (this->*m_pfnReadObj)(&obj);
            unsigned __int64 qwNextChain = obj.qwNextChain;
            memset(&obj, 0, sizeof(obj));
            obj.qwNextChain = qwNextChain;
            m_qwIoPos = findData.qwEntryPos;
            (this->*m_pfnWriteObj)(&obj);
            return TRUE;
        }
        wsprintfA(szText, s_szFilesDeleteOpen, pszName);
    }
    else
    {
        wsprintfA(szText, s_szFilesDeleteMissing, pszName);
    }
    if (m_pfnCallback == NULL || !m_pfnCallback(1, szText, "false"))
        MessageBoxA(m_hWnd, szText, s_szFilesNoCaption, 0);
    return FALSE;
}

// 0x10007D38
BOOL CPFileManager::Close(HANDLE hFile)
{
    stdext::hash_map<int, SOpenFile>::iterator it = m_openFiles.find(FilesHandleToId(hFile));
    if (it == m_openFiles.end())
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesCloseUnknown, "false"))
            MessageBoxA(m_hWnd, s_szFilesCloseUnknown, s_szFilesNoCaption, 0);
        return FALSE;
    }

    SOpenFile& file = it->second;
    if (file.bWrite)
    {
        // The entry gets the size the writes reached; the dirty pages go to the disk.
        m_bWriteFileOpen = 0;
        SPackObj obj;
        m_qwIoPos = file.qwEntryPos;
        memset(&obj, 0, sizeof(obj));
        (this->*m_pfnReadObj)(&obj);
        m_qwIoPos = file.qwEntryPos;
        obj.dwSize = file.dwSize;
        (this->*m_pfnWriteObj)(&obj);
        m_cache.FlushDirty();
    }
    m_openFiles.erase(it);
    --m_pInfo->nOpenFiles;
    return TRUE;
}

// 0x10007E82
BOOL CPFileManager::Read(HANDLE hFile, void* pBuffer, DWORD dwSize, DWORD* pdwRead)
{
    stdext::hash_map<int, SOpenFile>::iterator it = m_openFiles.find(FilesHandleToId(hFile));
    if (it == m_openFiles.end())
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesBadHandle, "false"))
            MessageBoxA(m_hWnd, s_szFilesBadHandle, g_szLastName, 0);
        return FALSE;
    }

    SOpenFile& file = it->second;
    __int64 nRemaining = (__int64)(file.qwDataPos + file.dwSize - file.qwCursor);
    DWORD dwToRead = nRemaining >= (__int64)dwSize ? dwSize : (DWORD)nRemaining;
    if (dwToRead == 0)
    {
        *pdwRead = 0;
        return TRUE;
    }

    m_qwIoPos = file.qwCursor;
    if (ReadRaw(pBuffer, dwToRead, pdwRead))
    {
        file.qwCursor += *pdwRead;
        return TRUE;
    }
    ResetIoPos();
    if (m_pfnCallback == NULL || !m_pfnCallback(0, s_szFilesReadFailed, "false"))
        MessageBoxA(m_hWnd, s_szFilesReadFailed, "false", 0);
    return FALSE;
}

// 0x10007FCF
BOOL CPFileManager::Write(HANDLE hFile, const void* pBuffer, DWORD dwSize, DWORD* pdwWritten)
{
    stdext::hash_map<int, SOpenFile>::iterator it = m_openFiles.find(FilesHandleToId(hFile));
    if (it == m_openFiles.end())
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesBadHandle, "false"))
            MessageBoxA(m_hWnd, s_szFilesBadHandle, g_szLastName, 0);
        return FALSE;
    }

    SOpenFile& file = it->second;
    if (!file.bWrite)
    {
        *pdwWritten = 0;
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesWriteReadHandle, "false"))
            MessageBoxA(m_hWnd, s_szFilesWriteReadHandle, s_szFilesNoCaption, 0);
        return FALSE;
    }

    // Clipped to the space reserved when the file was created (no clipping without one).
    DWORD dwToWrite = dwSize;
    if (file.dwCapacity != 0)
    {
        unsigned __int64 qwAvailable = file.qwDataPos - file.qwCursor + file.dwCapacity;
        if (dwSize >= qwAvailable)
            dwToWrite = (DWORD)qwAvailable;
    }

    m_qwIoPos = file.qwCursor;
    if (!WriteRaw(pBuffer, dwToWrite, pdwWritten))
    {
        ResetIoPos();
        if (m_pfnCallback == NULL || !m_pfnCallback(0, s_szFilesWriteFailed, "false"))
            MessageBoxA(m_hWnd, s_szFilesWriteFailed, "false", 0);
        return FALSE;
    }
    file.qwCursor += *pdwWritten;
    DWORD dwEnd = (DWORD)(file.qwCursor - file.qwDataPos);
    if (file.dwSize < dwEnd)
        file.dwSize = dwEnd;
    return TRUE;
}

// 0x10008179
BOOL CPFileManager::GetFileName(HANDLE hFile, char* pszOut, DWORD cchOut)
{
    stdext::hash_map<int, SOpenFile>::iterator it = m_openFiles.find(FilesHandleToId(hFile));
    if (it == m_openFiles.end())
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesBadHandle, "false"))
            MessageBoxA(m_hWnd, s_szFilesBadHandle, g_szLastName, 0);
        return FALSE;
    }

    SOpenFile& file = it->second;
    if (m_bLocked)
    {
        strcpy(pszOut, file.pszLockName);
    }
    else
    {
        // The path of the directory the file was opened in, then the entry's name.
        SPackObj obj;
        m_qwIoPos = file.qwEntryPos;
        memset(&obj, 0, sizeof(obj));
        (this->*m_pfnReadObj)(&obj);

        CAutoSavePath savePath(&m_qwCurDirPos);
        m_qwCurDirPos = file.qwDirPos;
        GetDirectoryPath(cchOut, pszOut);
        strcat(pszOut, obj.szName);
    }
    return TRUE;
}

// 0x10008320
DWORD CPFileManager::GetFileSize(HANDLE hFile, DWORD* pdwSizeHigh)
{
    stdext::hash_map<int, SOpenFile>::iterator it = m_openFiles.find(FilesHandleToId(hFile));
    if (it == m_openFiles.end())
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesBadHandle, "false"))
            MessageBoxA(m_hWnd, s_szFilesBadHandle, g_szLastName, 0);
        return 0;
    }
    if (pdwSizeHigh != NULL)
        *pdwSizeHigh = 0;
    return it->second.dwSize;
}

// 0x100083C8
BOOL CPFileManager::GetFileTime(HANDLE hFile, FILETIME* pftCreation, FILETIME* pftLastWrite)
{
    stdext::hash_map<int, SOpenFile>::iterator it = m_openFiles.find(FilesHandleToId(hFile));
    if (it == m_openFiles.end())
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesBadHandle, "false"))
            MessageBoxA(m_hWnd, s_szFilesBadHandle, g_szLastName, 0);
        return FALSE;
    }

    SPackObj obj;
    m_qwIoPos = it->second.qwEntryPos;
    memset(&obj, 0, sizeof(obj));
    (this->*m_pfnReadObj)(&obj);
    if (pftCreation != NULL)
        *pftCreation = obj.ftCreate;
    if (pftLastWrite != NULL)
        *pftLastWrite = obj.ftModify;
    return TRUE;
}

// 0x100084D9
BOOL CPFileManager::SetFileTime(HANDLE hFile, FILETIME* pftCreation, FILETIME* pftLastWrite)
{
    stdext::hash_map<int, SOpenFile>::iterator it = m_openFiles.find(FilesHandleToId(hFile));
    if (it == m_openFiles.end())
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesBadHandle, "false"))
            MessageBoxA(m_hWnd, s_szFilesBadHandle, g_szLastName, 0);
        return FALSE;
    }

    SOpenFile& file = it->second;
    SPackObj obj;
    m_qwIoPos = file.qwEntryPos;
    memset(&obj, 0, sizeof(obj));
    (this->*m_pfnReadObj)(&obj);
    if (pftCreation != NULL)
        obj.ftCreate = *pftCreation;
    if (pftLastWrite != NULL)
        obj.ftModify = *pftLastWrite;
    m_qwIoPos = file.qwEntryPos;
    (this->*m_pfnWriteObj)(&obj);
    return TRUE;
}

// 0x10008613
DWORD CPFileManager::Seek(HANDLE hFile, LONG lDistance, DWORD dwMoveMethod)
{
    stdext::hash_map<int, SOpenFile>::iterator it = m_openFiles.find(FilesHandleToId(hFile));
    if (it == m_openFiles.end())
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesBadHandle, "false"))
            MessageBoxA(m_hWnd, s_szFilesBadHandle, g_szLastName, 0);
        return 0;
    }

    SOpenFile& file = it->second;
    __int64 nPos;
    switch (dwMoveMethod)
    {
    case FILE_BEGIN:
        nPos = lDistance;
        break;
    case FILE_CURRENT:
        nPos = (__int64)(file.qwCursor - file.qwDataPos) + lDistance;
        break;
    case FILE_END:
        nPos = (__int64)file.dwSize + lDistance;
        break;
    default:
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesSeekBadMethod, "false"))
            MessageBoxA(m_hWnd, s_szFilesSeekBadMethod, s_szFilesNoCaption, 0);
        return (DWORD)-1;
    }

    if (nPos < 0)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesSeekBeforeStart, "false"))
            MessageBoxA(m_hWnd, s_szFilesSeekBeforeStart, s_szFilesNoCaption, 0);
        return (DWORD)-1;
    }
    // Original: dwSize compared as a signed int.
    if (nPos > (int)file.dwSize)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesSeekPastEnd, "false"))
            MessageBoxA(m_hWnd, s_szFilesSeekPastEnd, s_szFilesNoCaption, 0);
        return (DWORD)-1;
    }
    file.qwCursor = file.qwDataPos + nPos;
    return (DWORD)nPos;
}

// 0x1000B30B
HANDLE CPFileManager::OpenFile(const std::string& strName, DWORD dwAccess, DWORD dwSize)
{
    if (m_bLocked)
    {
        // Locked: read only, the name resolved through the cache of LockDirectory.
        if (dwAccess != GENERIC_READ)
            return INVALID_HANDLE_VALUE;
        stdext::hash_map<std::string, unsigned __int64>::iterator itLock =
            m_lockCache.find(strName);
        if (itLock == m_lockCache.end())
        {
            strcpy(g_szLastName, strName.c_str());
            return INVALID_HANDLE_VALUE;
        }

        int nId = NewFileId();
        SOpenFile& file = m_openFiles[nId];
        SPackObj obj;
        m_qwIoPos = itLock->second;
        memset(&obj, 0, sizeof(obj));
        (this->*m_pfnReadObj)(&obj);
        file.bWrite = 0;
        file.qwDirPos = m_qwCurDirPos;
        file.qwEntryPos = itLock->second;
        file.qwDataPos = obj.qwPos;
        file.dwSize = obj.dwSize;
        file.qwCursor = obj.qwPos;
        file.dwCapacity = obj.dwSize;
        file.pszLockName = itLock->first.c_str();
        ++m_pInfo->nOpenFiles;
        return FilesIdToHandle(nId);
    }

    // The current directory is put back on every way out.
    CAutoSavePath savePath(&m_qwCurDirPos);

    char szDir[MAX_PATH];
    char szFile[MAX_PATH];
    SplitFullPath(strName.c_str(), szDir, szFile);
    if (!SetCurrentDirectory(szDir))
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesNoFolder, "false"))
            MessageBoxA(m_hWnd, s_szFilesNoFolder, s_szFilesNoCaption, 0);
        return INVALID_HANDLE_VALUE;
    }

    FM_FIND_HANDLE findHandle;
    FM_FIND_DATA findData;
    FindFirstFile(&findHandle, szFile, &findData);
    FindClose(&findHandle);

    if (dwAccess == GENERIC_READ)
    {
        if (!findHandle.bFound)
        {
            strcpy(g_szLastName, strName.c_str());
            return INVALID_HANDLE_VALUE;
        }
        int nId = NewFileId();
        SOpenFile& file = m_openFiles[nId];
        file.bWrite = 0;
        file.qwDirPos = m_qwCurDirPos;
        file.qwEntryPos = findData.qwEntryPos;
        file.qwDataPos = findData.qwDataPos;
        file.dwSize = findData.dwSize;
        file.qwCursor = findData.qwDataPos;
        file.dwCapacity = findData.dwSize;
        ++m_pInfo->nOpenFiles;
        return FilesIdToHandle(nId);
    }

    if (dwAccess != GENERIC_WRITE)
    {
        // Original: an unknown access mode reports the "folder does not exist" text.
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesNoFolder, "false"))
            MessageBoxA(m_hWnd, s_szFilesNoFolder, s_szFilesNoCaption, 0);
        return INVALID_HANDLE_VALUE;
    }
    if (!m_bWritable)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesPackReadOnly, "false"))
            MessageBoxA(m_hWnd, s_szFilesPackReadOnly, s_szFilesNoCaption, 0);
        return INVALID_HANDLE_VALUE;
    }
    if (m_bWriteFileOpen == 1)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesOneWriteFile, "false"))
            MessageBoxA(m_hWnd, s_szFilesOneWriteFile, s_szFilesNoCaption, 0);
        return INVALID_HANDLE_VALUE;
    }
    if (findHandle.bFound)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesNameExists, "false"))
            MessageBoxA(m_hWnd, s_szFilesNameExists, s_szFilesNoCaption, 0);
        return INVALID_HANDLE_VALUE;
    }
    if (strlen(szFile) >= (size_t)PACK_NAME_MAX)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(1, s_szFilesNameTooLong, "false"))
            MessageBoxA(m_hWnd, s_szFilesNameTooLong, s_szFilesNoCaption, 0);
        return INVALID_HANDLE_VALUE;
    }

    // A new entry in the current directory with dwSize bytes of data space. Original: the
    // entry's dwSize stays as AllocDirEntry left it (Close writes the real size).
    SPackObj obj;
    memset(&obj, 0, sizeof(obj));
    unsigned __int64 qwEntryPos = AllocDirEntry(&obj);
    if (qwEntryPos == 0)
        return INVALID_HANDLE_VALUE;
    FILETIME ftNow;
    GetSystemTimeAsFileTime(&ftNow);
    obj.ftCreate = ftNow;
    obj.ftModify = ftNow;
    strcpy(obj.szName, szFile);
    obj.byType = PACK_OBJ_FILE;
    obj.qwPos = AllocateSpace(dwSize);
    m_qwIoPos = qwEntryPos;
    (this->*m_pfnWriteObj)(&obj);

    int nId = NewFileId();
    SOpenFile& file = m_openFiles[nId];
    file.bWrite = 1;
    file.qwDirPos = m_qwCurDirPos;
    file.qwEntryPos = qwEntryPos;
    file.qwDataPos = obj.qwPos;
    file.dwSize = 0;
    file.qwCursor = obj.qwPos;
    file.dwCapacity = dwSize;
    ++m_pInfo->nOpenFiles;
    m_bWriteFileOpen = 1;
    return FilesIdToHandle(nId);
}

// 0x1000B84F
BOOL CPFileManager::OpenArchiveInternal(CJArchiveFm* pArchive, const std::string& strName,
                                        DWORD dwAccess, DWORD dwSize)
{
    pArchive->m_bOwnHandle = true;
    pArchive->m_pFileManager = this;
    pArchive->m_bWrite = (dwAccess & GENERIC_WRITE) != 0;
    HANDLE hFile = OpenFile(strName, dwAccess, dwSize);
    pArchive->m_hFile = hFile;
    // Writing: the buffer is empty; reading: nothing buffered yet (the first read refills).
    pArchive->m_pCur = pArchive->m_bWrite ? pArchive->m_abBuffer : pArchive->m_pEnd;
    return hFile != INVALID_HANDLE_VALUE;
}
