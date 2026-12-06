// CPFileManager_Transfer.cpp: import / export between the plain file system and the pack (slots
// 42-45) and the directory LOCK (slots 53 / 54) of CPFileManager (CPFileManager.h). Part file:
// merged into CPFileManager.cpp before the build, so its file-scope names carry their own prefix.

#include "CPFileManager.h"

#include <string.h>

#include "SLockEnumContext.h"

// Message texts (CP949, kept byte for byte).
// 0x10032DB8: "the folder is not LOCKed, yet UNLOCK was tried."
static const char s_szLockNotSet[] =
    "\xC6\xFA\xB4\xF5 LOCK \xC0\xCC \xB0\xC9\xB7\xC1 \xC0\xD6\xC1\xF6 \xBE\xCA\xB4\xC2\xB5\xA5"
    "\xB5\xB5 UNLOCK \xBD\xC3\xB5\xB5 \xC7\xDF\xB4\xD9.";
// 0x10032E14: "the folder is already LOCKed, yet LOCK was tried again."
static const char s_szLockAlreadySet[] =
    "\xC0\xCC\xB9\xCC \xC6\xFA\xB4\xF5 LOCK \xC0\xCC \xB0\xC9\xB7\xC1 \xC0\xD6\xB4\xC2\xB5\xA5"
    "\xB5\xB5 \xB4\xD9\xBD\xC3 \xBD\xC3\xB5\xB5 \xC7\xDF\xB4\xD9.";
// 0x10032DEC: "opened in write mode, LOCK is not possible."
static const char s_szLockWritable[] =
    "\xBE\xB2\xB1\xE2 \xB8\xF0\xB5\xE5\xB7\xCE \xBF\xC0\xC7\xC2 \xC7\xCF\xB8\xE9 LOCK \xC7\xD2"
    "\xBC\xF6 \xBE\xF8\xB4\xD9.";

// Callback events of the import / export progress (PFN_FM_CALLBACK nType).
enum
{
    TRANSFER_CB_ERROR       = 1,    // an error text
    TRANSFER_CB_DIRECTORY   = 2,    // pszText = the source directory
    TRANSFER_CB_FILE        = 3,    // pszText = the file name
    TRANSFER_CB_PROGRESS    = 4,    // pszText = the progress 0..1000 (not a text)
    TRANSFER_PROGRESS_DONE  = 1000,
};

// TraverseDirectory events (PFN_FM_TRAVERSE nEvent).
enum
{
    LOCK_ENUM_START = 0,
    LOCK_ENUM_ENTER = 1,            // entering the directory pData
    LOCK_ENUM_LEAVE = 2,
    LOCK_ENUM_FILE  = 3,            // the file pData
};

// LockDirectory dwParam: the case of the cached names.
enum
{
    LOCK_CASE_UPPER = 1,
    LOCK_CASE_LOWER = 2,
};

// 0x1003B96C: directory depth of the running LOCK traversal.
static int  s_nLockEnumDepth;
// 0x1003B970: path of the directory being traversed, with a trailing backslash ("" = the start).
static char s_szLockEnumPath[MAX_PATH];

// The progress value travels in the text argument of the callback.
static void TransferReportProgress(PFN_FM_CALLBACK pfnCallback, int nPermille)
{
    pfnCallback(TRANSFER_CB_PROGRESS, static_cast<const char*>(IntToPtr(nPermille)), NULL);
}

// 0x10010825
BOOL CPFileManager::ImportDirectory(const char* pszSrcDir, const char* pszDstDir,
                                    const char* pszName, BYTE bOverwrite)
{
    // "*.*" imports the contents of pszSrcDir into pszDstDir itself.
    const bool bContentsOnly = (strcmp(pszName, "*.*") == 0);

    char szSrcPath[MAX_PATH];
    strcpy(szSrcPath, pszSrcDir);
    if (!bContentsOnly)
    {
        strcat(szSrcPath, pszName);
        strcat(szSrcPath, "\\");
    }
    if (!::SetCurrentDirectoryA(szSrcPath))
        return FALSE;

    char szDstPath[MAX_PATH];
    strcpy(szDstPath, pszDstDir);
    if (!bContentsOnly)
    {
        strcat(szDstPath, pszName);
        strcat(szDstPath, "\\");
    }
    if (!SetCurrentDirectory(pszDstDir))
        return FALSE;

    PFN_FM_CALLBACK pfnSaved = m_pfnCallback;
    // 0x10004996: accepts every error text, so the probe below shows no message box.
    SetCallback(&CPFileManager::SilentCallback);
    if (!bContentsOnly)
    {
        // An existing directory is entered by the test itself; with bOverwrite the original then
        // creates and enters pszName once more below it.
        if (SetCurrentDirectory(pszName) && !bOverwrite)
        {
            m_pfnCallback = pfnSaved;
            return FALSE;
        }
        CreateDirectory(pszName);
    }
    m_pfnCallback = pfnSaved;

    if (!bContentsOnly && !SetCurrentDirectory(pszName))
        return FALSE;

    WIN32_FIND_DATAA findData;
    HANDLE hFind = ::FindFirstFileA("*.*", &findData);
    if (hFind == INVALID_HANDLE_VALUE)
        return FALSE;

    do
    {
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            if (findData.cFileName[0] != '.')
            {
                ImportDirectory(szSrcPath, szDstPath, findData.cFileName, bOverwrite);
                ::SetCurrentDirectoryA("..");
                SetCurrentDirectory("..");
            }
        }
        else
        {
            ImportFile(szSrcPath, szDstPath, findData.cFileName, bOverwrite);
        }
    } while (::FindNextFileA(hFind, &findData));

    ::FindClose(hFind);
    return TRUE;
}

// 0x10010A6C
BOOL CPFileManager::ImportFile(const char* pszSrcDir, const char* pszDstDir,
                               const char* pszFileName, BYTE bOverwrite)
{
    if (strlen(pszFileName) >= PACK_NAME_MAX
        || !::SetCurrentDirectoryA(pszSrcDir)
        || !SetCurrentDirectory(pszDstDir))
    {
        return FALSE;
    }

    if (m_pfnCallback != NULL)
    {
        m_pfnCallback(TRANSFER_CB_DIRECTORY, pszSrcDir, NULL);
        m_pfnCallback(TRANSFER_CB_FILE, pszFileName, NULL);
        TransferReportProgress(m_pfnCallback, 0);
    }

    HANDLE hSrc = ::CreateFileA(pszFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                FILE_ATTRIBUTE_ARCHIVE, NULL);
    if (hSrc == INVALID_HANDLE_VALUE)
        return FALSE;

    const int nSize = (int)::SetFilePointer(hSrc, 0, NULL, FILE_END);
    ::SetFilePointer(hSrc, 0, NULL, FILE_BEGIN);

    FM_FIND_HANDLE findHandle;
    FM_FIND_DATA findData;
    FindFirstFile(&findHandle, pszFileName, &findData);
    FindClose(&findHandle);

    if (findHandle.bFound)
    {
        // BUG: the original returns here without closing hSrc.
        if (!bOverwrite)
            return FALSE;

        BOOL bRemoved = TRUE;
        if (findData.byType == PACK_OBJ_DIRECTORY)
            bRemoved = RemoveDirectory(findData.szName);
        else if (findData.byType == PACK_OBJ_FILE)
            bRemoved = DeleteFile(findData.szName);

        if (!bRemoved)
        {
            ::CloseHandle(hSrc);
            return FALSE;
        }
    }

    HANDLE hDst = Open(pszFileName, GENERIC_WRITE, nSize);
    if (hDst == INVALID_HANDLE_VALUE)
    {
        ::CloseHandle(hSrc);
        return FALSE;
    }

    const int nBlocks = nSize / (int)sizeof(m_abCopyBuf);
    const DWORD dwRest = nSize % (int)sizeof(m_abCopyBuf);
    DWORD dwRead;
    DWORD dwWritten;

    for (int nBlock = 0; nBlock < nBlocks; ++nBlock)
    {
        ::ReadFile(hSrc, m_abCopyBuf, sizeof(m_abCopyBuf), &dwRead, NULL);
        Write(hDst, m_abCopyBuf, sizeof(m_abCopyBuf), &dwWritten);
        if (m_pfnCallback != NULL)
        {
            TransferReportProgress(m_pfnCallback,
                (int)((double)(nBlock + 1) * sizeof(m_abCopyBuf) * TRANSFER_PROGRESS_DONE
                      / (double)nSize));
        }
    }

    if (dwRest != 0)
    {
        ::ReadFile(hSrc, m_abCopyBuf, dwRest, &dwRead, NULL);
        Write(hDst, m_abCopyBuf, dwRest, &dwWritten);
        if (m_pfnCallback != NULL)
            TransferReportProgress(m_pfnCallback, TRANSFER_PROGRESS_DONE);
    }

    FILETIME ftCreation;
    FILETIME ftLastWrite;
    ::GetFileTime(hSrc, &ftCreation, NULL, &ftLastWrite);
    SetFileTime(hDst, &ftCreation, &ftLastWrite);
    ::CloseHandle(hSrc);
    Close(hDst);
    return TRUE;
}

// 0x10010D07
BOOL CPFileManager::ExportDirectory(const char* pszSrcDir, const char* pszDstDir,
                                    const char* pszName, BYTE bOverwrite)
{
    char szSrcPath[MAX_PATH];
    strcpy(szSrcPath, pszSrcDir);
    strcat(szSrcPath, pszName);
    strcat(szSrcPath, "\\");
    if (!SetCurrentDirectory(szSrcPath))
        return FALSE;

    char szDstPath[MAX_PATH];
    strcpy(szDstPath, pszDstDir);
    strcat(szDstPath, pszName);
    strcat(szDstPath, "\\");

    // An existing directory is entered by the test itself; with bOverwrite the original then
    // creates and enters pszName once more below it.
    if (!::SetCurrentDirectoryA(pszDstDir) || (::SetCurrentDirectoryA(pszName) && !bOverwrite))
        return FALSE;
    ::CreateDirectoryA(pszName, NULL);
    if (!::SetCurrentDirectoryA(pszName))
        return FALSE;

    FM_FIND_HANDLE findHandle;
    FM_FIND_DATA findData;
    FindFirstFile(&findHandle, "*.*", &findData);
    if (!findHandle.bFound)
        return FALSE;

    do
    {
        if (findData.byType & PACK_OBJ_DIRECTORY)
        {
            if (findData.szName[0] != '.')
            {
                ExportDirectory(szSrcPath, szDstPath, findData.szName, bOverwrite);
                SetCurrentDirectory("..");
                ::SetCurrentDirectoryA("..");
            }
        }
        else
        {
            ExportFile(szSrcPath, szDstPath, findData.szName, bOverwrite);
        }
        FindNextFile(&findHandle, &findData);
    } while (findHandle.bFound);

    FindClose(&findHandle);
    return TRUE;
}

// 0x10010F14 (bOverwrite unused: CREATE_ALWAYS replaces an existing file)
BOOL CPFileManager::ExportFile(const char* pszSrcDir, const char* pszDstDir,
                               const char* pszFileName, BYTE bOverwrite)
{
    if (!::SetCurrentDirectoryA(pszDstDir) || !SetCurrentDirectory(pszSrcDir))
        return FALSE;

    if (m_pfnCallback != NULL)
    {
        m_pfnCallback(TRANSFER_CB_DIRECTORY, pszSrcDir, NULL);
        m_pfnCallback(TRANSFER_CB_FILE, pszFileName, NULL);
        TransferReportProgress(m_pfnCallback, 0);
    }

    HANDLE hSrc = Open(pszFileName, GENERIC_READ, 0);
    if (hSrc == INVALID_HANDLE_VALUE)
        return FALSE;

    const int nSize = (int)Seek(hSrc, 0, FILE_END);
    Seek(hSrc, 0, FILE_BEGIN);

    HANDLE hDst = ::CreateFileA(pszFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                FILE_ATTRIBUTE_ARCHIVE, NULL);
    if (hDst == INVALID_HANDLE_VALUE)
    {
        Close(hSrc);
        return FALSE;
    }

    const int nBlocks = nSize / (int)sizeof(m_abCopyBuf);
    const DWORD dwRest = nSize % (int)sizeof(m_abCopyBuf);
    DWORD dwRead;
    DWORD dwWritten;

    for (int nBlock = 0; nBlock < nBlocks; ++nBlock)
    {
        Read(hSrc, m_abCopyBuf, sizeof(m_abCopyBuf), &dwRead);
        ::WriteFile(hDst, m_abCopyBuf, sizeof(m_abCopyBuf), &dwWritten, NULL);
        if (m_pfnCallback != NULL)
        {
            TransferReportProgress(m_pfnCallback,
                (int)((double)(nBlock + 1) * sizeof(m_abCopyBuf) * TRANSFER_PROGRESS_DONE
                      / (double)nSize));
        }
    }

    if (dwRest != 0)
    {
        Read(hSrc, m_abCopyBuf, dwRest, &dwRead);
        ::WriteFile(hDst, m_abCopyBuf, dwRest, &dwWritten, NULL);
        if (m_pfnCallback != NULL)
            TransferReportProgress(m_pfnCallback, TRANSFER_PROGRESS_DONE);
    }

    FILETIME ftCreation;
    FILETIME ftLastWrite;
    GetFileTime(hSrc, &ftCreation, &ftLastWrite);
    ::SetFileTime(hDst, &ftCreation, NULL, &ftLastWrite);
    Close(hSrc);
    ::CloseHandle(hDst);
    return TRUE;
}

// 0x10011689
BOOL CPFileManager::UnlockDirectory()
{
    if (!m_bLocked)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(TRANSFER_CB_ERROR, s_szLockNotSet, "false"))
            MessageBoxA(m_hWnd, s_szLockNotSet, "", 0);
        return FALSE;
    }

    m_bLocked = 0;
    m_lockCache.clear();
    return TRUE;
}

// 0x10011A8D
BOOL CPFileManager::AddLockEntry(const char* pszPath, unsigned __int64 qwPos)
{
    m_lockCache[std::string(pszPath)] = qwPos;
    return TRUE;
}

// 0x10011ADA
void __cdecl CPFileManager::LockEnumCallback(int nEvent, FM_FIND_DATA* pData, void* pContext)
{
    SLockEnumContext* pLock = static_cast<SLockEnumContext*>(pContext);

    if (pData != NULL)
    {
        if (pLock->dwCaseMode == LOCK_CASE_UPPER)
            _strupr(pData->szName);
        else if (pLock->dwCaseMode == LOCK_CASE_LOWER)
            _strlwr(pData->szName);
    }

    switch (nEvent)
    {
    case LOCK_ENUM_START:
        s_nLockEnumDepth = 0;
        s_szLockEnumPath[0] = '\0';
        break;

    case LOCK_ENUM_ENTER:
        ++s_nLockEnumDepth;
        strcat(s_szLockEnumPath, pData->szName);
        strcat(s_szLockEnumPath, "\\");
        break;

    case LOCK_ENUM_LEAVE:
        if (--s_nLockEnumDepth != 0)
        {
            // The last component removed, its parent's backslash kept.
            size_t nPos = strlen(s_szLockEnumPath) - 1;
            do
            {
                --nPos;
            } while (s_szLockEnumPath[nPos] != '\\');
            s_szLockEnumPath[nPos + 1] = '\0';
        }
        else
        {
            s_szLockEnumPath[0] = '\0';
        }
        break;

    case LOCK_ENUM_FILE:
        {
            char szFullPath[MAX_PATH];
            strcpy(szFullPath, s_szLockEnumPath);
            strcat(szFullPath, pData->szName);
            pLock->pManager->AddLockEntry(szFullPath, pData->qwEntryPos);
        }
        break;
    }
}

// 0x10011C2D
BOOL CPFileManager::LockDirectory(DWORD dwParam)
{
    if (m_bLocked)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(TRANSFER_CB_ERROR, s_szLockAlreadySet, "false"))
            MessageBoxA(m_hWnd, s_szLockAlreadySet, "", 0);
        return FALSE;
    }
    if (m_bWritable)
    {
        if (m_pfnCallback == NULL || !m_pfnCallback(TRANSFER_CB_ERROR, s_szLockWritable, "false"))
            MessageBoxA(m_hWnd, s_szLockWritable, "", 0);
        return FALSE;
    }

    m_lockCache.clear();

    SLockEnumContext context;
    context.pManager = this;
    context.dwCaseMode = dwParam;
    TraverseDirectory(LockEnumCallback, "*.*", &context);

    m_bLocked = 1;
    return TRUE;
}
